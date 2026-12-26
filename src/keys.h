#pragma once

#include <QString>
#include <QList>

// Keyboard and media keys the mouse can send, by USB HID usage. The id is what
// presets and the command line use ("ctrl+shift+t"), the label is what a
// keycap shows, and evdev is the Linux key code used while recording.
namespace Keys {

struct Key {
    quint8 usage;
    const char *id;
    const char *label;
    int evdev;
};

struct Media {
    quint16 usage;
    const char *id;
    const char *label;
};

const QList<Key> &all();
const QList<Media> &media();

const Key *byUsage(quint8 usage);
const Key *byId(const QString &id);
const Key *byEvdev(int code);
const Media *mediaByUsage(quint16 usage);
const Media *mediaById(const QString &id);

// Modifier bits in HID order: left ctrl, shift, alt, super, then the right ones.
quint8 modifierByEvdev(int code);
quint8 modifierById(const QString &id);
QStringList modifierIds(quint8 mods);
QStringList modifierLabels(quint8 mods);

// The key and shift state that types a character on a US layout, or false.
bool forCharacter(QChar c, quint8 *mods, quint8 *usage);

}
