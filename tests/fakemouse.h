#pragma once

// A simulated G402 for tests.

#include <QHash>
#include <QList>
#include <memory>

#include "mouse.h"
#include "onboard.h"

inline QByteArray hex(const char *text) { return QByteArray::fromHex(text); }

// The profile as read from a real G402, with a recognizable pattern where that
// mouse keeps bytes this app doesn't understand.
inline QByteArray realProfile() {
    QByteArray sector(1024, '\xff');
    sector.replace(0, 18, hex("01 00 00 f0 03 00 00 00 00 00 00 00 00 ff ff ff ff 00"));
    sector.replace(32, 32, hex("80010001 80010002 80010004 80010008 80010010 900bffff 9004ffff 9003ffff"));
    sector.replace(96, 32, hex("ffffffff ffffffff ffffffff ffffffff ffffffff 900bffff ffffffff ffffffff"));
    for (int i = 160; i < 1022; ++i) sector[i] = char(i * 7);
    return Onboard::withCrc(sector);
}

// A G402 as seen over HID++.
struct Memory {
    QHash<int, QByteArray> sectors;
    QList<int> written;
    QList<int> modes;       // onboard is 1, host is 2
    int lights = 4;
    int dpiIndex = 0;
    int refuseAfter = -1;   // fail the write after this many lines
    bool corrupt = false;
};

class FakeTransport : public Transport {
public:
    explicit FakeTransport(std::shared_ptr<Memory> memory) : m(std::move(memory)) {}

    QByteArray call(int feature, int function, const QByteArray &p) override {
        static const QList<int> pages{0x0000, 0x0003, 0x0005, 0x1300, 0x2201, 0x8100, 0x8110};
        auto u8 = [&](int i) { return i < p.size() ? int(static_cast<quint8>(p.at(i))) : 0; };
        auto reply = [](QByteArray data) { return data.leftJustified(16, '\0'); };
        switch (pages.value(feature)) {
        case 0x0000: return reply(QByteArray(1, char(pages.indexOf(u8(0) << 8 | u8(1)))));
        case 0x0003: return reply(hex("0055202020 9003 0020").replace(4, 2, hex("9003")));
        case 0x0005: return function == 0 ? reply(QByteArray(1, 4)) : reply(QByteArray("G402").mid(u8(0)));
        case 0x1300:
            if (function == 7) m->lights = u8(1);
            return reply(QByteArray(1, '\0') + char(m->lights));
        case 0x2201: return function == 1 ? reply(hex("0000fce0540fc0")) : reply(hex("0003f0"));
        case 0x8110: return reply({});
        }
        switch (function) {
        case 0: return reply(hex("0101010101080304000a01"));
        case 1: m->modes << u8(0); return reply({});
        case 2: return reply(hex("01"));
        case 5: return m->sectors.value(u8(0) << 8 | u8(1)).mid(u8(2) << 8 | u8(3), 16);
        case 6: m_sector = u8(0) << 8 | u8(1); m_data.clear(); return reply({});
        case 7:
            if (m->refuseAfter >= 0 && m_data.size() / 16 >= m->refuseAfter) throw MouseError("unplugged");
            m_data += p;
            return reply({});
        case 8:
            if (m->corrupt) m_data[40] = char(m_data[40] ^ 1);
            m->sectors[m_sector] = m_data;
            m->written << m_sector;
            return reply({});
        case 0xc: m->dpiIndex = u8(0); return reply({});
        }
        return reply({});
    }

private:
    std::shared_ptr<Memory> m;
    int m_sector = 0;
    QByteArray m_data;
};

// What a G402 holds when it was set up once: a directory, that profile, room
// for macros, and the factory profile in read-only memory.
inline std::shared_ptr<Memory> pluggedInMouse() {
    auto memory = std::make_shared<Memory>();
    QByteArray directory(1024, '\xff');
    directory.replace(0, 4, hex("000101ff"));
    memory->sectors[0] = Onboard::withCrc(directory);
    memory->sectors[1] = realProfile();
    memory->sectors[2] = QByteArray(1024, '\xff');
    QByteArray rom = realProfile();
    rom.replace(0, 13, hex("01 02 00 a401 4803 3c06 780c 0000"));
    rom.replace(52, 4, hex("9007ffff"));
    rom.replace(116, 4, hex("ffffffff"));
    memory->sectors[0x101] = rom;
    return memory;
}
