// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0
//
// Entwickler-Fenster „Live-Spielstand“: zeigt, was der Locator gerade im RAM findet (Adresse, Trainer, Team mit KP,
// Pension, Boxen). Fragt alle 250 ms die Revision der Session ab und entschlüsselt nur bei neuem Stand – im UI-Thread
// mit den eingebauten Originaldaten. Der Emu-Thread fasst die Oberfläche nie an.

#pragma once

#include <cstdint>

#include <QDialog>

class QLabel;
class QPlainTextEdit;
class QTimer;
namespace nuzlocke { class Session; }

class PokeHubLiveDialog : public QDialog
{
    Q_OBJECT

public:
    PokeHubLiveDialog(QWidget* parent, nuzlocke::Session* session);

private slots:
    void poll();

private:
    void render();

    nuzlocke::Session* session;
    QPlainTextEdit* text;
    QLabel* footer;
    QTimer* timer;
    uint64_t shownRevision = UINT64_MAX;
};
