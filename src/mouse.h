#pragma once

#include <QByteArray>
#include <QHash>
#include <QString>
#include <functional>
#include <memory>
#include <stdexcept>

#include "binding.h"

// Every failure in talking to the mouse, with a message fit to show.
struct MouseError : std::runtime_error {
    explicit MouseError(const QString &message) : std::runtime_error(message.toStdString()) {}
};

// Sends one HID++ 2.0 request and waits for its answer. Tests put a simulated
// mouse behind this.
class Transport {
public:
    virtual ~Transport() = default;
    virtual QByteArray call(int featureIndex, int function, const QByteArray &parameters) = 0;
};

class HidrawTransport : public Transport {
public:
    explicit HidrawTransport(const QString &path);
    ~HidrawTransport() override;
    QByteArray call(int featureIndex, int function, const QByteArray &parameters) override;

private:
    int m_fd = -1;
};

// The two device nodes a G402 has: one speaks HID++ and carries its keyboard
// output, the other is the plain mouse.
struct MouseNodes {
    QString control;
    QString pointer;
    bool found() const { return !control.isEmpty(); }
    bool accessible() const;
};
MouseNodes findMouse();

struct MouseInfo {
    QString name;
    QString firmware;
    int buttons = 0;
    int sectorSize = 0;
    int sectors = 0;
    int dpiMin = 0, dpiMax = 0, dpiStep = 0;
};

class Mouse {
public:
    explicit Mouse(std::unique_ptr<Transport> transport);

    const MouseInfo &info() const { return m_info; }
    Config read();
    // Writes only the sectors that changed and reads every one of them back.
    // before is called once, with the raw memory, ahead of the first write.
    void write(const Config &config, const std::function<void(const QHash<int, QByteArray> &)> &before = {});
    Config factoryConfig();
    int currentDpi();

    // While this is on the mouse also reports which buttons are physically
    // down, whatever they are bound to.
    void reportPresses(bool on);
    int pressFeature() { return feature(0x8110); }

private:
    int feature(int page);
    QByteArray call(int page, int function, const QByteArray &parameters = {});
    QByteArray readSector(int sector);
    void writeSector(int sector, const QByteArray &data);

    std::unique_ptr<Transport> m_transport;
    QHash<int, int> m_features;
    MouseInfo m_info;
};
