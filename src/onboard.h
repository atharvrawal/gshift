#pragma once

#include <QByteArray>
#include <functional>

#include "binding.h"

// The G402's onboard memory: 1 KB sectors, each ending in a CRC. Sector 0 lists
// the profiles, sector 1 is the one profile, and sector 2 holds its macros.
// Layout per libratbag, Solaar, and hidpp, and checked against a real G402.
namespace Onboard {

constexpr int ProfileSector = 0x0001;
constexpr int MacroSector = 0x0002;
constexpr int RomProfileSector = 0x0101;
constexpr int NormalButtons = 32;   // offset of the normal layer
constexpr int ShiftButtons = 96;    // offset of the G-shift layer
constexpr int DpiSlots = 5;

quint16 crc(const QByteArray &data, qsizetype length);
bool hasValidCrc(const QByteArray &sector);
QByteArray withCrc(QByteArray sector);

using SectorReader = std::function<QByteArray(int sector)>;

// Never throws for odd content: what it can't read becomes a Raw binding.
Config decode(const QByteArray &profile, int buttonCount, const SectorReader &read);

struct Image {
    QByteArray profile;
    QByteArray macros;
};

// Builds the sectors for config on top of the profile that is already there, so
// bytes this app doesn't know about, and bindings that didn't change, are kept
// exactly. Throws std::runtime_error when the macros don't fit.
Image encode(const Config &config, const QByteArray &currentProfile);

int macroBytes(const Binding &binding);     // memory one macro takes
int macroBytes(const Config &config);       // memory all of them take
int macroCapacity(int sectorSize = 1024);

}
