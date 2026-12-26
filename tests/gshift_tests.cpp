#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include "backend.h"
#include "binding.h"
#include "fakemouse.h"
#include "keys.h"
#include "monitor.h"
#include "mouse.h"
#include "onboard.h"
#include "store.h"
#include "theme.h"
#include "translator.h"

class GshiftTests : public QObject {
    Q_OBJECT

private:
    std::shared_ptr<Memory> memory;
    std::unique_ptr<QTemporaryDir> dir;

    std::unique_ptr<Mouse> mouse() const { return std::make_unique<Mouse>(std::make_unique<FakeTransport>(memory)); }
    static Binding b(const char *text) { return Binding::fromText(QString::fromUtf8(text)); }

private slots:
    void init() {
        dir = std::make_unique<QTemporaryDir>();
        memory = pluggedInMouse();
    }

    void bindingsReadBackAsWritten_data() {
        QTest::addColumn<QString>("text");
        for (const char *text : {"off", "ctrl+t", "super+ctrl+alt+shift+f13", "super", "left", "left-click", "back",
                                 "button-8", "volume-up", "media-0x1b1", "gshift", "dpi-shift", "tilt-left", "raw:90080000",
                                 "macro once: ctrl+c wait:50 ctrl+v", "macro hold: f19 wait:100",
                                 "macro once: down:shift a up:shift left-click scroll:-1 volume-up down:back up:back raw:01"})
            QTest::newRow(text) << text;
    }
    void bindingsReadBackAsWritten() {
        QFETCH(QString, text);
        QCOMPARE(Binding::fromText(text).toText(), text);
    }

    void looseSpellingIsUnderstood() {
        QCOMPARE(b("Shift+CTRL+T").toText(), QString("ctrl+shift+t"));
        QCOMPARE(b("win+1").toText(), QString("super+1"));
        QCOMPARE(b("G-Shift").toText(), QString("gshift"));
        QCOMPARE(b("type:Hi!").toText(), QString("macro once: shift+h i shift+1"));
    }

    void macrosAreDescribedByWhatTheyDo() {
        QCOMPARE(b("macro once: ctrl+c wait:50 ctrl+v").describe()["text"].toString(), QString("Ctrl+C, Ctrl+V"));
        QCOMPARE(b("type:gg wp").describe()["text"].toString(), QString("“gg wp”"));
        QCOMPARE(b("macro hold: scroll:1 wait:40").describe()["text"].toString(), QString("Scroll up"));
    }

    void nonsenseIsRefused_data() {
        QTest::addColumn<QString>("text");
        for (const char *text : {"", "ctrl+", "t+ctrl", "banana", "ctrl+banana", "button-0", "button-17", "macro once: banana",
                                 "macro once: wait:0", "macro once: wait:70000", "raw:12", "macro toggle: a", "macro thrice: a", "type:", "type:é"})
            QTest::newRow(text) << text;
    }
    void nonsenseIsRefused() {
        QFETCH(QString, text);
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, Binding::fromText(text));
    }

    void crcMatchesTheMouse() {
        // Sector 0 of a real G402 is 00 01 01, then 0xff, then this CRC.
        QByteArray directory(1024, '\xff');
        directory.replace(0, 3, hex("000101"));
        QCOMPARE(Onboard::withCrc(directory).right(2), hex("efd0"));
    }

    void readsARealProfile() {
        const Config config = mouse()->read();
        QStringList normal, shift;
        for (const auto &binding : config.normal) normal << binding.toText();
        for (const auto &binding : config.shift) shift << binding.toText();
        QCOMPARE(normal, QStringList({"left-click", "right-click", "middle-click", "back", "forward", "gshift", "dpi-down", "dpi-up"}));
        QCOMPARE(shift, QStringList({"off", "off", "off", "off", "off", "gshift", "off", "off"}));
        QCOMPARE(config.dpi, QList<int>{1008});
        QCOMPARE(config.pollingMs, 1);
    }

    void readsTheMousesDescription() {
        const auto m = mouse();
        QCOMPARE(m->info().name, QString("G402"));
        QCOMPARE(m->info().buttons, 8);
        QCOMPARE(m->info().sectorSize, 1024);
        QCOMPARE(QList<int>({m->info().dpiMin, m->info().dpiStep, m->info().dpiMax}), QList<int>({252, 84, 4032}));
    }

    void writingChangesOnlyWhatChanged() {
        const auto m = mouse();
        Config config = m->read();
        config.normal[4] = b("ctrl+t");
        config.shift[4] = b("super+shift+f17");
        const QByteArray before = memory->sectors[1];
        m->write(config);
        const QByteArray after = memory->sectors[1];
        QCOMPARE(after.mid(48, 4), hex("80020117"));
        QCOMPARE(after.mid(112, 4), hex("80020a6c"));
        QList<int> differing;
        for (int i = 0; i < 1022; ++i) if (before[i] != after[i]) differing << i;
        for (int i : differing) QVERIFY2((i >= 48 && i < 52) || (i >= 112 && i < 116), qPrintable(QString::number(i)));
        QVERIFY(Onboard::hasValidCrc(after));
        QCOMPARE(memory->written, QList<int>{1});       // the macro sector is left alone
        QCOMPARE(m->read(), config);
    }

    void savingTheSameThingWritesNothing() {
        const auto m = mouse();
        m->write(m->read());
        QCOMPARE(memory->written, QList<int>());
    }

    void macrosSurviveTheMouse() {
        const auto m = mouse();
        Config config = m->read();
        config.normal[6] = b("macro once: f15 wait:50 shift+f16");
        // Long enough that the next macro starts past the first 256 bytes.
        config.shift[6] = b(qPrintable("macro once: " + QString("a ").repeated(60).trimmed()));
        config.shift[7] = b("macro hold: scroll:1 wait:30");
        m->write(config);
        QCOMPARE(memory->written, QList<int>({2, 1}));  // macros go first
        QCOMPARE(m->read(), config);
        QCOMPARE(memory->sectors[2].left(16), hex("43006a 44006a 400032 43026b 44026b ff"));
        QCOMPARE(memory->sectors[1].mid(120, 2), hex("0002"));
        QVERIFY(static_cast<quint8>(memory->sectors[1][126]) >= 1);
    }

    void equalMacrosShareMemory() {
        Config config = mouse()->read();
        config.normal[6] = config.shift[7] = b("macro once: a b c");
        QCOMPARE(Onboard::macroBytes(config), 19);
    }

    void macrosThatDontFitAreRefused() {
        const auto m = mouse();
        Config config = m->read();
        config.normal[6] = b(qPrintable("macro once: " + QString("a ").repeated(171)));
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, m->write(config));
        QCOMPARE(memory->written, QList<int>());
    }

    void unknownBindingsAreKept() {
        QByteArray profile = memory->sectors[1];
        profile.replace(56, 4, hex("90080000"));
        memory->sectors[1] = Onboard::withCrc(profile);
        const auto m = mouse();
        Config config = m->read();
        QCOMPARE(config.normal[6].toText(), QString("raw:90080000"));
        config.normal[7] = b("f13");
        m->write(config);
        QCOMPARE(memory->sectors[1].mid(56, 4), hex("90080000"));
    }

    void unreadableMacrosAreNotOverwritten() {
        QByteArray profile = memory->sectors[1];
        profile.replace(56, 4, hex("00020000"));    // points at a sector with no CRC
        memory->sectors[1] = Onboard::withCrc(profile);
        const auto m = mouse();
        Config config = m->read();
        QCOMPARE(config.normal[6].type, Binding::Raw);
        config.normal[7] = b("f13");
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, m->write(config));
        QCOMPARE(memory->written, QList<int>());
    }

    void aForeignEndlessMacroIsKept() {
        QByteArray macros(1024, '\xff');
        macros.replace(0, 8, hex("43006f 44006f 03ff"));
        memory->sectors[2] = Onboard::withCrc(macros);
        QByteArray profile = memory->sectors[1];
        profile.replace(56, 4, hex("00020000"));
        memory->sectors[1] = Onboard::withCrc(profile);
        const auto m = mouse();
        Config config = m->read();
        QCOMPARE(config.normal[6].toText(), QString("macro once: f20 raw:03"));
        config.normal[7] = b("f13");
        m->write(config);
        QCOMPARE(memory->sectors[2], Onboard::withCrc(macros));
    }

    void clicksCanBeKeptUnderGshift() {
        Backend backend([this] { return mouse(); }, Store(dir->filePath("p"), dir->filePath("b")));
        backend.connectMouse();
        QVERIFY(backend.clicksLost());
        backend.keepClicks();
        QVERIFY(!backend.clicksLost());
        QCOMPARE(backend.config().shift[0].toText(), QString("left-click"));
        QCOMPARE(backend.config().shift[2].toText(), QString("middle-click"));
        backend.setBinding(5, false, "off");
        backend.setBinding(0, true, "off");
        QVERIFY(!backend.clicksLost());     // nothing to lose without G-shift
    }

    void savingStopsWhatIsRunning() {
        const auto m = mouse();
        Config config = m->read();
        config.normal[7] = b("f13");
        m->write(config);
        QCOMPARE(memory->modes, QList<int>({2, 1}));
    }

    void leftClickCantBeLost() {
        const auto m = mouse();
        Config config = m->read();
        config.normal[0] = b("a");
        QVERIFY(!config.problem().isEmpty());
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, m->write(config));
        config.normal[3] = b("left-click");
        QVERIFY(config.problem().isEmpty());
    }

    void gshiftIsPairedAcrossLayers() {
        Config config = mouse()->read();
        config.normal[3] = Binding::gshift();
        config.normal[5] = b("dpi-shift");
        config.pairGshift();
        QVERIFY(config.shift[3].isGshift());
        QCOMPARE(config.shift[5].type, Binding::Off);
    }

    void aBadWriteIsNoticed() {
        const auto m = mouse();
        Config config = m->read();
        config.normal[7] = b("f13");
        memory->corrupt = true;
        QVERIFY_THROWS_EXCEPTION(MouseError, m->write(config));
    }

    void aBrokenProfileReadsAsFactory() {
        memory->sectors[1][40] = 0;
        const auto m = mouse();
        const Config config = m->read();
        QCOMPARE(config.normal[5].toText(), QString("dpi-shift"));
        QCOMPARE(config.dpi, QList<int>({420, 840, 1596, 3192}));
        m->write(config);
        QVERIFY(Onboard::hasValidCrc(memory->sectors[1]));
    }

    void presetsRoundTripAndMerge() {
        Config config = mouse()->read();
        config.shift[3] = b("macro hold: f19 wait:100");
        config.dpi = {420, 1008, 4032};
        config.defaultDpi = 1;
        const Config base = mouse()->read();
        QCOMPARE(Config::fromJson(config.toJson(), base), config);
        const Config partial = Config::fromJson(R"({"buttons": {"back": {"normal": "f13"}}})", base);
        QCOMPARE(partial.normal[3].toText(), QString("f13"));
        QCOMPARE(partial.dpi, base.dpi);
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, Config::fromJson("[]", base));
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, Config::fromJson(R"({"buttons": {"g9": {}}})", base));
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, Config::fromJson(R"({"dpi": []})", base));
    }

    void backendEditsUndoAndSave() {
        const Store store(dir->filePath("presets"), dir->filePath("backups"));
        Backend backend([this] { return mouse(); }, store);
        backend.connectMouse();
        QCOMPARE(backend.status(), QString("ready"));
        QCOMPARE(backend.changes(), 0);

        backend.setBinding(4, false, "ctrl+t");
        backend.setBinding(4, true, "super+1");
        QCOMPARE(backend.changes(), 2);
        backend.undo();
        QCOMPARE(backend.changes(), 1);
        backend.redo();

        QSignalSpy notices(&backend, &Backend::notice);
        backend.setBinding(4, true, "banana");
        QCOMPARE(notices.count(), 1);
        QCOMPARE(backend.changes(), 2);

        backend.save();
        QCOMPARE(backend.changes(), 0);
        QCOMPARE(memory->sectors[1].mid(48, 4), hex("80020117"));
        QCOMPARE(backend.backups().size(), 1);

        backend.loadBackup(backend.backups().first());
        QCOMPARE(backend.config().normal[4].toText(), QString("forward"));
        backend.save();
        QCOMPARE(memory->sectors[1], realProfile());    // back to exactly what it was
    }

    void aMouseThatCantBeReadSaysWhyAndKeepsSayingIt() {
        bool broken = true;
        Backend backend([&] {
            if (broken) throw MouseError("no permission");
            return mouse();
        }, Store(dir->filePath("p"), dir->filePath("b")));
        backend.connectMouse();
        QCOMPARE(backend.status(), QString("error"));
        QCOMPARE(backend.statusMessage(), QString("no permission"));
        QSignalSpy changes(&backend, &Backend::statusChanged);
        backend.connectMouse();
        QCOMPARE(changes.count(), 0);
        broken = false;
        backend.connectMouse();
        QCOMPARE(backend.status(), QString("ready"));
    }

    void aFailedSaveKeepsTheEdits() {
        Backend backend([this] { return mouse(); }, Store(dir->filePath("p"), dir->filePath("b")));
        backend.connectMouse();
        backend.setBinding(4, true, "macro hold: f19 wait:100");
        memory->refuseAfter = 3;
        QSignalSpy notices(&backend, &Backend::notice);
        backend.save();
        QCOMPARE(notices.count(), 1);
        QVERIFY(notices[0][1].toBool());
        QCOMPARE(backend.changes(), 1);
        memory->refuseAfter = -1;
        backend.save();
        QCOMPARE(backend.changes(), 0);
        QCOMPARE(mouse()->read().shift[4].toText(), QString("macro hold: f19 wait:100"));
    }

    void backendKnowsWhenGshiftIsHeld() {
        Backend backend([this] { return mouse(); }, Store(dir->filePath("p"), dir->filePath("b")));
        backend.connectMouse();
        QSignalSpy presses(&backend, &Backend::buttonPressed);
        backend.setPressed(1 << 5);
        QVERIFY(backend.gshiftHeld());
        backend.setPressed(1 << 5 | 1 << 4);
        QCOMPARE(presses.count(), 2);
        QCOMPARE(presses[0], QVariantList({5, false}));
        QCOMPARE(presses[1], QVariantList({4, true}));
        backend.setPressed(1 << 4);
        QVERIFY(!backend.gshiftHeld());
    }

    void dpiSnapsToWhatTheSensorCanDo() {
        Backend backend([this] { return mouse(); }, Store(dir->filePath("p"), dir->filePath("b")));
        backend.connectMouse();
        backend.setDpi(0, 1000);
        QCOMPARE(backend.dpi().first().toInt(), 1008);
        backend.setDpi(0, 99999);
        QCOMPARE(backend.dpi().first().toInt(), 4032);
        backend.setDpi(0, 420);
        backend.addDpi();
        backend.addDpi();
        QCOMPARE(backend.dpi(), QVariantList({420, 840, 1260}));
        backend.setDefaultDpi(2);
        backend.removeDpi(0);
        QCOMPARE(backend.defaultDpi(), 1);
        QCOMPARE(backend.shiftDpi(), 0);
    }

    void monitorNamesWhatTheMouseSends() {
        Monitor monitor;
        QSignalSpy sent(&monitor, &Monitor::sent);
        monitor.handleControl(hex("01 03 00 00 00 00 00 00"));
        monitor.handleControl(hex("01 03 17 00 00 00 00 00"));
        monitor.handleControl(hex("01 00 00 00 00 00 00 00"));
        monitor.handleControl(hex("03 e9 00 00 00"));
        monitor.handlePointer(hex("08 00 00 00 00 00 00 00"));
        monitor.handlePointer(hex("08 00 05 00 05 00 00 00"));
        QStringList all;
        for (const auto &arguments : sent) all << arguments[0].toString();
        QCOMPARE(all, QStringList({"ctrl+shift", "ctrl+shift+t", "volume-up", "back"}));
    }

    void keysFollowTheirPlaceOnTheKeyboard() {
        Backend backend([this] { return mouse(); }, Store(dir->filePath("p"), dir->filePath("b")));
        QCOMPARE(backend.keyFromScanCode(30 + 8)["id"].toString(), QString("a"));
        QCOMPARE(backend.keyFromScanCode(125 + 8)["id"].toString(), QString("super"));
        QVERIFY(backend.keyFromScanCode(125 + 8)["modifier"].toBool());
        QVERIFY(backend.keyFromScanCode(5000).isEmpty());
    }

    void presetNamesStayInTheirFolder() {
        const Store store(dir->filePath("presets"), dir->filePath("backups"));
        const Config config = mouse()->read();
        store.savePreset("My game", config);
        QCOMPARE(store.presets(), QStringList{"My game"});
        QCOMPARE(store.loadPreset("My game", config), config);
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, store.savePreset("../x", config));
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, store.savePreset(" ", config));
    }

    void themeFollowsOmarchy() {
        QDir(dir->path()).mkpath("theme");
        QCOMPARE(Theme(dir->path()).accent(), QString("#FFD60A"));
        QFile colors(dir->filePath("theme/colors.toml"));
        QVERIFY(colors.open(QIODevice::WriteOnly));
        colors.write("accent = \"#112233\"\nbackground = \"#f0f0f0\"\nforeground = \"#101010\"\n");
        colors.close();
        Theme theme(dir->path());
        QCOMPARE(theme.accent(), QString("#112233"));
        QCOMPARE(theme.accentForeground(), QString("white"));
        QVERIFY(!theme.dark());
    }

    void translatorPicksPluralForms() {
        Translator translator(dir->filePath("language"), QFINDTESTDATA("../src/i18n"));
        QCOMPARE(translator.translate("", "%n changes not on the mouse yet", nullptr, 1), QString("%n change not on the mouse yet"));
        QCOMPARE(translator.translate("", "%n changes not on the mouse yet", nullptr, 3), QString("%n changes not on the mouse yet"));
    }
};

QTEST_MAIN(GshiftTests)
#include "gshift_tests.moc"
