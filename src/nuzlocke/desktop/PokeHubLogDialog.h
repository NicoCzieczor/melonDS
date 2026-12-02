// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0
//
// Einfaches Fenster, das das PokéHub-Log anzeigt. Fragt alle 250 ms neue Zeilen ab –
// so muss der Emu-Thread nie selbst die Oberfläche anfassen.

#pragma once

#include <cstdint>

#include <QDialog>

class QPlainTextEdit;
class QTimer;

class PokeHubLogDialog : public QDialog
{
    Q_OBJECT

public:
    explicit PokeHubLogDialog(QWidget* parent);

private slots:
    void poll();

private:
    QPlainTextEdit* text;
    QTimer* timer;
    uint64_t next = 0;   // ab dieser Zeilennummer neu abfragen
};
