#include "onboard.h"

#include <QCoreApplication>
#include <QHash>
#include <QtAlgorithms>
#include <stdexcept>

namespace Onboard {

namespace {

enum Op : quint8 {
    OpNop = 0x00, OpWaitRelease = 0x01, OpRepeatWhileHeld = 0x02, OpRepeatForever = 0x03,
    OpWheel = 0x20, OpTilt = 0x21,
    OpDelay = 0x40, OpButtonDown = 0x41, OpButtonUp = 0x42, OpKeyDown = 0x43, OpKeyUp = 0x44,
    OpMediaDown = 0x45, OpMediaUp = 0x46,
    OpJump = 0x60, OpMove = 0x61,
    OpEnd = 0xff,
};

int opLength(quint8 op) {
    switch (op & 0xe0) {
    case 0x20: return 2;
    case 0x40: return 3;
    case 0x60: return 5;
    }
    return 1;
}

quint8 at(const QByteArray &data, int offset) { return static_cast<quint8>(data.at(offset)); }
int be16(const QByteArray &data, int offset) { return at(data, offset) << 8 | at(data, offset + 1); }

QByteArray op3(quint8 op, int high, int low) {
    return QByteArray(1, char(op)) + char(high) + char(low);
}
QByteArray op16(quint8 op, int value) { return op3(op, value >> 8 & 0xff, value & 0xff); }

QByteArray encodeStep(const Step &step) {
    switch (step.kind) {
    case Step::Tap: return op3(OpKeyDown, step.mods, step.key) + op3(OpKeyUp, step.mods, step.key);
    case Step::Down: return op3(OpKeyDown, step.mods, step.key);
    case Step::Up: return op3(OpKeyUp, step.mods, step.key);
    case Step::MediaTap: return op16(OpMediaDown, step.value) + op16(OpMediaUp, step.value);
    case Step::Wait: return op16(OpDelay, step.value);
    case Step::Click: return op16(OpButtonDown, step.value) + op16(OpButtonUp, step.value);
    case Step::ButtonDown: return op16(OpButtonDown, step.value);
    case Step::ButtonUp: return op16(OpButtonUp, step.value);
    case Step::Scroll: return QByteArray(1, char(OpWheel)) + char(step.value);
    case Step::Raw: return step.raw;
    }
    return {};
}

QByteArray encodeMacro(const Binding &binding) {
    QByteArray code;
    for (const auto &step : binding.steps) code += encodeStep(step);
    if (binding.repeat == Binding::Hold) code += char(OpRepeatWhileHeld);
    return code + char(OpEnd);
}

// Follows a macro through memory. Returns false if it isn't one.
bool decodeMacro(int sector, int offset, const SectorReader &read, Binding *binding) {
    QHash<int, QByteArray> sectors;
    for (int guard = 0; guard < 2048; ++guard) {
        if (!sectors.contains(sector)) {
            const QByteArray data = read(sector);
            if (!hasValidCrc(data))
                return false;
            sectors[sector] = data;
        }
        const QByteArray &data = sectors[sector];
        if (offset < 0 || offset >= data.size() - 2)
            return false;
        const quint8 op = at(data, offset);
        const int length = opLength(op);
        if (offset + length > data.size() - 2)
            return false;

        Step step;
        switch (op) {
        case OpEnd: return true;
        case OpRepeatWhileHeld: binding->repeat = Binding::Hold; return true;
        case OpRepeatForever:
            // Never offered, because nothing on the mouse stops it, but kept
            // when some other tool put it there.
            step.kind = Step::Raw;
            step.raw = data.mid(offset, 1);
            binding->steps << step;
            return true;
        case OpJump:
            sector = at(data, offset + 2);
            offset = be16(data, offset + 3);
            continue;
        case OpNop: offset += 1; continue;
        case OpKeyDown: case OpKeyUp:
            step.kind = op == OpKeyDown ? Step::Down : Step::Up;
            step.mods = at(data, offset + 1);
            step.key = at(data, offset + 2);
            break;
        case OpButtonDown: case OpButtonUp:
            step.kind = op == OpButtonDown ? Step::ButtonDown : Step::ButtonUp;
            step.value = be16(data, offset + 1);
            break;
        case OpDelay:
            step.kind = Step::Wait;
            step.value = be16(data, offset + 1);
            break;
        case OpWheel:
            step.kind = Step::Scroll;
            step.value = static_cast<qint8>(at(data, offset + 1));
            break;
        case OpWaitRelease: case OpTilt: case OpMove: case OpMediaDown: case OpMediaUp:
            step.kind = Step::Raw;
            step.raw = data.mid(offset, length);
            break;
        default: return false;
        }
        // Only single buttons have a text form.
        if ((op == OpButtonDown || op == OpButtonUp) && qPopulationCount(uint(step.value)) != 1) {
            step = Step{};
            step.kind = Step::Raw;
            step.raw = data.mid(offset, length);
        }
        offset += length;

        // A press straight followed by its release reads as one tap.
        auto &steps = binding->steps;
        if (!steps.isEmpty()) {
            Step &last = steps.last();
            if (step.kind == Step::Up && last.kind == Step::Down && step.mods == last.mods && step.key == last.key) {
                last.kind = Step::Tap;
                continue;
            }
            if (step.kind == Step::ButtonUp && last.kind == Step::ButtonDown && step.value == last.value) {
                last.kind = Step::Click;
                continue;
            }
            if (op == OpMediaUp && last.kind == Step::Raw && last.raw == QByteArray(1, char(OpMediaDown)) + step.raw.mid(1)) {
                last = Step{};
                last.kind = Step::MediaTap;
                last.value = be16(step.raw, 1);
                continue;
            }
        }
        steps << step;
    }
    return false;
}

Binding decodeBinding(const QByteArray &bytes, const SectorReader &read) {
    Binding binding;
    const quint8 type = at(bytes, 0), sub = at(bytes, 1);
    const int value = be16(bytes, 2);
    if (type == 0xff)
        return binding;
    if (type == 0x80 && sub == 1 && qPopulationCount(uint(value)) == 1) {
        binding.type = Binding::Mouse;
        binding.value = value;
        return binding;
    }
    if (type == 0x80 && sub == 2 && value) {
        binding.type = Binding::Keys;
        binding.mods = at(bytes, 2);
        binding.key = at(bytes, 3);
        return binding;
    }
    if (type == 0x80 && sub == 3 && value) {
        binding.type = Binding::Media;
        binding.value = value;
        return binding;
    }
    if (type == 0x90 && ((sub >= 1 && sub <= 7) || sub == Config::GshiftCode)) {
        binding.type = Binding::Function;
        binding.value = sub;
        return binding;
    }
    if (type == 0x00) {
        binding.type = Binding::Macro;
        if (decodeMacro(sub, value, read, &binding))
            return binding;
        binding = Binding();
    }
    binding.type = Binding::Raw;
    binding.raw = bytes;
    return binding;
}

QByteArray encodeBinding(const Binding &binding, int macroOffset) {
    switch (binding.type) {
    case Binding::Off: return QByteArray(4, '\xff');
    case Binding::Mouse: return QByteArray("\x80\x01", 2) + char(binding.value >> 8) + char(binding.value);
    case Binding::Keys: return QByteArray("\x80\x02", 2) + char(binding.mods) + char(binding.key);
    case Binding::Media: return QByteArray("\x80\x03", 2) + char(binding.value >> 8) + char(binding.value);
    case Binding::Function: return QByteArray(1, '\x90') + char(binding.value) + "\xff\xff";
    case Binding::Macro: return QByteArray(1, '\0') + char(MacroSector) + char(macroOffset >> 8) + char(macroOffset);
    case Binding::Raw: return binding.raw;
    }
    return {};
}

}

quint16 crc(const QByteArray &data, qsizetype length) {
    quint16 value = 0xffff;
    for (qsizetype i = 0; i < length; ++i) {
        value ^= quint16(static_cast<quint8>(data.at(i))) << 8;
        for (int bit = 0; bit < 8; ++bit)
            value = value & 0x8000 ? (value << 1) ^ 0x1021 : value << 1;
    }
    return value;
}

bool hasValidCrc(const QByteArray &sector) {
    return sector.size() > 2 && crc(sector, sector.size() - 2) == be16(sector, sector.size() - 2);
}

QByteArray withCrc(QByteArray sector) {
    const quint16 value = crc(sector, sector.size() - 2);
    sector[sector.size() - 2] = char(value >> 8);
    sector[sector.size() - 1] = char(value & 0xff);
    return sector;
}

Config decode(const QByteArray &profile, int buttonCount, const SectorReader &read) {
    Config config;
    config.pollingMs = qBound(1, int(at(profile, 0)), 8);
    for (int i = 0; i < DpiSlots; ++i) {
        const int level = at(profile, 3 + 2 * i) | at(profile, 4 + 2 * i) << 8;
        if (level == 0 || level == 0xffff)
            break;
        config.dpi << level;
    }
    const int last = qMax(0, int(config.dpi.size()) - 1);
    config.defaultDpi = qBound(0, int(at(profile, 1)), last);
    config.shiftDpi = qBound(0, int(at(profile, 2)), last);
    for (int i = 0; i < buttonCount; ++i) {
        config.normal << decodeBinding(profile.mid(NormalButtons + 4 * i, 4), read);
        config.shift << decodeBinding(profile.mid(ShiftButtons + 4 * i, 4), read);
    }
    return config;
}

int macroBytes(const Binding &binding) {
    return binding.type == Binding::Macro ? encodeMacro(binding).size() : 0;
}

int macroBytes(const Config &config) {
    QList<QByteArray> seen;
    int total = 0;
    for (const auto &binding : config.normal + config.shift) {
        if (binding.type != Binding::Macro)
            continue;
        const QByteArray code = encodeMacro(binding);
        if (seen.contains(code))
            continue;
        seen << code;
        total += code.size();
    }
    return total;
}

int macroCapacity(int sectorSize) { return sectorSize - 2; }

Image encode(const Config &config, const QByteArray &currentProfile) {
    const int size = currentProfile.size();
    Image image{currentProfile, QByteArray(size, '\xff')};
    const auto noMacros = [](int) { return QByteArray(); };

    image.profile[0] = char(config.pollingMs);
    image.profile[1] = char(config.defaultDpi);
    image.profile[2] = char(config.shiftDpi);
    for (int i = 0; i < DpiSlots; ++i) {
        const int level = config.dpi.value(i, 0);
        image.profile[3 + 2 * i] = char(level & 0xff);
        image.profile[4 + 2 * i] = char(level >> 8);
    }

    QHash<QByteArray, int> placed;  // identical macros share memory
    int next = 0;
    const auto place = [&](const Binding &binding, int offset) {
        int macroOffset = 0;
        if (binding.type == Binding::Macro) {
            const QByteArray code = encodeMacro(binding);
            if (!placed.contains(code)) {
                if (next + code.size() > macroCapacity(size))
                    throw std::runtime_error(QCoreApplication::translate("Onboard",
                        "The macros need %1 bytes and the mouse has room for %2. Shorten or remove one.")
                        .arg(macroBytes(config)).arg(macroCapacity(size)).toStdString());
                image.macros.replace(next, code.size(), code);
                placed[code] = next;
                next += code.size();
            }
            macroOffset = placed[code];
        } else if (decodeBinding(currentProfile.mid(offset, 4), noMacros) == binding) {
            return;
        }
        image.profile.replace(offset, 4, encodeBinding(binding, macroOffset));
    };
    for (int i = 0; i < config.normal.size(); ++i) {
        place(config.normal[i], NormalButtons + 4 * i);
        place(config.shift[i], ShiftButtons + 4 * i);
    }
    image.profile = withCrc(image.profile);
    image.macros = withCrc(image.macros);
    return image;
}

}
