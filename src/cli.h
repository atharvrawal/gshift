#pragma once

#include <QStringList>

// Commands that need no display, so scripts and agents can drive the mouse.
bool isCliCommand(const QString &argument);
int runCli(const QStringList &arguments);
