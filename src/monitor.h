#pragma once

#include <QObject>
#include <QSocketNotifier>
#include <memory>

#include "mouse.h"

// Listens to everything the mouse sends, on file descriptors of its own so it
// never gets in the way of a request.
class Monitor : public QObject {
    Q_OBJECT

public:
    explicit Monitor(QObject *parent = nullptr) : QObject(parent) {}
    ~Monitor() override { stop(); }

    bool start(const MouseNodes &nodes, int pressFeature);
    void stop();

    // Split out for tests.
    void handleControl(const QByteArray &report);
    void handlePointer(const QByteArray &report);

signals:
    void pressed(int mask);             // physical buttons down, bit 0 is left
    void sent(const QString &binding);  // what the computer received, as a binding
    void unplugged();

private:
    struct Source {
        int fd = -1;
        std::unique_ptr<QSocketNotifier> notifier;
    };
    bool open(const QString &path, Source *source, void (Monitor::*handler)(const QByteArray &));

    Source m_control, m_pointer;
    int m_pressFeature = -1;
    int m_mask = 0;
    int m_buttons = 0;
    QByteArray m_keys;
};
