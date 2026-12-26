QT += core gui testlib
CONFIG += c++20 testcase
TARGET = gshift_tests
TEMPLATE = app

INCLUDEPATH += ../src

HEADERS += fakemouse.h ../src/backend.h ../src/binding.h ../src/keys.h ../src/monitor.h ../src/mouse.h ../src/onboard.h \
           ../src/store.h ../src/theme.h ../src/translator.h
SOURCES += gshift_tests.cpp ../src/backend.cpp ../src/binding.cpp ../src/keys.cpp ../src/monitor.cpp \
           ../src/mouse.cpp ../src/onboard.cpp ../src/store.cpp ../src/theme.cpp ../src/translator.cpp
