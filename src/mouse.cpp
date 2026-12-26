#include "mouse.h"

#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QMutex>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <unistd.h>

#include "onboard.h"

namespace {

constexpr int Firmware = 0x0003, DeviceName = 0x0005, Lights = 0x1300, AdjustableDpi = 0x2201,
              OnboardProfiles = 0x8100;
// Marks our requests, so answers to them can be told from the mouse's own
// events, which carry 0.
constexpr int SoftwareId = 0x0b;

QString tr(const char *text) { return QCoreApplication::translate("Mouse", text); }
quint8 at(const QByteArray &data, int i) { return static_cast<quint8>(data.at(i)); }
int be16(const QByteArray &data, int i) { return at(data, i) << 8 | at(data, i + 1); }
QByteArray bytes(std::initializer_list<int> values) {
    QByteArray data;
    for (int value : values) data += char(value);
    return data;
}

}

HidrawTransport::HidrawTransport(const QString &path) {
    m_fd = ::open(path.toLocal8Bit().constData(), O_RDWR | O_NONBLOCK | O_CLOEXEC);
    if (m_fd < 0)
        throw MouseError(errno == EACCES
            ? tr("The mouse is plugged in, but this user isn’t allowed to configure it. Unplug it and plug it back in; "
                 "if that doesn’t help, the udev rule 70-gshift.rules isn’t installed.")
            : tr("Can’t open the mouse: %1.").arg(QString::fromLocal8Bit(std::strerror(errno))));
}

HidrawTransport::~HidrawTransport() {
    if (m_fd >= 0)
        ::close(m_fd);
}

QByteArray HidrawTransport::call(int featureIndex, int function, const QByteArray &parameters) {
    // Drop what queued up since the last call; other readers have their own copy.
    char discard[64];
    while (::read(m_fd, discard, sizeof discard) > 0) {}

    const bool isLong = parameters.size() > 3;
    const quint8 address = function << 4 | SoftwareId;
    QByteArray message = bytes({isLong ? 0x11 : 0x10, 0xff, featureIndex, address}) + parameters;
    message.resize(isLong ? 20 : 7, '\0');

    for (int attempt = 0;; ++attempt) {
        if (::write(m_fd, message.constData(), message.size()) != message.size())
            throw MouseError(tr("The mouse stopped answering. Is it still plugged in?"));
        QElapsedTimer timer;
        timer.start();
        bool busy = false;
        while (!busy && timer.elapsed() < 2000) {
            pollfd descriptor{m_fd, POLLIN, 0};
            if (::poll(&descriptor, 1, int(2000 - timer.elapsed())) <= 0)
                break;
            QByteArray reply(64, '\0');
            const auto length = ::read(m_fd, reply.data(), reply.size());
            if (length < 0 && errno == EAGAIN)
                continue;
            if (length <= 0)
                break;
            reply.truncate(length);
            if (length < 7 || (at(reply, 0) != 0x10 && at(reply, 0) != 0x11))
                continue;
            if ((at(reply, 2) == 0xff || at(reply, 2) == 0x8f) && at(reply, 3) == featureIndex && at(reply, 4) == address) {
                busy = at(reply, 5) == 8 && attempt < 5;
                if (!busy)
                    throw MouseError(tr("The mouse refused a request (feature %1, function %2, error %3).")
                                         .arg(featureIndex).arg(function).arg(at(reply, 5)));
            } else if (at(reply, 2) == featureIndex && at(reply, 3) == address) {
                return reply.mid(4);
            }
        }
        if (!busy)
            throw MouseError(tr("The mouse stopped answering. Is it still plugged in?"));
        ::usleep(20000);
    }
}

bool MouseNodes::accessible() const {
    return ::access(control.toLocal8Bit().constData(), R_OK | W_OK) == 0;
}

MouseNodes findMouse() {
    MouseNodes nodes;
    const QDir classes("/sys/class/hidraw");
    for (const auto &name : classes.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name)) {
        QFile uevent(classes.filePath(name + "/device/uevent"));
        if (!uevent.open(QIODevice::ReadOnly) || !uevent.readAll().contains("HID_ID=0003:0000046D:0000C07E"))
            continue;
        QFile descriptor(classes.filePath(name + "/device/report_descriptor"));
        // Usage page 0xff00 is Logitech's HID++.
        const bool control = descriptor.open(QIODevice::ReadOnly) && descriptor.readAll().contains(QByteArray("\x06\x00\xff", 3));
        (control ? nodes.control : nodes.pointer) = "/dev/" + name;
    }
    return nodes;
}

Mouse::Mouse(std::unique_ptr<Transport> transport) : m_transport(std::move(transport)) {
    const QByteArray about = call(OnboardProfiles, 0);
    // Memory, profile, and macro format 1 with a G-shift layer is the G402's
    // layout, and the only one this app knows how to write.
    if (at(about, 0) != 1 || at(about, 1) != 1 || at(about, 2) != 1 || (at(about, 9) & 3) != 2)
        throw MouseError(tr("This mouse stores its settings in a format this app doesn’t know, so it won’t touch them."));
    m_info.buttons = at(about, 5);
    m_info.sectors = at(about, 6);
    m_info.sectorSize = be16(about, 7);
    if (m_info.buttons != buttonIds.size() || m_info.sectors < 3 || m_info.sectorSize < 256)
        throw MouseError(tr("This mouse stores its settings in a format this app doesn’t know, so it won’t touch them."));

    const int length = at(call(DeviceName, 0), 0);
    QByteArray name;
    while (name.size() < length)
        name += call(DeviceName, 1, bytes({int(name.size())})).left(length - name.size());
    m_info.name = QString::fromUtf8(name);

    const QByteArray firmware = call(Firmware, 1, bytes({0}));
    m_info.firmware = QString("%1.%2").arg(at(firmware, 4), 2, 16, QChar('0')).arg(at(firmware, 5), 2, 16, QChar('0'));

    // The DPI list is "from, step, to": 252 to 4032 in steps of 84.
    const QByteArray list = call(AdjustableDpi, 1, bytes({0}));
    m_info.dpiMin = be16(list, 1);
    m_info.dpiStep = be16(list, 3) & 0x1fff;
    m_info.dpiMax = be16(list, 5);
}

int Mouse::feature(int page) {
    if (!m_features.contains(page)) {
        const QByteArray reply = m_transport->call(0, 0, bytes({page >> 8, page & 0xff}));
        if (at(reply, 0) == 0)
            throw MouseError(tr("This mouse has no onboard settings this app can change."));
        m_features[page] = at(reply, 0);
    }
    return m_features[page];
}

QByteArray Mouse::call(int page, int function, const QByteArray &parameters) {
    return m_transport->call(feature(page), function, parameters);
}

QByteArray Mouse::readSector(int sector) {
    QByteArray data(m_info.sectorSize, '\0');
    for (int offset = 0; offset < data.size(); offset += 16) {
        // The mouse refuses reads that run past the end, so the last one overlaps.
        const int start = qMin(offset, int(data.size()) - 16);
        data.replace(start, 16, call(OnboardProfiles, 5, bytes({sector >> 8, sector & 0xff, start >> 8, start & 0xff})).left(16));
    }
    return data;
}

void Mouse::writeSector(int sector, const QByteArray &data) {
    const int size = data.size();
    call(OnboardProfiles, 6, bytes({sector >> 8, sector & 0xff, 0, 0, size >> 8, size & 0xff}));
    for (int offset = 0; offset < size; offset += 16)
        call(OnboardProfiles, 7, data.mid(offset, 16));
    call(OnboardProfiles, 8);
    if (readSector(sector) != data)
        throw MouseError(tr("What the mouse stored doesn’t match what was sent. Save again."));
}

Config Mouse::read() {
    QByteArray profile = readSector(Onboard::ProfileSector);
    if (!Onboard::hasValidCrc(profile))
        return factoryConfig();     // which is what the mouse itself falls back to
    QHash<int, QByteArray> sectors;
    Config config = Onboard::decode(profile, m_info.buttons, [&](int sector) {
        if (!sectors.contains(sector))
            sectors[sector] = sector < m_info.sectors ? readSector(sector) : QByteArray();
        return sectors[sector];
    });
    config.dpiLights = at(call(Lights, 6, bytes({0})), 1);
    return config;
}

Config Mouse::factoryConfig() {
    const QByteArray profile = readSector(Onboard::RomProfileSector);
    return Onboard::decode(profile, m_info.buttons, [](int) { return QByteArray(); });
}

void Mouse::write(const Config &config, const std::function<void(const QHash<int, QByteArray> &)> &before) {
    if (const QString problem = config.problem(); !problem.isEmpty())
        throw MouseError(problem);

    QHash<int, QByteArray> current;
    for (int sector = 0; sector < 3; ++sector)
        current[sector] = readSector(sector);

    QByteArray base = current[Onboard::ProfileSector];
    if (!Onboard::hasValidCrc(base))
        base = QByteArray(m_info.sectorSize, '\xff');
    const Onboard::Image image = Onboard::encode(config, base);

    // The directory says profile 1 exists and is enabled.
    QByteArray directory(m_info.sectorSize, '\xff');
    directory.replace(0, 4, bytes({0, 1, 1, 0xff}));
    const bool listed = Onboard::hasValidCrc(current[0]) && current[0].startsWith(bytes({0, 1, 1}));

    if (before)
        before(current);

    // Macros first: the profile then never points at something not yet there.
    const bool hasMacros = Onboard::macroBytes(config) > 0;
    if (hasMacros && current[Onboard::MacroSector] != image.macros)
        writeSector(Onboard::MacroSector, image.macros);
    if (current[Onboard::ProfileSector] != image.profile)
        writeSector(Onboard::ProfileSector, image.profile);
    if (!listed)
        writeSector(0, Onboard::withCrc(directory));

    // Step out of onboard mode and back in, then load the profile again. That
    // applies the changes now, and it is the only thing that stops a macro which
    // is repeating by itself.
    call(OnboardProfiles, 1, bytes({2}));
    call(OnboardProfiles, 1, bytes({1}));
    call(OnboardProfiles, 3, bytes({0, 1}));
    call(OnboardProfiles, 0xc, bytes({config.defaultDpi}));
    if (at(call(Lights, 6, bytes({0})), 1) != config.dpiLights)
        call(Lights, 7, bytes({0, config.dpiLights, 0}));
}

int Mouse::currentDpi() { return be16(call(AdjustableDpi, 2, bytes({0})), 1); }

void Mouse::reportPresses(bool on) { call(0x8110, on ? 1 : 2); }
