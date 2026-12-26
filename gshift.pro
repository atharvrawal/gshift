QT += core gui qml quick quickcontrols2 waylandclient gui-private

CONFIG += c++20 release link_pkgconfig wayland-scanner
TARGET = gshift
TEMPLATE = app
PKGCONFIG += wayland-client

# Only the plain C protocol is used, so the Qt flavored wrappers are left out.
PROTOCOL = $$system(pkg-config --variable=pkgdatadir wayland-protocols)/unstable/keyboard-shortcuts-inhibit/keyboard-shortcuts-inhibit-unstable-v1.xml
WAYLANDCLIENTSOURCES += $$PROTOCOL

HEADERS += \
    src/backend.h \
    src/binding.h \
    src/cli.h \
    src/inhibitor.h \
    src/keys.h \
    src/monitor.h \
    src/mouse.h \
    src/onboard.h \
    src/store.h \
    src/theme.h \
    src/translator.h

SOURCES += \
    src/main.cpp \
    src/backend.cpp \
    src/binding.cpp \
    src/cli.cpp \
    src/inhibitor.cpp \
    src/keys.cpp \
    src/monitor.cpp \
    src/mouse.cpp \
    src/onboard.cpp \
    src/store.cpp \
    src/theme.cpp \
    src/translator.cpp

RESOURCES += src/resources.qrc
