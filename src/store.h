#pragma once

#include <QByteArray>
#include <QHash>
#include <QString>
#include <QStringList>

#include "binding.h"

// Presets in ~/.config/gshift/presets, and a copy of the mouse's memory from
// before every save in ~/.local/state/gshift/backups.
class Store {
public:
    explicit Store(const QString &presetDirectory = {}, const QString &backupDirectory = {});

    QStringList presets() const;
    void savePreset(const QString &name, const Config &config) const;
    Config loadPreset(const QString &name, const Config &base) const;
    void removePreset(const QString &name) const;

    QStringList backups() const;    // newest first, named by time
    void backUp(const Config &config, const QHash<int, QByteArray> &sectors) const;
    Config loadBackup(const QString &name, const Config &base) const;

    static void writeFile(const QString &path, const QByteArray &data);
    static QByteArray readFile(const QString &path);

private:
    QString presetPath(const QString &name) const;
    QString m_presets, m_backups;
};
