// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0

#include "nuzlocke/desktop/PokeHubPanel.h"
#include "nuzlocke/desktop/PokeHubData.h"
#include "nuzlocke/core/log.h"

#include <algorithm>

#include <QElapsedTimer>
#include <QKeyEvent>
#include <QQmlApplicationEngine>
#include <QQmlError>
#include <QQuickWindow>
#include <QScreen>
#include <QTimer>

#include "Window.h"

namespace {

// Handygröße in logischen Pixeln (typisches Android-Handy, 412 × 915 dp – etwas niedriger, damit es auf jeden Bildschirm passt)
constexpr int kPhoneWidth = 412;
constexpr int kPhoneHeight = 860;
constexpr int kGap = 12;

} // namespace

PokeHubPanel::PokeHubPanel(MainWindow* window) : QObject(window), mainWindow(window)
{
}

void PokeHubPanel::preload()
{
    if (!ensureCreated())
        return;

    // Entwickler-Schalter: POKEHUB_SHOT=<Datei.png> → Bild der Startseite speichern (ohne das Fenster zu zeigen).
    // Damit lässt sich das Aussehen prüfen, ohne dass jemand klicken muss.
    const QString shot = qEnvironmentVariable("POKEHUB_SHOT");
    if (!shot.isEmpty())
    {
        quickWindow->setGeometry(0, 0, kPhoneWidth, kPhoneHeight);
        QTimer::singleShot(800, this, [this, shot] {
            const bool ok = quickWindow && quickWindow->grabWindow().save(shot);
            nuzlocke::Log::write(std::string("Bildschirmfoto ") + (ok ? "gespeichert: " : "fehlgeschlagen: ") + shot.toStdString());
        });
    }
}

bool PokeHubPanel::ensureCreated()
{
    if (engine)
        return quickWindow != nullptr;

    // Spieldaten zuerst (die Seiten brauchen sie). Fehler stehen im Log, die Oberfläche lädt trotzdem.
    pokehub::originalData();

    QElapsedTimer timer;
    timer.start();

    engine = new QQmlApplicationEngine(this);
    // QML-Fehler und -Warnungen ins PokéHub-Log (das Programm hat kein Konsolenfenster)
    connect(engine, &QQmlEngine::warnings, this, [](const QList<QQmlError>& list) {
        for (const QQmlError& e : list)
            nuzlocke::Log::write("QML: " + e.toString().toStdString());
    });
    engine->load(QUrl(QStringLiteral("qrc:/pokehub/qml/Main.qml")));

    if (engine->rootObjects().isEmpty())
    {
        nuzlocke::Log::write("PokéHub-Oberfläche konnte nicht geladen werden (Details siehe QML-Zeilen oben)");
        return false;
    }

    quickWindow = qobject_cast<QQuickWindow*>(engine->rootObjects().first());
    if (!quickWindow)
    {
        nuzlocke::Log::write("PokéHub-Oberfläche: Hauptelement ist kein Fenster");
        return false;
    }

    quickWindow->installEventFilter(this);

    // Wird das PokéHub-Fenster geschlossen (X, Esc, Strg+P), geht der Fokus zurück ans Spiel
    connect(quickWindow, &QWindow::visibleChanged, this, [this](bool visible) {
        nuzlocke::Log::write(visible ? "PokéHub-Fenster sichtbar" : "PokéHub-Fenster versteckt");
        if (!visible && mainWindow)
        {
            mainWindow->raise();
            mainWindow->activateWindow();
        }
    });

    nuzlocke::Log::write("PokéHub-Oberfläche geladen (" + std::to_string(timer.elapsed()) + " ms)");
    return true;
}

bool PokeHubPanel::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == quickWindow && event->type() == QEvent::KeyPress)
    {
        auto* key = static_cast<QKeyEvent*>(event);
        if (key->key() == Qt::Key_P && (key->modifiers() & Qt::ControlModifier))
        {
            close();
            return true;
        }
        if (key->key() == Qt::Key_Escape || key->key() == Qt::Key_Back)
        {
            QMetaObject::invokeMethod(quickWindow, "back");   // Funktion back() in Main.qml
            return true;
        }
    }
    return QObject::eventFilter(watched, event);
}

void PokeHubPanel::placeNextToGame()
{
    const QRect game = mainWindow->frameGeometry();
    const QRect avail = mainWindow->screen()->availableGeometry();

    const int w = kPhoneWidth;
    const int h = std::min(kPhoneHeight, avail.height() - 60);

    // Rechts neben das Spiel; passt es dort nicht hin, links daneben
    int x = game.right() + kGap;
    if (x + w > avail.right())
        x = std::max(avail.left(), game.left() - w - kGap);
    const int y = std::clamp(game.top(), avail.top() + 30, std::max(avail.top() + 30, avail.bottom() - h));

    quickWindow->setGeometry(x, y, w, h);
}

void PokeHubPanel::open()
{
    if (!ensureCreated())
        return;

    // „Gehört“ zum Spielfenster: bleibt davor, wird mit ihm minimiert, kein eigener Taskleisten-Eintrag
    if (!quickWindow->transientParent() && mainWindow->windowHandle())
        quickWindow->setTransientParent(mainWindow->windowHandle());

    if (!placed)
    {
        placeNextToGame();
        placed = true;
    }
    quickWindow->show();
    quickWindow->raise();
    quickWindow->requestActivate();
}

void PokeHubPanel::close()
{
    if (quickWindow)
        quickWindow->hide();
}

void PokeHubPanel::toggle()
{
    nuzlocke::Log::write(std::string("PokéHub umschalten (") + (quickWindow && quickWindow->isVisible() ? "schließen" : "öffnen") + ")");
    if (quickWindow && quickWindow->isVisible())
        close();
    else
        open();
}
