// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0

#include "nuzlocke/desktop/PokeHubLogDialog.h"
#include "nuzlocke/desktop/PokeHub.h"
#include "nuzlocke/core/log.h"

#include <QDateTime>
#include <QFontDatabase>
#include <QPlainTextEdit>
#include <QTimer>
#include <QVBoxLayout>

PokeHubLogDialog::PokeHubLogDialog(QWidget* parent) : QDialog(parent)
{
    setWindowTitle(POKEHUB_APP_NAME " – Log");
    resize(640, 320);

    text = new QPlainTextEdit(this);
    text->setReadOnly(true);
    text->setMaximumBlockCount(2000);
    text->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->addWidget(text);

    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &PokeHubLogDialog::poll);
    timer->start(250);

    poll();
}

void PokeHubLogDialog::poll()
{
    const auto lines = nuzlocke::Log::since(next);
    for (const nuzlocke::LogLine& line : lines)
    {
        const QString time = QDateTime::fromMSecsSinceEpoch(line.unixMs).toString("HH:mm:ss");
        text->appendPlainText(time + "  " + QString::fromStdString(line.text));
        next = line.index + 1;
    }
}
