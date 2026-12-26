#include "store.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QStandardPaths>
#include <stdexcept>

static QString tr(const char *text) { return QCoreApplication::translate("Store", text); }
[[noreturn]] static void fail(const QString &message) { throw std::runtime_error(message.toStdString()); }

static QStringList jsonNames(const QString &directory, QDir::SortFlags order) {
    QStringList names;
    for (const auto &file : QDir(directory).entryList({"*.json"}, QDir::Files, order))
        names << file.chopped(5);
    return names;
}

Store::Store(const QString &presetDirectory, const QString &backupDirectory)
    : m_presets(presetDirectory.isEmpty()
                    ? QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/gshift/presets"
                    : presetDirectory),
      m_backups(backupDirectory.isEmpty()
                    ? QStandardPaths::writableLocation(QStandardPaths::GenericStateLocation) + "/gshift/backups"
                    : backupDirectory) {}

QString Store::presetPath(const QString &name) const {
    if (name.trimmed().isEmpty() || name.contains('/') || name.startsWith('.'))
        fail(tr("A preset name can’t be empty, start with a dot, or contain a slash."));
    return m_presets + "/" + name.trimmed() + ".json";
}

void Store::writeFile(const QString &path, const QByteArray &data) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit())
        fail(tr("Can’t write %1: %2.").arg(path, file.errorString()));
}

QByteArray Store::readFile(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        fail(tr("Can’t read %1: %2.").arg(path, file.errorString()));
    return file.readAll();
}

QStringList Store::presets() const { return jsonNames(m_presets, QDir::Name | QDir::IgnoreCase); }
void Store::savePreset(const QString &name, const Config &config) const { writeFile(presetPath(name), config.toJson()); }
Config Store::loadPreset(const QString &name, const Config &base) const {
    return Config::fromJson(readFile(presetPath(name)), base);
}
void Store::removePreset(const QString &name) const {
    if (!QFile::moveToTrash(presetPath(name)))
        fail(tr("Can’t move the preset “%1” to the trash.").arg(name));
}

QStringList Store::backups() const { return jsonNames(m_backups, QDir::Name | QDir::Reversed); }

void Store::backUp(const Config &config, const QHash<int, QByteArray> &sectors) const {
    const QString name = m_backups + "/" + QDateTime::currentDateTime().toString("yyyy-MM-dd HH.mm.ss");
    writeFile(name + ".json", config.toJson());
    // The raw memory too, for anything the readable form can't express.
    QByteArray raw;
    for (int sector = 0; sector < sectors.size(); ++sector)
        raw += sectors[sector];
    writeFile(name + ".bin", raw);
}

Config Store::loadBackup(const QString &name, const Config &base) const {
    return Config::fromJson(readFile(m_backups + "/" + name + ".json"), base);
}
