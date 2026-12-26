#include "binding.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QStringList>
#include <stdexcept>

#include "keys.h"

const QStringList buttonIds{"left", "right", "middle", "g4", "g5", "g6", "g7", "g8"};

int buttonIndex(const QString &id) {
    static const QHash<QString, int> aliases{{"g1", 0}, {"g2", 1}, {"g3", 2}, {"back", 3}, {"forward", 4},
                                             {"sniper", 5}, {"dpi-down", 6}, {"dpi-up", 7}};
    const QString lower = id.toLower();
    const int index = buttonIds.indexOf(lower);
    return index >= 0 ? index : aliases.value(lower, -1);
}

namespace {

struct Named { int code; const char *id; const char *label; };

const QList<Named> mouseButtons{
    {0x0001, "left-click", QT_TRANSLATE_NOOP("Binding", "Left click")},
    {0x0002, "right-click", QT_TRANSLATE_NOOP("Binding", "Right click")},
    {0x0004, "middle-click", QT_TRANSLATE_NOOP("Binding", "Middle click")},
    {0x0008, "back", QT_TRANSLATE_NOOP("Binding", "Back")},
    {0x0010, "forward", QT_TRANSLATE_NOOP("Binding", "Forward")},
};

const QList<Named> functions{
    {0x01, "tilt-left", QT_TRANSLATE_NOOP("Binding", "Scroll left")},
    {0x02, "tilt-right", QT_TRANSLATE_NOOP("Binding", "Scroll right")},
    {0x03, "dpi-up", QT_TRANSLATE_NOOP("Binding", "DPI up")},
    {0x04, "dpi-down", QT_TRANSLATE_NOOP("Binding", "DPI down")},
    {0x05, "dpi-cycle", QT_TRANSLATE_NOOP("Binding", "Cycle DPI")},
    {0x06, "dpi-default", QT_TRANSLATE_NOOP("Binding", "Default DPI")},
    {0x07, "dpi-shift", QT_TRANSLATE_NOOP("Binding", "DPI shift")},
    {0x0b, "gshift", QT_TRANSLATE_NOOP("Binding", "G-shift")},
};

const Named *find(const QList<Named> &list, int code) {
    for (const auto &item : list) if (item.code == code) return &item;
    return nullptr;
}

const Named *find(const QList<Named> &list, const QString &id) {
    for (const auto &item : list) if (id == QLatin1String(item.id)) return &item;
    return nullptr;
}

QString tr(const char *text) { return QCoreApplication::translate("Binding", text); }

[[noreturn]] void fail(const QString &message) { throw std::runtime_error(message.toStdString()); }

int number(const QString &text, int low, int high) {
    bool ok = false;
    const int value = text.toInt(&ok, 0);
    if (!ok || value < low || value > high)
        fail(tr("“%1” has to be a number from %2 to %3.").arg(text).arg(low).arg(high));
    return value;
}

QString comboText(quint8 mods, quint8 key) {
    QStringList parts = Keys::modifierIds(mods);
    if (key) {
        const auto *info = Keys::byUsage(key);
        parts << (info ? QString(info->id) : QString("key-0x%1").arg(key, 2, 16, QChar('0')));
    }
    return parts.join('+');
}

QStringList comboLabels(quint8 mods, quint8 key) {
    QStringList parts = Keys::modifierLabels(mods);
    if (key) {
        const auto *info = Keys::byUsage(key);
        parts << (info ? QString::fromUtf8(info->label) : QString("0x%1").arg(key, 2, 16, QChar('0')));
    }
    return parts;
}

// Returns false when the text isn't a key combination at all.
bool parseCombo(const QString &text, quint8 *mods, quint8 *key) {
    *mods = *key = 0;
    const QStringList parts = text.split('+');
    for (int i = 0; i < parts.size(); ++i) {
        if (const quint8 mod = Keys::modifierById(parts[i])) {
            *mods |= mod;
            continue;
        }
        if (i != parts.size() - 1)
            return false;
        if (const auto *info = Keys::byId(parts[i])) {
            *key = info->usage;
        } else if (parts[i].startsWith("key-")) {
            *key = number(parts[i].mid(4), 1, 0xa4);
        } else {
            return false;
        }
    }
    return *mods || *key;
}

int parseMedia(const QString &text) {
    if (const auto *control = Keys::mediaById(text))
        return control->usage;
    if (text.startsWith("media-"))
        return number(text.mid(6), 1, 0x28c);
    return 0;
}

QString mediaText(int usage) {
    const auto *control = Keys::mediaByUsage(usage);
    return control ? QString(control->id) : QString("media-0x%1").arg(usage, 0, 16);
}

QString mediaLabel(int usage) {
    const auto *control = Keys::mediaByUsage(usage);
    return control ? QCoreApplication::translate("Keys", control->label)
                   : tr("Media 0x%1").arg(usage, 0, 16);
}

int parseMouse(const QString &text) {
    if (const auto *button = find(mouseButtons, text))
        return button->code;
    if (text.startsWith("button-"))
        return 1 << (number(text.mid(7), 1, 16) - 1);
    return 0;
}

QString mouseText(int bits) {
    if (const auto *button = find(mouseButtons, bits))
        return button->id;
    for (int i = 0; i < 16; ++i) if (bits == 1 << i) return QString("button-%1").arg(i + 1);
    return {};
}

QString mouseLabel(int bits) {
    if (const auto *button = find(mouseButtons, bits))
        return tr(button->label);
    for (int i = 0; i < 16; ++i) if (bits == 1 << i) return tr("Button %1").arg(i + 1);
    return {};
}

QString stepText(const Step &step) {
    switch (step.kind) {
    case Step::Tap: return comboText(step.mods, step.key);
    case Step::Down: return "down:" + comboText(step.mods, step.key);
    case Step::Up: return "up:" + comboText(step.mods, step.key);
    case Step::MediaTap: return mediaText(step.value);
    case Step::Wait: return QString("wait:%1").arg(step.value);
    case Step::Click: return mouseText(step.value);
    case Step::ButtonDown: return "down:" + mouseText(step.value);
    case Step::ButtonUp: return "up:" + mouseText(step.value);
    case Step::Scroll: return QString("scroll:%1").arg(step.value);
    case Step::Raw: return "raw:" + QString::fromLatin1(step.raw.toHex());
    }
    return {};
}

Step parseStep(const QString &token) {
    Step step;
    const QString head = token.section(':', 0, 0), rest = token.section(':', 1);
    if (head == "wait") {
        step.kind = Step::Wait;
        step.value = number(rest, 1, 65535);
        return step;
    }
    if (head == "scroll") {
        step.kind = Step::Scroll;
        step.value = number(rest, -127, 127);
        return step;
    }
    if (head == "raw") {
        step.kind = Step::Raw;
        step.raw = QByteArray::fromHex(rest.toLatin1());
        return step;
    }
    const bool down = head == "down" && token.contains(':'), up = head == "up" && token.contains(':');
    const QString what = down || up ? rest : token;
    if (const int bits = parseMouse(what)) {
        step.kind = down ? Step::ButtonDown : up ? Step::ButtonUp : Step::Click;
        step.value = bits;
        return step;
    }
    if (parseCombo(what, &step.mods, &step.key)) {
        step.kind = down ? Step::Down : up ? Step::Up : Step::Tap;
        return step;
    }
    if (const int usage = parseMedia(what); usage && !down && !up) {
        step.kind = Step::MediaTap;
        step.value = usage;
        return step;
    }
    fail(tr("“%1” isn’t a macro step.").arg(token));
}

QVariantMap describeStep(const Step &step) {
    QVariantMap map{{"text", stepText(step)}};
    QStringList caps;
    QString label;
    switch (step.kind) {
    case Step::Tap: caps = comboLabels(step.mods, step.key); break;
    case Step::Down: caps = comboLabels(step.mods, step.key); label = tr("hold"); break;
    case Step::Up: caps = comboLabels(step.mods, step.key); label = tr("let go"); break;
    case Step::MediaTap: label = mediaLabel(step.value); break;
    case Step::Wait: label = tr("%1 ms").arg(step.value); break;
    case Step::Click: label = mouseLabel(step.value); break;
    case Step::ButtonDown: label = tr("hold %1").arg(mouseLabel(step.value)); break;
    case Step::ButtonUp: label = tr("let go %1").arg(mouseLabel(step.value)); break;
    case Step::Scroll: label = step.value > 0 ? tr("Scroll up") : tr("Scroll down"); break;
    case Step::Raw: label = "0x" + QString::fromLatin1(step.raw.toHex()); break;
    }
    map["caps"] = caps;
    map["label"] = label;
    map["wait"] = step.kind == Step::Wait;
    return map;
}

// Macros the window offers ready made, which read better by name.
const QList<QPair<const char *, const char *>> namedMacros{
    {"macro once: left-click wait:40 left-click", QT_TRANSLATE_NOOP("Binding", "Double click")},
    {"macro hold: scroll:1 wait:40", QT_TRANSLATE_NOOP("Binding", "Scroll up")},
    {"macro hold: scroll:-1 wait:40", QT_TRANSLATE_NOOP("Binding", "Scroll down")},
};

// "Ctrl+C, Ctrl+V", or the text itself for a macro that types.
QString macroSummary(const QList<Step> &steps) {
    QStringList parts;
    bool typing = true;
    for (const auto &step : steps) {
        if (step.kind == Step::Wait)
            continue;
        const QVariantMap map = describeStep(step);
        const QString caps = map["caps"].toStringList().join('+'), label = map["label"].toString();
        parts << (caps.isEmpty() ? label : label.isEmpty() ? caps : label + " " + caps);
        typing &= step.kind == Step::Tap && step.mods == 0 && (step.key < 0x28 || step.key == 0x2c);
    }
    if (typing && parts.size() > 1) {
        for (QString &part : parts) part = part == "Space" ? QString(" ") : part.toLower();
        return "“" + parts.join(QString()) + "”";
    }
    return parts.join(", ");
}

const char *const repeatNames[] = {"once", "hold"};

}

Binding Binding::gshift() {
    Binding binding;
    binding.type = Function;
    binding.value = Config::GshiftCode;
    return binding;
}

QString Binding::toText() const {
    switch (type) {
    case Off: return "off";
    case Keys: return comboText(mods, key);
    case Mouse: return mouseText(value);
    case Media: return mediaText(value);
    case Function: return find(functions, value)->id;
    case Raw: return "raw:" + QString::fromLatin1(raw.toHex());
    case Macro: {
        QStringList tokens;
        for (const auto &step : steps) tokens << stepText(step);
        return QString("macro %1: %2").arg(repeatNames[repeat], tokens.join(' ')).trimmed();
    }
    }
    return {};
}

Binding Binding::fromText(const QString &input) {
    const QString text = input.trimmed();
    Binding binding;
    static const QRegularExpression macro("^macro(?:\\s+(\\w+))?\\s*:(.*)$",
                                          QRegularExpression::DotMatchesEverythingOption);
    static const QRegularExpression typed("^type\\s*:\\s?(.*)$", QRegularExpression::DotMatchesEverythingOption);

    if (const auto match = typed.match(text); match.hasMatch()) {
        binding.type = Macro;
        for (const QChar c : match.captured(1)) {
            Step step;
            if (!Keys::forCharacter(c, &step.mods, &step.key))
                fail(tr("The mouse can’t type “%1”; it only has US keyboard keys.").arg(c));
            binding.steps << step;
        }
        if (binding.steps.isEmpty())
            fail(tr("There is no text to type."));
        return binding;
    }
    const QString lower = text.toLower();
    if (const auto match = macro.match(lower); match.hasMatch()) {
        binding.type = Macro;
        const QString repeat = match.captured(1);
        // The mouse has a "repeat until canceled", but pressing the button again
        // only starts it over, so it would run until unplugged.
        if (repeat == "toggle")
            fail(tr("The G402 can’t stop a macro that repeats by itself. Use “hold” to repeat while the button is down."));
        if (!repeat.isEmpty() && repeat != "once" && repeat != "hold")
            fail(tr("A macro runs “once” or repeats on “hold”."));
        binding.repeat = repeat == "hold" ? Hold : Once;
        static const QRegularExpression space("\\s+");
        for (const auto &token : match.captured(2).split(space, Qt::SkipEmptyParts))
            binding.steps << parseStep(token);
        return binding;
    }
    if (lower == "off" || lower == "none")
        return binding;
    if (lower.startsWith("raw:")) {
        binding.type = Raw;
        binding.raw = QByteArray::fromHex(lower.mid(4).toLatin1());
        if (binding.raw.size() != 4)
            fail(tr("A raw binding is four bytes."));
        return binding;
    }
    if (lower == "g-shift")
        return gshift();
    if (const auto *function = find(functions, lower)) {
        binding.type = Function;
        binding.value = function->code;
        return binding;
    }
    if (const int bits = parseMouse(lower)) {
        binding.type = Mouse;
        binding.value = bits;
        return binding;
    }
    if (parseCombo(lower, &binding.mods, &binding.key)) {
        binding.type = Keys;
        return binding;
    }
    if (const int usage = parseMedia(lower)) {
        binding.type = Media;
        binding.value = usage;
        return binding;
    }
    fail(tr("“%1” isn’t something a button can do.").arg(input));
}

QVariantMap Binding::describe() const {
    QVariantMap map{{"spec", toText()}, {"caps", QStringList()}, {"text", QString()}};
    static const char *const kinds[] = {"off", "keys", "mouse", "media", "function", "macro", "raw"};
    map["kind"] = kinds[type];
    map["gshift"] = isGshift();
    switch (type) {
    case Off: map["text"] = tr("Nothing"); break;
    case Keys:
        map["caps"] = comboLabels(mods, key);
        map["mods"] = Keys::modifierIds(mods);
        map["key"] = key ? comboText(0, key) : QString();
        break;
    case Mouse: map["text"] = mouseLabel(value); break;
    case Media: map["text"] = mediaLabel(value); break;
    case Function: map["text"] = tr(find(functions, value)->label); break;
    case Raw: map["text"] = tr("Unknown (%1)").arg(QString::fromLatin1(raw.toHex(' '))); break;
    case Macro: {
        QVariantList list;
        for (const auto &step : steps) list << describeStep(step);
        map["steps"] = list;
        map["repeat"] = repeatNames[repeat];
        map["text"] = steps.isEmpty() ? tr("Empty macro") : macroSummary(steps);
        for (const auto &[spec, name] : namedMacros)
            if (map["spec"] == QLatin1String(spec)) map["text"] = tr(name);
        break;
    }
    }
    return map;
}

void Config::pairGshift() {
    for (int i = 0; i < normal.size() && i < shift.size(); ++i) {
        if (normal[i].isGshift())
            shift[i] = Binding::gshift();
        else if (shift[i].isGshift())
            shift[i] = Binding();
    }
}

QString Config::problem() const {
    bool canClick = false;
    for (const auto &binding : normal)
        canClick |= binding.type == Binding::Mouse && binding.value == 1;
    if (!canClick)
        return tr("No button is set to left click. Give one button left click so you can still use the mouse.");
    for (const auto *layer : {&normal, &shift}) {
        for (int i = 0; i < layer->size(); ++i) {
            const auto &binding = layer->at(i);
            if (binding.type == Binding::Raw && binding.raw.at(0) == 0)
                return tr("%1 has a macro this app can’t read. Set that button to something else first.")
                    .arg(buttonIds.value(i).toUpper());
            if (binding.type == Binding::Macro && binding.steps.isEmpty())
                return tr("%1 has an empty macro. Add a step to it, or set the button to something else.")
                    .arg(buttonIds.value(i).toUpper());
        }
    }
    if (dpi.isEmpty())
        return tr("There are no DPI levels. Add at least one.");
    return {};
}

QByteArray Config::toJson() const {
    QJsonObject buttons;
    for (int i = 0; i < normal.size(); ++i)
        buttons[buttonIds.value(i)] = QJsonObject{{"normal", normal[i].toText()}, {"gshift", shift[i].toText()}};
    QJsonArray levels;
    for (int level : dpi) levels << level;
    static const QHash<int, QString> lights{{1, "off"}, {2, "on"}, {4, "auto"}};
    const QJsonObject root{{"mouse", "G402"}, {"buttons", buttons}, {"dpi", levels}, {"default_dpi", defaultDpi},
                           {"shift_dpi", shiftDpi}, {"polling_hz", 1000 / pollingMs},
                           {"dpi_lights", lights.value(dpiLights, "auto")}};
    return QJsonDocument(root).toJson();
}

// Anything a preset leaves out keeps its value from base, so a preset can be
// just the buttons.
Config Config::fromJson(const QByteArray &json, const Config &base) {
    QJsonParseError error;
    const auto document = QJsonDocument::fromJson(json, &error);
    if (!document.isObject())
        fail(tr("This isn’t a gshift preset: %1.").arg(error.errorString()));
    const QJsonObject root = document.object();
    Config config = base;
    const QJsonObject buttons = root["buttons"].toObject();
    for (auto it = buttons.begin(); it != buttons.end(); ++it) {
        const int index = buttonIndex(it.key());
        if (index < 0 || index >= config.normal.size())
            fail(tr("The preset has a button this mouse doesn’t: %1.").arg(it.key()));
        const QJsonObject layers = it->toObject();
        if (layers.contains("normal"))
            config.normal[index] = Binding::fromText(layers["normal"].toString());
        if (layers.contains("gshift"))
            config.shift[index] = Binding::fromText(layers["gshift"].toString());
    }
    if (root.contains("dpi")) {
        config.dpi.clear();
        for (const auto &level : root["dpi"].toArray())
            config.dpi << level.toInt();
        if (config.dpi.isEmpty() || config.dpi.size() > 5)
            fail(tr("A preset needs one to five DPI levels."));
    }
    const int last = config.dpi.size() - 1;
    config.defaultDpi = qBound(0, root["default_dpi"].toInt(config.defaultDpi), last);
    config.shiftDpi = qBound(0, root["shift_dpi"].toInt(config.shiftDpi), last);
    if (root.contains("polling_hz")) {
        const int hz = root["polling_hz"].toInt();
        if (hz != 125 && hz != 250 && hz != 500 && hz != 1000)
            fail(tr("The polling rate has to be 125, 250, 500, or 1000."));
        config.pollingMs = 1000 / hz;
    }
    const QString lights = root["dpi_lights"].toString();
    if (!lights.isEmpty())
        config.dpiLights = lights == "off" ? 1 : lights == "on" ? 2 : 4;
    config.pairGshift();
    return config;
}
