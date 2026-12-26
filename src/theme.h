#pragma once

#include <QFileSystemWatcher>
#include <QHash>
#include <QObject>
#include <QProcess>
#include <QTimer>

class Theme : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString accent READ accent NOTIFY changed)
    Q_PROPERTY(QString accentForeground READ accentForeground NOTIFY changed)
    Q_PROPERTY(int radius READ radius NOTIFY changed)
    // The rest of the desktop palette, so the window belongs next to the others.
    Q_PROPERTY(QString background READ background NOTIFY changed)
    Q_PROPERTY(QString well READ well NOTIFY changed)
    Q_PROPERTY(QString raised READ raised NOTIFY changed)
    Q_PROPERTY(QString line READ line NOTIFY changed)
    Q_PROPERTY(QString text READ text NOTIFY changed)
    Q_PROPERTY(QString dim READ dim NOTIFY changed)
    Q_PROPERTY(QString warning READ warning NOTIFY changed)
    Q_PROPERTY(bool dark READ dark NOTIFY changed)

public:
    explicit Theme(const QString &currentDirectory = {}, QObject *parent = nullptr, const QString &hyprctl = {});
    ~Theme() override;

    QString accent() const { return m_accent; }
    QString accentForeground() const;
    int radius() const { return m_radius; }

    QString background() const { return color("background", "#1c1c1e"); }
    QString text() const { return color("foreground", "#dcdcd6"); }
    // Steps between background and text, mixed here because not every theme
    // names them and some name them too close together to tell apart.
    QString well() const { return mix(dark() ? "#000000" : text(), dark() ? .22 : .06); }
    QString raised() const { return mix(text(), .09); }
    QString line() const { return mix(text(), .2); }
    QString dim() const { return mix(text(), .66); }
    QString warning() const { return color("bright_yellow", "#d08a4a"); }
    bool dark() const;

    static QHash<QString, QString> readColors(const QString &path);

signals:
    void changed();

private:
    void reload();
    void refreshRounding();
    QString color(const QString &name, const QString &fallback) const { return m_colors.value(name, fallback); }
    QString mix(const QString &over, double amount) const;

    QString m_directory;
    QString m_accent = "#FFD60A";
    QHash<QString, QString> m_colors;
    QFileSystemWatcher m_watcher;
    QTimer m_debounce;
    QString m_hyprctl;
    int m_radius = 0;
    QProcess m_roundingProcess;
    QTimer m_roundingPoll, m_roundingTimeout;
};
