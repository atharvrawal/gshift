#include "monitor.h"

#include <cerrno>
#include <fcntl.h>
#include <unistd.h>

static quint8 at(const QByteArray &data, int i) { return i < data.size() ? static_cast<quint8>(data.at(i)) : 0; }

bool Monitor::start(const MouseNodes &nodes, int pressFeature) {
    stop();
    m_pressFeature = pressFeature;
    return open(nodes.control, &m_control, &Monitor::handleControl) &&
           open(nodes.pointer, &m_pointer, &Monitor::handlePointer);
}

void Monitor::stop() {
    for (auto *source : {&m_control, &m_pointer}) {
        source->notifier.reset();
        if (source->fd >= 0)
            ::close(source->fd);
        source->fd = -1;
    }
    m_mask = m_buttons = 0;
    m_keys.clear();
}

bool Monitor::open(const QString &path, Source *source, void (Monitor::*handler)(const QByteArray &)) {
    source->fd = ::open(path.toLocal8Bit().constData(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (source->fd < 0)
        return false;
    source->notifier = std::make_unique<QSocketNotifier>(source->fd, QSocketNotifier::Read);
    connect(source->notifier.get(), &QSocketNotifier::activated, this, [this, source, handler] {
        QByteArray report(64, '\0');
        while (source->fd >= 0) {
            const auto length = ::read(source->fd, report.data(), report.size());
            if (length > 0) {
                (this->*handler)(report.left(length));
                continue;
            }
            if (length < 0 && errno == EAGAIN)
                return;
            // Queued, because stopping deletes the notifier that is calling us.
            source->notifier->setEnabled(false);
            QMetaObject::invokeMethod(this, [this] { stop(); emit unplugged(); }, Qt::QueuedConnection);
            return;
        }
    });
    return true;
}

void Monitor::handleControl(const QByteArray &report) {
    Binding binding;
    switch (at(report, 0)) {
    case 0x01: {    // keyboard: modifiers, then up to six keys
        const QByteArray keys = report.mid(1, 7);
        if (keys == m_keys)
            return;
        // Report a key when it goes down, and a modifier on its own only when
        // it was pressed on its own.
        const QByteArray before = m_keys;
        m_keys = keys;
        for (int i = 1; i < keys.size(); ++i) {
            if (at(keys, i) && !before.mid(1).contains(keys.at(i))) {
                binding.type = Binding::Keys;
                binding.mods = at(keys, 0);
                binding.key = at(keys, i);
                emit sent(binding.toText());
                return;
            }
        }
        if (at(keys, 0) & ~at(before, 0)) {
            binding.type = Binding::Keys;
            binding.mods = at(keys, 0);
            emit sent(binding.toText());
        }
        return;
    }
    case 0x03:      // media: two 16-bit usages
        if (const int usage = at(report, 1) | at(report, 2) << 8) {
            binding.type = Binding::Media;
            binding.value = usage;
            emit sent(binding.toText());
        }
        return;
    case 0x10:
    case 0x11:      // HID++; events carry software id 0
        if (at(report, 2) == m_pressFeature && at(report, 3) == 0) {
            const int mask = at(report, 4) << 8 | at(report, 5);
            if (mask != m_mask) {
                m_mask = mask;
                emit pressed(mask);
            }
        }
        return;
    }
}

void Monitor::handlePointer(const QByteArray &report) {
    const int buttons = at(report, 0) | at(report, 1) << 8;
    const int down = buttons & ~m_buttons;
    m_buttons = buttons;
    for (int bit = 0; bit < 16; ++bit) {
        if (down >> bit & 1) {
            Binding binding;
            binding.type = Binding::Mouse;
            binding.value = 1 << bit;
            emit sent(binding.toText());
        }
    }
}
