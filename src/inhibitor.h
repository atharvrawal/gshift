#pragma once

#include <QObject>
#include <QWindow>

struct wl_registry;
struct zwp_keyboard_shortcuts_inhibit_manager_v1;
struct zwp_keyboard_shortcuts_inhibitor_v1;

// While recording a shortcut, asks the compositor to pass its own shortcuts
// (Super + anything on Omarchy) to this window instead of acting on them.
class Inhibitor : public QObject {
    Q_OBJECT

public:
    explicit Inhibitor(QObject *parent = nullptr) : QObject(parent) {}
    ~Inhibitor() override;

    Q_INVOKABLE void hold(QWindow *window);
    Q_INVOKABLE void release();

private:
    bool connectToCompositor();

    wl_registry *m_registry = nullptr;
    zwp_keyboard_shortcuts_inhibit_manager_v1 *m_manager = nullptr;
    zwp_keyboard_shortcuts_inhibitor_v1 *m_inhibitor = nullptr;
};
