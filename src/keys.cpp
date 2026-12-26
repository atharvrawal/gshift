#include "keys.h"

#include <QStringList>
#include <linux/input-event-codes.h>

namespace Keys {

const QList<Key> &all() {
    static const QList<Key> keys{
        {0x04, "a", "A", KEY_A}, {0x05, "b", "B", KEY_B}, {0x06, "c", "C", KEY_C}, {0x07, "d", "D", KEY_D},
        {0x08, "e", "E", KEY_E}, {0x09, "f", "F", KEY_F}, {0x0a, "g", "G", KEY_G}, {0x0b, "h", "H", KEY_H},
        {0x0c, "i", "I", KEY_I}, {0x0d, "j", "J", KEY_J}, {0x0e, "k", "K", KEY_K}, {0x0f, "l", "L", KEY_L},
        {0x10, "m", "M", KEY_M}, {0x11, "n", "N", KEY_N}, {0x12, "o", "O", KEY_O}, {0x13, "p", "P", KEY_P},
        {0x14, "q", "Q", KEY_Q}, {0x15, "r", "R", KEY_R}, {0x16, "s", "S", KEY_S}, {0x17, "t", "T", KEY_T},
        {0x18, "u", "U", KEY_U}, {0x19, "v", "V", KEY_V}, {0x1a, "w", "W", KEY_W}, {0x1b, "x", "X", KEY_X},
        {0x1c, "y", "Y", KEY_Y}, {0x1d, "z", "Z", KEY_Z},
        {0x1e, "1", "1", KEY_1}, {0x1f, "2", "2", KEY_2}, {0x20, "3", "3", KEY_3}, {0x21, "4", "4", KEY_4},
        {0x22, "5", "5", KEY_5}, {0x23, "6", "6", KEY_6}, {0x24, "7", "7", KEY_7}, {0x25, "8", "8", KEY_8},
        {0x26, "9", "9", KEY_9}, {0x27, "0", "0", KEY_0},
        {0x28, "enter", "Enter", KEY_ENTER}, {0x29, "esc", "Esc", KEY_ESC},
        {0x2a, "backspace", "Backspace", KEY_BACKSPACE}, {0x2b, "tab", "Tab", KEY_TAB},
        {0x2c, "space", "Space", KEY_SPACE}, {0x2d, "minus", "-", KEY_MINUS}, {0x2e, "equal", "=", KEY_EQUAL},
        {0x2f, "leftbracket", "[", KEY_LEFTBRACE}, {0x30, "rightbracket", "]", KEY_RIGHTBRACE},
        {0x31, "backslash", "\\", KEY_BACKSLASH}, {0x33, "semicolon", ";", KEY_SEMICOLON},
        {0x34, "quote", "'", KEY_APOSTROPHE}, {0x35, "grave", "`", KEY_GRAVE}, {0x36, "comma", ",", KEY_COMMA},
        {0x37, "period", ".", KEY_DOT}, {0x38, "slash", "/", KEY_SLASH}, {0x39, "capslock", "Caps", KEY_CAPSLOCK},
        {0x3a, "f1", "F1", KEY_F1}, {0x3b, "f2", "F2", KEY_F2}, {0x3c, "f3", "F3", KEY_F3}, {0x3d, "f4", "F4", KEY_F4},
        {0x3e, "f5", "F5", KEY_F5}, {0x3f, "f6", "F6", KEY_F6}, {0x40, "f7", "F7", KEY_F7}, {0x41, "f8", "F8", KEY_F8},
        {0x42, "f9", "F9", KEY_F9}, {0x43, "f10", "F10", KEY_F10}, {0x44, "f11", "F11", KEY_F11},
        {0x45, "f12", "F12", KEY_F12},
        {0x46, "printscreen", "PrtSc", KEY_SYSRQ}, {0x47, "scrolllock", "ScrLk", KEY_SCROLLLOCK},
        {0x48, "pause", "Pause", KEY_PAUSE}, {0x49, "insert", "Ins", KEY_INSERT}, {0x4a, "home", "Home", KEY_HOME},
        {0x4b, "pageup", "PgUp", KEY_PAGEUP}, {0x4c, "delete", "Del", KEY_DELETE}, {0x4d, "end", "End", KEY_END},
        {0x4e, "pagedown", "PgDn", KEY_PAGEDOWN}, {0x4f, "right", "→", KEY_RIGHT}, {0x50, "left", "←", KEY_LEFT},
        {0x51, "down", "↓", KEY_DOWN}, {0x52, "up", "↑", KEY_UP},
        {0x53, "numlock", "Num", KEY_NUMLOCK}, {0x54, "kpslash", "Num /", KEY_KPSLASH},
        {0x55, "kpasterisk", "Num *", KEY_KPASTERISK}, {0x56, "kpminus", "Num -", KEY_KPMINUS},
        {0x57, "kpplus", "Num +", KEY_KPPLUS}, {0x58, "kpenter", "Num Enter", KEY_KPENTER},
        {0x59, "kp1", "Num 1", KEY_KP1}, {0x5a, "kp2", "Num 2", KEY_KP2}, {0x5b, "kp3", "Num 3", KEY_KP3},
        {0x5c, "kp4", "Num 4", KEY_KP4}, {0x5d, "kp5", "Num 5", KEY_KP5}, {0x5e, "kp6", "Num 6", KEY_KP6},
        {0x5f, "kp7", "Num 7", KEY_KP7}, {0x60, "kp8", "Num 8", KEY_KP8}, {0x61, "kp9", "Num 9", KEY_KP9},
        {0x62, "kp0", "Num 0", KEY_KP0}, {0x63, "kpperiod", "Num .", KEY_KPDOT},
        {0x64, "intlbackslash", "ISO \\", KEY_102ND}, {0x65, "menu", "Menu", KEY_COMPOSE},
        {0x68, "f13", "F13", KEY_F13}, {0x69, "f14", "F14", KEY_F14}, {0x6a, "f15", "F15", KEY_F15},
        {0x6b, "f16", "F16", KEY_F16}, {0x6c, "f17", "F17", KEY_F17}, {0x6d, "f18", "F18", KEY_F18},
        {0x6e, "f19", "F19", KEY_F19}, {0x6f, "f20", "F20", KEY_F20}, {0x70, "f21", "F21", KEY_F21},
        {0x71, "f22", "F22", KEY_F22}, {0x72, "f23", "F23", KEY_F23}, {0x73, "f24", "F24", KEY_F24},
    };
    return keys;
}

const QList<Media> &media() {
    static const QList<Media> controls{
        {0x0cd, "play-pause", QT_TRANSLATE_NOOP("Keys", "Play / pause")},
        {0x0b5, "next-track", QT_TRANSLATE_NOOP("Keys", "Next track")},
        {0x0b6, "previous-track", QT_TRANSLATE_NOOP("Keys", "Previous track")},
        {0x0b7, "stop", QT_TRANSLATE_NOOP("Keys", "Stop")},
        {0x0e9, "volume-up", QT_TRANSLATE_NOOP("Keys", "Volume up")},
        {0x0ea, "volume-down", QT_TRANSLATE_NOOP("Keys", "Volume down")},
        {0x0e2, "mute", QT_TRANSLATE_NOOP("Keys", "Mute")},
        {0x06f, "brightness-up", QT_TRANSLATE_NOOP("Keys", "Brightness up")},
        {0x070, "brightness-down", QT_TRANSLATE_NOOP("Keys", "Brightness down")},
        {0x224, "browser-back", QT_TRANSLATE_NOOP("Keys", "Browser back")},
        {0x225, "browser-forward", QT_TRANSLATE_NOOP("Keys", "Browser forward")},
        {0x227, "browser-refresh", QT_TRANSLATE_NOOP("Keys", "Browser refresh")},
        {0x223, "browser-home", QT_TRANSLATE_NOOP("Keys", "Browser home")},
        {0x221, "search", QT_TRANSLATE_NOOP("Keys", "Search")},
        {0x192, "calculator", QT_TRANSLATE_NOOP("Keys", "Calculator")},
        {0x194, "files", QT_TRANSLATE_NOOP("Keys", "File manager")},
        {0x18a, "mail", QT_TRANSLATE_NOOP("Keys", "Mail")},
    };
    return controls;
}

const Key *byUsage(quint8 usage) {
    for (const auto &key : all()) if (key.usage == usage) return &key;
    return nullptr;
}

const Key *byId(const QString &id) {
    for (const auto &key : all()) if (id == QLatin1String(key.id)) return &key;
    return nullptr;
}

const Key *byEvdev(int code) {
    for (const auto &key : all()) if (key.evdev == code) return &key;
    return nullptr;
}

const Media *mediaByUsage(quint16 usage) {
    for (const auto &control : media()) if (control.usage == usage) return &control;
    return nullptr;
}

const Media *mediaById(const QString &id) {
    for (const auto &control : media()) if (id == QLatin1String(control.id)) return &control;
    return nullptr;
}

quint8 modifierByEvdev(int code) {
    switch (code) {
    case KEY_LEFTCTRL: return 0x01;
    case KEY_LEFTSHIFT: return 0x02;
    case KEY_LEFTALT: return 0x04;
    case KEY_LEFTMETA: return 0x08;
    case KEY_RIGHTCTRL: return 0x10;
    case KEY_RIGHTSHIFT: return 0x20;
    case KEY_RIGHTALT: return 0x40;
    case KEY_RIGHTMETA: return 0x80;
    }
    return 0;
}

static const char *const modifierNames[8][2] = {
    {"ctrl", "Ctrl"}, {"shift", "Shift"}, {"alt", "Alt"}, {"super", "Super"},
    {"rctrl", "Right Ctrl"}, {"rshift", "Right Shift"}, {"altgr", "AltGr"}, {"rsuper", "Right Super"},
};

quint8 modifierById(const QString &id) {
    for (int i = 0; i < 8; ++i) if (id == QLatin1String(modifierNames[i][0])) return 1 << i;
    // The names people type without thinking about it.
    if (id == "control") return 0x01;
    if (id == "ralt") return 0x40;
    if (id == "win" || id == "meta" || id == "cmd") return 0x08;
    return 0;
}

// Super comes first on Linux ("Super + Shift + S"), then Ctrl, Alt, and Shift.
static const int modifierOrder[8] = {3, 7, 0, 4, 2, 6, 1, 5};

QStringList modifierIds(quint8 mods) {
    QStringList ids;
    for (int i : modifierOrder) if (mods >> i & 1) ids << modifierNames[i][0];
    return ids;
}

QStringList modifierLabels(quint8 mods) {
    QStringList labels;
    for (int i : modifierOrder) if (mods >> i & 1) labels << modifierNames[i][1];
    return labels;
}

bool forCharacter(QChar c, quint8 *mods, quint8 *usage) {
    static const QString plain = "abcdefghijklmnopqrstuvwxyz1234567890\n\x1b\b\t -=[]\\\x01;'`,./";
    static const QString shifted = "ABCDEFGHIJKLMNOPQRSTUVWXYZ!@#$%^&*()\x02\x02\x02\x02\x02_+{}|\x01:\"~<>?";
    qsizetype i = plain.indexOf(c);
    *mods = 0;
    if (i < 0) {
        i = shifted.indexOf(c);
        *mods = 0x02;
    }
    if (i < 0 || c == QChar(1) || c == QChar(2))
        return false;
    *usage = 0x04 + i;
    return true;
}

}
