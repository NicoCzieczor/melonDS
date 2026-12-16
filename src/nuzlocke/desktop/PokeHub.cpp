// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0

#include "nuzlocke/desktop/PokeHub.h"
#include "nuzlocke/desktop/PokeHubData.h"
#include "nuzlocke/desktop/PokeHubDuo.h"
#include "nuzlocke/desktop/PokeHubHost.h"
#include "nuzlocke/desktop/PokeHubLiveDialog.h"
#include "nuzlocke/desktop/PokeHubLogDialog.h"
#include "nuzlocke/desktop/PokeHubPanel.h"
#include "nuzlocke/core/game_module.h"
#include "nuzlocke/core/log.h"
#include "nuzlocke/core/session.h"

#include <atomic>
#include <chrono>
#include <cstring>
#include <vector>

#include <QAction>
#include <QApplication>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QIcon>
#include <QInputDialog>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTimer>

#include "EmuInstance.h"
#include "EmuThread.h"
#include "Window.h"
#include "NDS.h"
#include "NDSCart.h"

namespace pokehub {

namespace {

// Eine Session pro Emulator-Instanz. 16 = kMaxEmuInstances aus main.cpp.
// Leben bis Programmende; ihr Hintergrund-Thread wird im Destruktor beendet (dann läuft kein Spiel mehr).
constexpr int kMaxInstances = 16;
nuzlocke::Session g_sessions[kMaxInstances];
// Spielcode je Instanz (4 Zeichen als Zahl, 0 = keine ROM) – schreibt nur der Emu-Thread (onFrame)
std::atomic<uint32_t> g_gameCodes[kMaxInstances];

// RAM-Dumps landen in <Repo>/fixtures (steht in .gitignore). Die .exe liegt in <Repo>/build.
QString fixturesDir()
{
    QDir dir(QCoreApplication::applicationDirPath());
    dir.cdUp();
    const QString path = dir.filePath("fixtures");
    QDir().mkpath(path);
    return path;
}

void saveRamDump(MainWindow* window)
{
    EmuInstance* inst = window->getEmuInstance();
    nuzlocke::Session* session = inst ? sessionFor(inst) : nullptr;
    if (!session || !inst->getEmuThread()->emuIsActive())
    {
        QMessageBox::information(window, POKEHUB_APP_NAME, "Es läuft gerade kein Spiel.");
        return;
    }

    // Erst den RAM sichern (Stand beim Klick), danach nach dem Namen fragen.
    std::vector<uint8_t> ram;
    if (inst->getEmuThread()->emuIsRunning())
    {
        // Die Kopie macht der Emu-Thread nach dem nächsten Frame (≈ 16 ms). Das Spiel läuft dabei normal weiter.
        auto future = session->requestRamCopy();
        if (future.wait_for(std::chrono::milliseconds(500)) == std::future_status::ready)
        {
            try { ram = future.get(); }
            catch (const std::future_error&) { }
        }
    }
    if (ram.empty())
    {
        // Pausiert: Der Emu-Thread fasst den RAM gerade nicht an → direkt kopieren.
        melonDS::NDS* nds = inst->getNDS();
        ram.assign(nds->MainRAM, nds->MainRAM + size_t(nds->MainRAMMask) + 1);
    }

    // Nur nach einem Namen fragen – gespeichert wird immer in fixtures/, dort suchen später die Tests.
    bool ok = false;
    QString name = QInputDialog::getText(window, "RAM-Dump speichern",
                                         "Name, z. B. vor-fang-route202:", QLineEdit::Normal,
                                         "ram-" + QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss"), &ok).trimmed();
    if (!ok)
        return;
    if (name.endsWith(".bin", Qt::CaseInsensitive))
        name.chop(4);
    // Nur Buchstaben, Ziffern, - und _ → keine Pfade, keine Sonderzeichen im Dateinamen
    name.replace(QRegularExpression("[^A-Za-z0-9_-]+"), "-");
    if (name.isEmpty() || name == "-")
        return;

    const QString path = QDir(fixturesDir()).filePath(name + ".bin");
    if (QFile::exists(path)
        && QMessageBox::question(window, POKEHUB_APP_NAME, "„" + name + ".bin“ gibt es schon. Überschreiben?")
               != QMessageBox::Yes)
        return;

    QFile file(path);
    const qint64 size = qint64(ram.size());
    if (!file.open(QIODevice::WriteOnly) || file.write(reinterpret_cast<const char*>(ram.data()), size) != size)
    {
        nuzlocke::Log::write("RAM-Dump fehlgeschlagen: " + path.toStdString());
        QMessageBox::critical(window, POKEHUB_APP_NAME, "Die Datei konnte nicht geschrieben werden:\n" + path);
        return;
    }

    nuzlocke::Log::write("RAM-Dump gespeichert: " + QDir::toNativeSeparators(path).toStdString()
                         + " (" + std::to_string(size) + " Byte)");
    inst->osdAddMessage(0, "RAM-Dump gespeichert: %s.bin", name.toUtf8().constData());
}

void showLog(MainWindow* window)
{
    // Nur ein Log-Fenster pro Hauptfenster
    PokeHubLogDialog* dialog = window->findChild<PokeHubLogDialog*>();
    if (!dialog)
    {
        dialog = new PokeHubLogDialog(window);
        dialog->setAttribute(Qt::WA_DeleteOnClose);
    }
    dialog->show();
    dialog->raise();
    dialog->activateWindow();
}

void showLive(MainWindow* window)
{
    nuzlocke::Session* session = sessionFor(window->getEmuInstance());
    if (!session)
        return;
    PokeHubLiveDialog* dialog = window->findChild<PokeHubLiveDialog*>();
    if (!dialog)
    {
        dialog = new PokeHubLiveDialog(window, session);
        dialog->setAttribute(Qt::WA_DeleteOnClose);
    }
    dialog->show();
    dialog->raise();
    dialog->activateWindow();
}

// Verbindet das emulator-unabhängige PokéHub-Fenster mit diesem melonDS-Hauptfenster
class MelonHost final : public QObject, public pokehub::Host
{
public:
    explicit MelonHost(MainWindow* w) : QObject(w), win(w) {}

    bool emuIsActive() const override
    {
        EmuInstance* inst = win ? win->getEmuInstance() : nullptr;
        return inst && inst->getEmuThread() && inst->getEmuThread()->emuIsActive();
    }
    std::string gameCode() const override
    {
        EmuInstance* inst = win ? win->getEmuInstance() : nullptr;
        if (!inst)
            return {};
        if (const std::string c = gameCodeFor(inst); !c.empty())
            return c;
        melonDS::NDS* nds = inst->getNDS();
        const auto* cart = nds ? nds->NDSCartSlot.GetCart() : nullptr;
        return cart ? std::string(cart->GetHeader().GameCode, 4) : std::string();
    }
    nuzlocke::Session* session() const override
    {
        return win ? sessionFor(win->getEmuInstance()) : nullptr;
    }
    const nuzlocke::GameData* defaultData() const override
    {
        return pokehub::originalData();
    }
    const nuzlocke::GameData* originalData(const std::string& file, const std::string& variant) const override
    {
        return pokehub::originalData(file, variant);
    }
    const nuzlocke::GameData* romData(const nuzlocke::GameData* original, std::string* summary) const override
    {
        return win ? pokehub::romData(win->getEmuInstance(), original, summary) : nullptr;
    }
    pokehub::DuoOps* duo() const override
    {
        return PokeHubDuo::instance();
    }

private:
    MainWindow* win;
};

} // namespace

nuzlocke::Session* sessionFor(EmuInstance* inst)
{
    const int id = inst ? inst->getInstanceID() : -1;
    if (id < 0 || id >= kMaxInstances)
        return nullptr;
    return &g_sessions[id];
}

std::string gameCodeFor(EmuInstance* inst)
{
    const int id = inst ? inst->getInstanceID() : -1;
    if (id < 0 || id >= kMaxInstances)
        return {};
    const uint32_t code = g_gameCodes[id].load(std::memory_order_relaxed);
    if (!code)
        return {};
    char text[4];
    std::memcpy(text, &code, 4);
    return std::string(text, 4);
}

QString appDataDir()
{
    // Nicht nur auf APPDATA verlassen: aus MSYS2 gestartet fehlt die Variable (dann wären die Dateien auf zwei Ordner verteilt)
    QString appData = qEnvironmentVariable("APPDATA");
#ifdef _WIN32
    if (appData.isEmpty())
        appData = QDir::homePath() + "/AppData/Roaming";
#endif
    if (appData.isEmpty())
        appData = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    return appData + "/PokeHubEmu";
}

void onFrame(EmuInstance* inst)
{
    nuzlocke::Session* session = sessionFor(inst);
    if (!session)
        return;
    melonDS::NDS* nds = inst->getNDS();

    // Spielcode merken (4 Byte aus dem Kopf der Cart – billig, jeder Frame). Neues Spiel → Spielmodul an die Session
    // (nur beim Wechsel; moduleForCode sucht nur in einer kurzen Liste)
    uint32_t code = 0;
    if (const auto* cart = nds->NDSCartSlot.GetCart())
        std::memcpy(&code, cart->GetHeader().GameCode, 4);
    if (g_gameCodes[inst->getInstanceID()].exchange(code, std::memory_order_relaxed) != code)
    {
        char text[4];
        std::memcpy(text, &code, 4);
        session->setGame(code ? nuzlocke::moduleForCode(std::string(text, 4)) : nullptr);
    }
    session->onFrame(nds->MainRAM, nds->MainRAMMask);
}

void addMenu(MainWindow* window, QMenuBar* menubar)
{
    // Log zusätzlich nach pokehub.log neben der .exe (einmal pro Programmstart, wird dabei geleert)
    static bool logFileSet = false;
    if (!logFileSet)
    {
        logFileSet = true;
        // Eigenes Symbol für alle Fenster und die Taskleiste (melonDS setzt vorher die Melone)
        QIcon appIcon;
        for (int size : {16, 32, 48, 256})
            appIcon.addFile(QString(":/pokehub/icons/app/app-%1.png").arg(size), QSize(size, size));
        QApplication::setWindowIcon(appIcon);
        const QString logPath = QDir(QCoreApplication::applicationDirPath()).filePath("pokehub.log");
        nuzlocke::Log::setFile(QDir::toNativeSeparators(logPath).toLocal8Bit().toStdString());
        nuzlocke::Log::write(std::string(POKEHUB_APP_NAME) + " gestartet");
        // Fehlersuche: hängt der Live-Stand, landen automatische RAM-Dumps bei den anderen Fixtures
        const std::string diag = fixturesDir().toLocal8Bit().toStdString();
        // Runs (Fänge, Tote, Protokoll) außerhalb von build/, damit sie ein Neubauen überstehen: %APPDATA%\PokeHubEmu\runs
        const QString runs = appDataDir() + "/runs";
        nuzlocke::Log::write("Run-Dateien: " + QDir::toNativeSeparators(runs).toStdString());
        // Spieldaten für den Run (Box-Level, Story-Marker, Log-Zeilen) – je Spiel die Originaldaten; liegen für die
        // ganze Laufzeit fest im Speicher (daher shared_ptr ohne Löschen)
        auto provider = [](const nuzlocke::GameModule& game) -> std::shared_ptr<const nuzlocke::GameData> {
            const nuzlocke::GameData* data = pokehub::originalData(game.dataFile());
            return data ? std::shared_ptr<const nuzlocke::GameData>(data, [](const nuzlocke::GameData*) {}) : nullptr;
        };
        for (nuzlocke::Session& s : g_sessions)
        {
            s.setDiagnosticsDir(diag);
            s.setRunDir(runs.toStdString());
            s.setDataProvider(provider);
        }
    }

    QMenu* menu = menubar->addMenu("PokéHub");

    // Das PokéHub-Fenster gehört zum Hauptfenster (wird mit ihm gelöscht) und lädt kurz nach dem Start im Hintergrund
    auto* host = new MelonHost(window);
    // Duo (Soul Link mit dem Partner) läuft ab jetzt im Hintergrund – auch wenn PokéHub nie geöffnet wird.
    // Geteilt wird das Spiel des ersten Fensters.
    PokeHubDuo::start(host, appDataDir() + "/duo.json", host);
    auto* panel = new PokeHubPanel(window, host);
    QTimer::singleShot(1500, panel, &PokeHubPanel::preload);

    QAction* actOpen = menu->addAction("PokéHub öffnen");
    actOpen->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_P));
    QObject::connect(actOpen, &QAction::triggered, panel, &PokeHubPanel::toggle);

    menu->addSeparator();
    QMenu* dev = menu->addMenu("Entwickler");

    QAction* actDump = dev->addAction("RAM-Dump speichern…");
    QObject::connect(actDump, &QAction::triggered, window, [window] { saveRamDump(window); });

    QAction* actLive = dev->addAction("Live-Spielstand…");
    QObject::connect(actLive, &QAction::triggered, window, [window] { showLive(window); });

    QAction* actLog = dev->addAction("Log anzeigen");
    QObject::connect(actLog, &QAction::triggered, window, [window] { showLog(window); });

    // Forschung: Kampf-Struktur und Skript-Flags ins Log, automatische Dumps (recorder.h). Nicht gespeichert – jeder
    // Start beginnt ohne.
    dev->addSeparator();
    QAction* actRecord = dev->addAction("Mitschnitt (Kämpfe, Story)");
    actRecord->setCheckable(true);
    const nuzlocke::Session* recSession = sessionFor(window->getEmuInstance());
    actRecord->setChecked(recSession && recSession->isRecording());
    QObject::connect(actRecord, &QAction::toggled, window, [window](bool on) {
        if (nuzlocke::Session* s = sessionFor(window->getEmuInstance()))
            s->setRecording(on);
        window->getEmuInstance()->osdAddMessage(0, on ? "Mitschnitt an" : "Mitschnitt aus");
    });
}

} // namespace pokehub
