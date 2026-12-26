#include "inhibitor.h"

#include <QGuiApplication>
#include <QtGui/qpa/qplatformwindow_p.h>
#include <cstring>
#include <wayland-client.h>

#include "wayland-keyboard-shortcuts-inhibit-unstable-v1-client-protocol.h"

Inhibitor::~Inhibitor() { release(); }

bool Inhibitor::connectToCompositor() {
    if (m_manager)
        return true;
    auto *wayland = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();
    if (!wayland || m_registry)
        return false;

    // A queue of our own, so waiting for the answer doesn't run Qt's events.
    wl_event_queue *queue = wl_display_create_queue(wayland->display());
    auto *wrapped = static_cast<wl_display *>(wl_proxy_create_wrapper(wayland->display()));
    wl_proxy_set_queue(reinterpret_cast<wl_proxy *>(wrapped), queue);
    m_registry = wl_display_get_registry(wrapped);
    wl_proxy_wrapper_destroy(wrapped);

    static const wl_registry_listener listener{
        [](void *data, wl_registry *registry, uint32_t name, const char *interface, uint32_t) {
            if (std::strcmp(interface, zwp_keyboard_shortcuts_inhibit_manager_v1_interface.name) == 0)
                static_cast<Inhibitor *>(data)->m_manager = static_cast<zwp_keyboard_shortcuts_inhibit_manager_v1 *>(
                    wl_registry_bind(registry, name, &zwp_keyboard_shortcuts_inhibit_manager_v1_interface, 1));
        },
        [](void *, wl_registry *, uint32_t) {},
    };
    wl_registry_add_listener(m_registry, &listener, this);
    wl_display_roundtrip_queue(wayland->display(), queue);
    return m_manager;
}

void Inhibitor::hold(QWindow *window) {
    if (m_inhibitor || !window || !connectToCompositor())
        return;
    auto *wayland = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();
    auto *native = window->nativeInterface<QNativeInterface::Private::QWaylandWindow>();
    if (native && native->surface() && wayland->seat())
        m_inhibitor = zwp_keyboard_shortcuts_inhibit_manager_v1_inhibit_shortcuts(m_manager, native->surface(), wayland->seat());
}

void Inhibitor::release() {
    if (m_inhibitor)
        zwp_keyboard_shortcuts_inhibitor_v1_destroy(m_inhibitor);
    m_inhibitor = nullptr;
}
