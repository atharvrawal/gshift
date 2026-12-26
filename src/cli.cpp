#include "cli.h"

#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTextStream>

#include "monitor.h"
#include "mouse.h"
#include "onboard.h"
#include "store.h"

static const char *const usage = R"(gshift: configure a Logitech G402's onboard memory

  gshift                              open the window
  gshift status [--json]              show what is on the mouse
  gshift set BUTTON [--shift] ACTION  change one button and save it to the mouse
  gshift export FILE                  save what is on the mouse as a preset
  gshift import FILE                  put a preset on the mouse
  gshift factory                      put the factory settings on the mouse
  gshift monitor                      print presses and what the mouse sends

BUTTON is left, right, middle, g4, g5, g6, g7, or g8.
--shift changes what the button does while G-shift is held.
ACTION is one of:
  ctrl+shift+t   super+1   f13        a shortcut
  left-click   back   button-6        a mouse button
  volume-up   play-pause              a media key
  gshift   dpi-up   dpi-down   dpi-cycle   dpi-default   dpi-shift
  tilt-left   tilt-right              sideways scrolling
  "type:hello"                        typed text
  "macro once: ctrl+c wait:50 ctrl+v" a macro; "macro hold:" repeats it
                                      while the button is down
  off                                 nothing
)";

bool isCliCommand(const QString &argument) {
    static const QStringList commands{"status", "set", "export", "import", "factory", "monitor", "help", "--help", "-h"};
    return commands.contains(argument);
}

static void printStatus(const Mouse &mouse, const Config &config, bool json) {
    QTextStream out(stdout);
    if (json) {
        out << config.toJson();
        return;
    }
    out << mouse.info().name << ", firmware " << mouse.info().firmware << "\n\n";
    out << QString("%1%2%3\n").arg("", -8).arg("Normal", -34).arg("With G-shift held");
    for (int i = 0; i < config.normal.size(); ++i)
        out << QString("%1%2%3\n").arg(buttonIds[i], -8).arg(config.normal[i].toText(), -34).arg(config.shift[i].toText());
    QStringList levels;
    for (int i = 0; i < config.dpi.size(); ++i)
        levels << QString::number(config.dpi[i]) + (i == config.defaultDpi ? " (default)" : "") + (i == config.shiftDpi ? " (shift)" : "");
    out << "\nDPI      " << levels.join(", ") << "\nPolling  " << 1000 / config.pollingMs << " Hz\nMacros   "
        << Onboard::macroBytes(config) << " of " << Onboard::macroCapacity(mouse.info().sectorSize) << " bytes\n";
}

static int monitor(Mouse &mouse, const MouseNodes &nodes) {
    static QTextStream out(stdout);
    Monitor events;
    QObject::connect(&events, &Monitor::pressed, [](int mask) {
        QStringList names;
        for (int i = 0; i < buttonIds.size(); ++i) if (mask >> i & 1) names << buttonIds[i];
        out << "pressed  " << (names.isEmpty() ? QString("nothing") : names.join(" ")) << Qt::endl;
    });
    QObject::connect(&events, &Monitor::sent, [](const QString &binding) { out << "sent     " << binding << Qt::endl; });
    QObject::connect(&events, &Monitor::unplugged, qApp, [] { QCoreApplication::exit(1); });
    if (!events.start(nodes, mouse.pressFeature()))
        throw MouseError("Can’t listen to the mouse.");
    mouse.reportPresses(true);
    return QCoreApplication::exec();
}

int runCli(const QStringList &input) {
    QTextStream out(stdout), err(stderr);
    QStringList arguments = input;
    const bool json = arguments.removeAll("--json"), shift = arguments.removeAll("--shift");
    const QString command = arguments.value(0);
    if (command.contains("help") || command == "-h") {
        out << usage;
        return 0;
    }
    try {
        const MouseNodes nodes = findMouse();
        if (!nodes.found())
            throw MouseError("No G402 is plugged in.");
        Mouse mouse(std::make_unique<HidrawTransport>(nodes.control));
        const Config current = mouse.read();
        const Store store;
        const auto save = [&](const Config &config) {
            mouse.write(config, [&](const QHash<int, QByteArray> &sectors) { store.backUp(current, sectors); });
            printStatus(mouse, config, json);
        };

        if (command == "status") {
            printStatus(mouse, current, json);
        } else if (command == "monitor") {
            return monitor(mouse, nodes);
        } else if (command == "factory") {
            save(mouse.factoryConfig());
        } else if (command == "export" && arguments.size() == 2) {
            Store::writeFile(arguments[1], current.toJson());
        } else if (command == "import" && arguments.size() == 2) {
            save(Config::fromJson(Store::readFile(arguments[1]), current));
        } else if (command == "set" && arguments.size() == 3) {
            const int button = buttonIndex(arguments[1]);
            if (button < 0)
                throw MouseError(QString("There is no button “%1”. Use %2.").arg(arguments[1], buttonIds.join(", ")));
            const Binding binding = Binding::fromText(arguments[2]);
            if (shift && (binding.isGshift() || current.normal[button].isGshift()))
                throw MouseError("The G-shift button is G-shift in both layers. Set it without --shift.");
            Config config = current;
            (shift ? config.shift : config.normal)[button] = binding;
            config.pairGshift();
            save(config);
        } else {
            err << usage;
            return 1;
        }
    } catch (const std::exception &error) {
        err << error.what() << "\n";
        return 1;
    }
    return 0;
}
