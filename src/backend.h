#pragma once

#include <QObject>
#include <QSet>
#include <QTimer>
#include <QVariantList>
#include <functional>
#include <memory>

#include "binding.h"
#include "monitor.h"
#include "mouse.h"
#include "store.h"

// The window's state: what is on the mouse, what the user has changed since,
// and what the mouse is doing right now.
class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)     // missing, loading, ready, error
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusChanged)
    Q_PROPERTY(QString mouseName READ mouseName NOTIFY statusChanged)
    Q_PROPERTY(bool saving READ saving NOTIFY statusChanged)

    Q_PROPERTY(QVariantList buttons READ buttons NOTIFY configChanged)
    Q_PROPERTY(bool hasGshift READ hasGshift NOTIFY configChanged)
    // Whether a click button does nothing while G-shift is held. The mouse does
    // not fall back to the normal layer, which surprises people.
    Q_PROPERTY(bool clicksLost READ clicksLost NOTIFY configChanged)
    Q_PROPERTY(int changes READ changes NOTIFY configChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY configChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY configChanged)
    Q_PROPERTY(int macroUsed READ macroUsed NOTIFY configChanged)
    Q_PROPERTY(int macroTotal READ macroTotal NOTIFY statusChanged)

    Q_PROPERTY(QVariantList dpi READ dpi NOTIFY configChanged)
    Q_PROPERTY(int defaultDpi READ defaultDpi NOTIFY configChanged)
    Q_PROPERTY(int shiftDpi READ shiftDpi NOTIFY configChanged)
    Q_PROPERTY(int pollingHz READ pollingHz NOTIFY configChanged)
    Q_PROPERTY(int dpiLights READ dpiLights NOTIFY configChanged)
    Q_PROPERTY(int dpiMin READ dpiMin NOTIFY statusChanged)
    Q_PROPERTY(int dpiMax READ dpiMax NOTIFY statusChanged)
    Q_PROPERTY(int dpiStep READ dpiStep NOTIFY statusChanged)

    Q_PROPERTY(int pressedMask READ pressedMask NOTIFY pressedChanged)
    Q_PROPERTY(bool gshiftHeld READ gshiftHeld NOTIFY pressedChanged)
    Q_PROPERTY(QVariantMap lastSent READ lastSent NOTIFY lastSentChanged)

    Q_PROPERTY(QStringList presets READ presets NOTIFY presetsChanged)
    Q_PROPERTY(QStringList backups READ backups NOTIFY presetsChanged)

public:
    using Connector = std::function<std::unique_ptr<Mouse>()>;

    explicit Backend(QObject *parent = nullptr);
    // For tests: a mouse from connector, everything on the calling thread, and
    // presets kept in store.
    Backend(Connector connector, Store store, QObject *parent = nullptr);
    ~Backend() override;

    QString status() const { return m_status; }
    QString statusMessage() const { return m_statusMessage; }
    QString mouseName() const { return m_info.name; }
    bool saving() const { return m_saving; }

    QVariantList buttons() const;
    bool hasGshift() const;
    bool clicksLost() const;
    int changes() const;
    bool canUndo() const { return !m_undo.isEmpty(); }
    bool canRedo() const { return !m_redo.isEmpty(); }
    int macroUsed() const;
    int macroTotal() const;

    QVariantList dpi() const;
    int defaultDpi() const { return m_config.defaultDpi; }
    int shiftDpi() const { return m_config.shiftDpi; }
    int pollingHz() const { return 1000 / m_config.pollingMs; }
    int dpiLights() const { return m_config.dpiLights; }
    int dpiMin() const { return m_info.dpiMin; }
    int dpiMax() const { return m_info.dpiMax; }
    int dpiStep() const { return m_info.dpiStep; }

    int pressedMask() const { return m_pressed; }
    bool gshiftHeld() const;
    QVariantMap lastSent() const { return m_lastSent; }
    QStringList presets() const { return m_store.presets(); }
    QStringList backups() const { return m_store.backups(); }
    const Config &config() const { return m_config; }

    Q_INVOKABLE void setBinding(int button, bool shift, const QString &spec);
    Q_INVOKABLE void unlock(int button);
    Q_INVOKABLE void keepClicks();
    Q_INVOKABLE QVariantMap describe(const QString &spec) const;
    Q_INVOKABLE QVariantList mediaKeys() const;
    // {id, modifier} for a key event, by its place on the keyboard rather than
    // the layout, because that is how the mouse will send it.
    Q_INVOKABLE QVariantMap keyFromScanCode(int scanCode) const;
    // The macro steps that type a line of text.
    Q_INVOKABLE QStringList stepsForText(const QString &text);

    Q_INVOKABLE void setDpi(int level, int value);
    Q_INVOKABLE void addDpi();
    Q_INVOKABLE void removeDpi(int level);
    Q_INVOKABLE void setDefaultDpi(int level);
    Q_INVOKABLE void setShiftDpi(int level);
    Q_INVOKABLE void setPollingHz(int hz);
    Q_INVOKABLE void setDpiLights(int mode);

    Q_INVOKABLE void save();
    Q_INVOKABLE void revert();
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();
    Q_INVOKABLE void loadFactory();

    Q_INVOKABLE void savePreset(const QString &name);
    Q_INVOKABLE void loadPreset(const QString &name);
    Q_INVOKABLE void removePreset(const QString &name);
    Q_INVOKABLE void loadBackup(const QString &name);

    void setPressed(int mask);
    void connectMouse();

signals:
    void statusChanged();
    void configChanged();
    void pressedChanged();
    void lastSentChanged();
    void presetsChanged();
    void buttonPressed(int button, bool shifted);
    void notice(const QString &message, bool isError);

private:
    void look();
    void setStatus(const QString &status, const QString &message = {});
    void change(const Config &config);
    bool attempt(const std::function<void()> &work);
    // Runs work away from the window, then done back on it with the error, if any.
    void inBackground(std::function<void()> work, std::function<void(const QString &)> done);
    bool isGshift(int button) const;

    Connector m_connector;
    Store m_store;
    bool m_threaded = true;
    std::shared_ptr<Mouse> m_mouse;
    Monitor m_monitor;
    QTimer m_lookTimer;
    MouseInfo m_info;
    QString m_status = "missing", m_statusMessage;
    bool m_saving = false;

    Config m_saved, m_config, m_factory;
    QList<Config> m_undo, m_redo;
    QSet<int> m_unlocked;
    int m_pressed = 0;
    QVariantMap m_lastSent;
};
