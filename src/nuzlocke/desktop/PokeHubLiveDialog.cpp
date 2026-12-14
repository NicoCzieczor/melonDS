// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0

#include "nuzlocke/desktop/PokeHubLiveDialog.h"
#include "nuzlocke/desktop/PokeHub.h"
#include "nuzlocke/desktop/PokeHubData.h"
#include "nuzlocke/core/game_data.h"
#include "nuzlocke/core/game_module.h"
#include "nuzlocke/core/save_block.h"
#include "nuzlocke/core/session.h"

#include <QFontDatabase>
#include <QLabel>
#include <QPlainTextEdit>
#include <QStringList>
#include <QTimer>
#include <QVBoxLayout>

namespace {

QString qs(const std::string& s) { return QString::fromStdString(s); }

QString hex32(uint32_t v) { return "0x" + QString::number(v, 16).toUpper().rightJustified(8, '0'); }

QString playTime(const nuzlocke::PlayTime& t)
{
    return QString("%1:%2:%3").arg(t.hours).arg(t.minutes, 2, 10, QChar('0')).arg(t.seconds, 2, 10, QChar('0'));
}

// Statusproblem im Team (Gen 4, u32 @0x88): Bits 0–2 Schlafrunden, 3 Gift, 4 Verbrennung, 5 Eis, 6 Paralyse, 7 Gift (schwer)
QString statusText(uint32_t s)
{
    if (s & 0x7) return "SLF";
    if (s & 0x88) return "GIF";
    if (s & 0x10) return "BRT";
    if (s & 0x20) return "GFR";
    if (s & 0x40) return "PAR";
    return QString();
}

QString speciesName(const nuzlocke::GameData* d, int species)
{
    return d && species > 0 && species <= d->speciesCount() ? qs(d->species[species].de) : "#" + QString::number(species);
}

} // namespace

PokeHubLiveDialog::PokeHubLiveDialog(QWidget* parent, nuzlocke::Session* s) : QDialog(parent), session(s)
{
    setWindowTitle(POKEHUB_APP_NAME " – Live-Spielstand");
    resize(620, 460);

    text = new QPlainTextEdit(this);
    text->setReadOnly(true);
    text->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    footer = new QLabel(this);
    footer->setWordWrap(true);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->addWidget(text);
    layout->addWidget(footer);

    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &PokeHubLiveDialog::poll);
    timer->start(250);
    poll();
}

void PokeHubLiveDialog::poll()
{
    if (session->liveRevision() != shownRevision)
        render();

    // Fußzeile jedes Mal: zeigt, dass weiter gelesen wird
    const nuzlocke::Session::Live live = session->live();
    const uint64_t now = session->frameCount();
    QString f = QString("Frame %1 · %2 Lesevorgänge · zuletzt %3 ms · %4 Kopie(n) im RAM")
                    .arg(now).arg(live.status.reads).arg(live.status.scanMs, 0, 'f', 1).arg(live.status.candidates);
    if (live.save && now >= live.save->frame)
        f += QString(" · Stand von vor %1 s").arg((now - live.save->frame) / 60.0, 0, 'f', 1);
    footer->setText(f);
}

void PokeHubLiveDialog::render()
{
    shownRevision = session->liveRevision();
    const nuzlocke::Session::Live live = session->live();
    QStringList out;

    switch (live.status.state)
    {
    case nuzlocke::LiveState::Searching:
        out << "Suche den Spielstand im RAM …"
            << "(Platin muss laufen und ein Spielstand geladen sein, mit mindestens einem Pokémon im Team.)";
        break;
    case nuzlocke::LiveState::Live:
        out << "LIVE – Spielstand bei " + hex32(live.status.address);
        break;
    case nuzlocke::LiveState::Lost:
        out << "VERLOREN – kein Spielstand mehr im RAM (Reset? Titelbild?). Letzter Stand:";
        break;
    }
    if (!live.save)
    {
        text->setPlainText(out.join('\n'));
        return;
    }

    // Daten des Spiels, dessen Modul den Stand gefunden hat (Platin, S2/W2 …)
    const nuzlocke::GameData* d = live.save->game ? pokehub::originalData(live.save->game->dataFile())
                                                  : pokehub::originalData();
    if (!d)
    {
        out << "Spieldaten fehlen – siehe Log.";
        text->setPlainText(out.join('\n'));
        return;
    }
    const nuzlocke::SaveContents s = nuzlocke::readLive(*d, *live.save);
    const nuzlocke::TrainerInfo& t = s.trainer;
    out << "";
    out << QString("Trainer: %1 · ID %2 · %3 Orden · Spielzeit %4 (beim letzten neuen Stand)")
               .arg(qs(t.name)).arg(t.tid, 5, 10, QChar('0')).arg(t.badgeCount).arg(playTime(t.playTime));
    out << "";
    out << QString("Team (%1):").arg(s.party.size());
    for (size_t i = 0; i < s.party.size(); i++)
    {
        const nuzlocke::Pokemon& m = s.party[i];
        QString line = QString("  %1  %2 %3").arg(i + 1).arg(qs(m.nickname), -11).arg(speciesName(d, m.species), -12);
        if (m.egg)
            line += "Ei";
        else
        {
            line += QString("Lv %1  KP %2/%3").arg(m.level, 3).arg(m.hp, 3).arg(m.stats[0], 3);
            const QString st = m.hp == 0 ? "K.O." : statusText(m.status);
            if (!st.isEmpty())
                line += "  " + st;
        }
        if (i < live.save->partyFromBattle.size() && live.save->partyFromBattle[i])
            line += "  (Kampf)";
        out << line;
    }

    out << "";
    if (s.daycare.empty())
        out << "Pension: leer";
    for (const nuzlocke::DaycareMon& dm : s.daycare)
        out << QString("Pension: %1 (%2) Lv %3 → jetzt Lv %4")
                   .arg(qs(dm.mon.nickname), speciesName(d, dm.mon.species)).arg(dm.mon.level).arg(dm.levelNow);

    int boxed = 0;
    for (const nuzlocke::BoxInfo& b : s.boxes)
        for (const auto& m : b.mons)
            boxed += m.has_value();
    const QString current = s.currentBox >= 0 && s.currentBox < int(s.boxes.size()) ? qs(s.boxes[s.currentBox].name) : "?";
    out << QString("Boxen: %1 Pokémon · aktuelle Box: %2").arg(boxed).arg(current);
    if (!s.badSlots.empty())
        out << QString("Kaputte Plätze: %1").arg(s.badSlots.size());

    text->setPlainText(out.join('\n'));
}
