#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <QVariantMap>

// One action inside a macro.
struct Step {
    enum Kind { Tap, Down, Up, MediaTap, Wait, Click, ButtonDown, ButtonUp, Scroll, Raw };
    Kind kind = Tap;
    quint8 mods = 0;
    quint8 key = 0;
    int value = 0;      // media usage, milliseconds, button number, or wheel clicks
    QByteArray raw;     // an instruction this app can't edit but must not lose
    bool operator==(const Step &) const = default;
};

// What one button does in one layer. Every binding has a one-line text form,
// used by presets, the command line, and the window alike:
//   ctrl+shift+t   super   back   volume-up   gshift   dpi-up   off
//   macro once: ctrl+c wait:50 ctrl+v
struct Binding {
    enum Type { Off, Keys, Mouse, Media, Function, Macro, Raw };
    enum Repeat { Once, Hold };
    Type type = Off;
    quint8 mods = 0;
    quint8 key = 0;
    int value = 0;      // mouse button bits, media usage, or function code
    Repeat repeat = Once;
    QList<Step> steps;
    QByteArray raw;
    bool operator==(const Binding &) const = default;

    QString toText() const;
    // Throws std::runtime_error with a message fit to show.
    static Binding fromText(const QString &text);

    // How a keycap label shows it: {kind, caps, text, mods, key, repeat, steps}.
    QVariantMap describe() const;

    static Binding gshift();
    bool isGshift() const { return *this == gshift(); }
};

struct Config {
    static constexpr int GshiftCode = 0x0b;
    QList<Binding> normal, shift;
    QList<int> dpi;
    int defaultDpi = 0;
    int shiftDpi = 0;
    int pollingMs = 1;
    int dpiLights = 4;  // 1 always off, 2 always on, 4 briefly after a change
    bool operator==(const Config &) const = default;

    // Presets: readable JSON, one line per button.
    QByteArray toJson() const;
    static Config fromJson(const QByteArray &json, const Config &base);

    // The G-shift button has to be G-shift in both layers, or the mouse would
    // run its other binding while it is being held.
    void pairGshift();
    // Why this can't go on the mouse, or an empty string.
    QString problem() const;
};

extern const QStringList buttonIds;     // left, right, middle, g4 ... g8
int buttonIndex(const QString &id);     // -1 when unknown
