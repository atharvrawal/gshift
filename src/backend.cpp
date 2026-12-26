#include "backend.h"

#include <QThreadPool>

#include "keys.h"
#include "onboard.h"

Backend::Backend(QObject *parent)
    : Backend([] { return std::make_unique<Mouse>(std::make_unique<HidrawTransport>(findMouse().control)); },
              Store(), parent) {
    m_threaded = true;
    connect(&m_monitor, &Monitor::pressed, this, &Backend::setPressed);
    connect(&m_monitor, &Monitor::sent, this, [this](const QString &spec) {
        m_lastSent = describe(spec);
        emit lastSentChanged();
    });
    connect(&m_monitor, &Monitor::unplugged, this, [this] {
        m_mouse.reset();
        setPressed(0);
        setStatus("missing");
        m_lookTimer.start();
    });
    m_lookTimer.setInterval(1000);
    connect(&m_lookTimer, &QTimer::timeout, this, &Backend::look);
    m_lookTimer.start();
    look();
}

Backend::Backend(Connector connector, Store store, QObject *parent)
    : QObject(parent), m_connector(std::move(connector)), m_store(std::move(store)), m_threaded(false) {}

Backend::~Backend() {
    QThreadPool::globalInstance()->waitForDone();
    try {
        if (m_mouse)
            m_mouse->reportPresses(false);
    } catch (const std::exception &) {
        // The mouse is gone, and so is its reporting.
    }
}

void Backend::setStatus(const QString &status, const QString &message) {
    if (status == m_status && message == m_statusMessage)
        return;
    m_status = status;
    m_statusMessage = message;
    emit statusChanged();
}

void Backend::look() {
    const MouseNodes nodes = findMouse();
    if (!nodes.found()) {
        setStatus("missing");
        return;
    }
    // Once it is found, stop looking until it is unplugged. While it can't be
    // opened keep trying, because the permission may arrive a moment later.
    if (nodes.accessible())
        m_lookTimer.stop();
    connectMouse();
}

void Backend::connectMouse() {
    // A retry keeps showing what went wrong until it works.
    if (m_status != "error")
        setStatus("loading");
    struct Result {
        std::shared_ptr<Mouse> mouse;
        Config config, factory;
    };
    auto result = std::make_shared<Result>();
    inBackground([result, connector = m_connector] {
        result->mouse = connector();
        result->config = result->mouse->read();
        result->factory = result->mouse->factoryConfig();
        result->mouse->reportPresses(true);
    }, [this, result](const QString &error) {
        if (!error.isEmpty()) {
            setStatus("error", error);
            m_lookTimer.start();
            return;
        }
        const bool keepDraft = changes() > 0;
        m_mouse = result->mouse;
        m_info = m_mouse->info();
        m_saved = result->config;
        m_factory = result->factory;
        if (!keepDraft)
            m_config = m_saved;
        m_monitor.start(findMouse(), m_mouse->pressFeature());
        setStatus("ready");
        emit configChanged();
    });
}

void Backend::inBackground(std::function<void()> work, std::function<void(const QString &)> done) {
    auto run = [work = std::move(work)] {
        try {
            work();
        } catch (const std::exception &error) {
            return QString::fromUtf8(error.what());
        }
        return QString();
    };
    if (!m_threaded) {
        done(run());
        return;
    }
    QThreadPool::globalInstance()->start([this, run, done = std::move(done)] {
        const QString error = run();
        QMetaObject::invokeMethod(this, [done, error] { done(error); }, Qt::QueuedConnection);
    });
}

bool Backend::attempt(const std::function<void()> &work) {
    try {
        work();
        return true;
    } catch (const std::exception &error) {
        emit notice(QString::fromUtf8(error.what()), true);
        return false;
    }
}

void Backend::change(const Config &next) {
    Config config = next;
    config.pairGshift();
    if (config == m_config)
        return;
    m_undo << m_config;
    if (m_undo.size() > 200)
        m_undo.removeFirst();
    m_redo.clear();
    m_config = config;
    emit configChanged();
}

QVariantList Backend::buttons() const {
    const QStringList names{tr("Left"), tr("Right"), tr("Wheel"), tr("Back"), tr("Forward"),
                            tr("Sniper"), tr("DPI down"), tr("DPI up")};
    QVariantList list;
    for (int i = 0; i < m_config.normal.size(); ++i) {
        list << QVariantMap{
            {"index", i},
            {"plate", QString("G%1").arg(i + 1)},
            {"name", names.value(i)},
            {"locked", i < 3 && !m_unlocked.contains(i)},
            {"normal", m_config.normal[i].describe()},
            {"shift", m_config.shift[i].describe()},
            {"normalChanged", m_config.normal[i] != m_saved.normal.value(i)},
            {"shiftChanged", m_config.shift[i] != m_saved.shift.value(i)},
        };
    }
    return list;
}

bool Backend::hasGshift() const {
    return std::any_of(m_config.normal.begin(), m_config.normal.end(), [](const Binding &b) { return b.isGshift(); });
}

bool Backend::clicksLost() const {
    for (int i = 0; i < 3 && i < m_config.normal.size(); ++i)
        if (m_config.normal[i].type != Binding::Off && m_config.shift[i].type == Binding::Off)
            return hasGshift();
    return false;
}

int Backend::changes() const {
    int count = 0;
    for (int i = 0; i < m_config.normal.size(); ++i) {
        const bool paired = m_config.normal[i].isGshift() || m_saved.normal.value(i).isGshift();
        const bool normal = m_config.normal[i] != m_saved.normal.value(i);
        const bool shift = m_config.shift[i] != m_saved.shift.value(i);
        count += paired ? normal || shift : normal + shift;
    }
    return count + (m_config.dpi != m_saved.dpi) + (m_config.defaultDpi != m_saved.defaultDpi) +
           (m_config.shiftDpi != m_saved.shiftDpi) + (m_config.pollingMs != m_saved.pollingMs) +
           (m_config.dpiLights != m_saved.dpiLights);
}

int Backend::macroUsed() const { return Onboard::macroBytes(m_config); }
int Backend::macroTotal() const { return m_info.sectorSize ? Onboard::macroCapacity(m_info.sectorSize) : 0; }

QVariantList Backend::dpi() const {
    QVariantList levels;
    for (int level : m_config.dpi) levels << level;
    return levels;
}

// Judged by what is on the mouse, not by unsaved changes: that is what decides
// which layer the mouse is really in.
bool Backend::isGshift(int button) const { return m_saved.normal.value(button).isGshift(); }

bool Backend::gshiftHeld() const {
    for (int i = 0; i < m_saved.normal.size(); ++i)
        if (m_pressed >> i & 1 && isGshift(i))
            return true;
    return false;
}

void Backend::setPressed(int mask) {
    if (mask == m_pressed)
        return;
    const int down = mask & ~m_pressed;
    m_pressed = mask;
    emit pressedChanged();
    for (int i = 0; i < m_config.normal.size(); ++i)
        if (down >> i & 1)
            emit buttonPressed(i, gshiftHeld() && !isGshift(i));
}

void Backend::setBinding(int button, bool shift, const QString &spec) {
    if (button < 0 || button >= m_config.normal.size())
        return;
    attempt([&] {
        Config config = m_config;
        (shift ? config.shift : config.normal)[button] = Binding::fromText(spec);
        change(config);
    });
}

void Backend::unlock(int button) {
    m_unlocked << button;
    emit configChanged();
}

void Backend::keepClicks() {
    Config config = m_config;
    for (int i = 0; i < 3 && i < config.normal.size(); ++i)
        if (config.shift[i].type == Binding::Off)
            config.shift[i] = config.normal[i];
    change(config);
}

QVariantMap Backend::describe(const QString &spec) const {
    try {
        return Binding::fromText(spec).describe();
    } catch (const std::exception &) {
        return Binding().describe();
    }
}

QVariantList Backend::mediaKeys() const {
    QVariantList list;
    for (const auto &control : Keys::media())
        list << QVariantMap{{"spec", control.id}, {"text", describe(control.id)["text"]}};
    return list;
}

QVariantMap Backend::keyFromScanCode(int scanCode) const {
    const int evdev = scanCode - 8;     // xkb key codes are evdev's plus eight
    if (const quint8 mod = Keys::modifierByEvdev(evdev))
        return {{"id", Keys::modifierIds(mod).first()}, {"modifier", true}};
    if (const auto *key = Keys::byEvdev(evdev))
        return {{"id", key->id}, {"modifier", false}};
    return {};
}

QStringList Backend::stepsForText(const QString &text) {
    QStringList steps;
    attempt([&] {
        const Binding typed = Binding::fromText("type:" + text);
        steps = typed.toText().section(':', 1).split(' ', Qt::SkipEmptyParts);
    });
    return steps;
}

void Backend::setDpi(int level, int value) {
    if (level < 0 || level >= m_config.dpi.size() || !m_info.dpiStep)
        return;
    const int steps = qRound(double(value - m_info.dpiMin) / m_info.dpiStep);
    Config config = m_config;
    config.dpi[level] = qBound(m_info.dpiMin, m_info.dpiMin + steps * m_info.dpiStep, m_info.dpiMax);
    change(config);
}

void Backend::addDpi() {
    if (m_config.dpi.size() >= Onboard::DpiSlots)
        return;
    Config config = m_config;
    const int last = config.dpi.isEmpty() ? m_info.dpiMin : config.dpi.last();
    config.dpi << qMin(last + 5 * m_info.dpiStep, m_info.dpiMax);
    change(config);
}

void Backend::removeDpi(int level) {
    if (level < 0 || level >= m_config.dpi.size() || m_config.dpi.size() == 1)
        return;
    Config config = m_config;
    config.dpi.removeAt(level);
    for (int *index : {&config.defaultDpi, &config.shiftDpi})
        if (*index > level || *index >= config.dpi.size())
            --*index;
    change(config);
}

void Backend::setDefaultDpi(int level) {
    Config config = m_config;
    config.defaultDpi = qBound(0, level, int(config.dpi.size()) - 1);
    change(config);
}

void Backend::setShiftDpi(int level) {
    Config config = m_config;
    config.shiftDpi = qBound(0, level, int(config.dpi.size()) - 1);
    change(config);
}

void Backend::setPollingHz(int hz) {
    Config config = m_config;
    config.pollingMs = 1000 / qBound(125, hz, 1000);
    change(config);
}

void Backend::setDpiLights(int mode) {
    Config config = m_config;
    config.dpiLights = mode;
    change(config);
}

void Backend::save() {
    if (m_saving || m_status != "ready" || changes() == 0)
        return;
    if (const QString problem = m_config.problem(); !problem.isEmpty()) {
        emit notice(problem, true);
        return;
    }
    m_saving = true;
    emit statusChanged();
    inBackground([mouse = m_mouse, config = m_config, before = m_saved, store = m_store] {
        mouse->write(config, [&](const QHash<int, QByteArray> &sectors) { store.backUp(before, sectors); });
    }, [this, config = m_config](const QString &error) {
        m_saving = false;
        if (error.isEmpty())
            m_saved = config;
        emit statusChanged();
        emit configChanged();
        emit presetsChanged();
        emit notice(error.isEmpty() ? tr("Saved to the mouse") : error, !error.isEmpty());
    });
}

void Backend::revert() { change(m_saved); }

void Backend::undo() {
    if (m_undo.isEmpty())
        return;
    m_redo << m_config;
    m_config = m_undo.takeLast();
    emit configChanged();
}

void Backend::redo() {
    if (m_redo.isEmpty())
        return;
    m_undo << m_config;
    m_config = m_redo.takeLast();
    emit configChanged();
}

void Backend::loadFactory() {
    if (m_status != "ready")
        return;
    Config config = m_factory;
    config.dpiLights = m_config.dpiLights;
    change(config);
}

void Backend::savePreset(const QString &name) {
    if (attempt([&] { m_store.savePreset(name, m_config); })) {
        emit presetsChanged();
        emit notice(tr("Saved preset “%1”").arg(name.trimmed()), false);
    }
}

void Backend::loadPreset(const QString &name) {
    attempt([&] { change(m_store.loadPreset(name, m_config)); });
}

void Backend::removePreset(const QString &name) {
    if (attempt([&] { m_store.removePreset(name); }))
        emit presetsChanged();
}

void Backend::loadBackup(const QString &name) {
    attempt([&] { change(m_store.loadBackup(name, m_config)); });
}
