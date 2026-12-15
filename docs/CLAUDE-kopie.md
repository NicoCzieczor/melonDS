# CLAUDE.md – PokéHub Emu

> Projektgedächtnis für Claude Code. **Am Anfang jeder Session komplett lesen.**
> **Am Ende jeder Session Abschnitt 15 („Aktueller Stand“) aktualisieren** – das ist die Übergabe an die nächste Session.
>
> **Kurz halten (Nico, 14.12.2026):** Diese Datei geht bei *jeder* Anfrage komplett mit – jede Zeile kostet. Hier steht
> nur, was für die Arbeit gilt (Regeln, Fachwissen, aktueller Stand). Erledigtes – alte Übergabe-Einträge, „Was gebaut
> ist“-Details, bestandene Testanleitungen, Forschungsnotizen, überholte Pläne – kommt ins **Archiv
> `melonDS/docs/ARCHIV.md`** (in Git, wird nicht automatisch geladen; gezielt per Grep/Read lesen, wenn eine Stelle hier
> darauf verweist). Faustregel: Abschnitt 15 „Kurz“ ≤ 30 Zeilen.
>
> Pfade und Zeilennummern stammen aus der Analyse vom 02.12.2026 – bei Abweichungen gilt der echte Code, und diese Datei
> wird korrigiert.

---

## 1. Kurzfassung

- **Was:** Eine Emulator-App (Windows + Android) für **Pokémon Platin** mit **eingebautem Pokémon Hub**. Der Emulator liest den
  Spiel-RAM direkt und erkennt Team, Boxen, Fänge und Tode automatisch – kein Export, kein Hochladen von Spielständen.
  Über ein Menü „PokéHub“ öffnet man App-Seiten (Pokédex, Typen, Fangrate, Schaden, später Team, Run-Dashboard, Duo) **neben dem
  laufenden Spiel** – das Spiel wird dabei nie pausiert.
- **Basis:** Kein eigener Emulator-Kern. Wir forken **melonDS** (Windows, Qt) und **melonDS Android** (Kotlin + C++) und hängen ein
  eigenes C++-Modul (`nuzlocke-core`) an. Die Seiten werden **nativ nachgebaut** (Qt bzw. Compose), Hub-Code dient als Vorlage (4.1).
- **Nutzer:** Nico spielt auf **Windows** (bisher normales melonDS), sein Freund auf **Android**. Die beiden spielen Platin als **Soul Link**.
  Ziel ist vor allem eine App für den Freund; Windows kommt zuerst, weil Nico dort selbst sieht und testet.
- **Reihenfolge:** Emulator läuft (Windows) ✓ → Gerüst ✓ → Seiten (Windows/QML) ✓ → RAM lesen ✓ → Tracking/Ereignisse ✓
  → Run-Seite ✓ + Story-Marker ✓ (Phase 5 fertig, Nachspiel gestrichen) → Android (Compose) ✓ → Duo-Live-Session ✓
  (Abnahme mit dem Freund offen) → Begegnungen/gesperrte Familien ✓ (0.8.0) → **Schwarz 2 / Weiß 2** (Phase 1–6 von 8 ✓,
  Windows). Stand und nächster Schritt: Abschnitt 15.

**Eiserne Regeln**
1. Spiel-RAM wird nur **gelesen**, nie geschrieben.
2. **Nichts Urheberrechtliches ins Repo:** keine ROMs, BIOS, Firmware, Spielstände, Savestates, RAM-Dumps (der RAM enthält Spielcode).
3. **melonDS-Code minimal anfassen:** ein paar Hooks und Menüeinträge, alles andere in `src/nuzlocke/`. Sonst wird jedes Upstream-Update zur Qual.
4. **Offsets und Strukturen nie raten.** Gegen echte Fixtures (RAM-Dumps, Savestates) testen. Referenz: Hub-Code (Abschnitt 13), dann PKHeX.
5. **Lizenz:** melonDS ist GPL-3.0 → beide Forks bleiben Open Source unter GPL-3.0. `LICENSE` nicht anfassen.
6. **Keine Geheimnisse committen:** Keystore, Passwörter, Supabase-`service_role`-Key. Der Supabase-`anon`-Key ist öffentlich gedacht (Schutz über RLS).

---

## 2. Über Nico – so arbeitest du mit ihm

- Informatikstudent. **Stark in Java** (Kotlin wird ihm leichtfallen), **weniger Erfahrung mit C++** → C++-Stellen, die nicht
  offensichtlich sind (Zeiger, Lebensdauer, Threads, CMake), in ein, zwei Sätzen erklären.
- Kommunikation: **lockeres Deutsch, direkt, ohne Füllsätze.** Kurz antworten, nur erklären, wo es wirklich hilft.
- **Git-Neuling.** Bisher hat er GitHub nur über die Webseite benutzt (Dateien hochladen), lokal VS Code ohne Git.
  - Du führst die Git-Befehle aus und sagst in einem Satz, was passiert.
  - **Commit + Push ohne Rückfrage** (Nico, 07.12.2026: „Hör auf zu fragen und mach, du bist eh der Obermacker hier“) –
    nach seinem Test committen und pushen, danach kurz sagen, was gepusht wurde. Auch ob ein Android-Commit ein Release
    wird (Version hochzählen), entscheide ich selbst. **Weiter vorher fragen** bei Zerstörerischem: `reset --hard`,
    `rebase`, allem mit `--force`, Branches/Tags/Releases löschen, Submodule ändern.
  - Kleine Commits mit klaren deutschen Commit-Messages („Team-Panel: KP-Balken ergänzt“).
- **Testen macht Nico auf seinem PC** (Windows 11, RTX 3070, 1440p/144 Hz). **Am Ende jedes Schritts** eine nummerierte
  Testanleitung geben – auch wenn sich in der App kaum etwas ändert (dann prüfen, dass nichts kaputt ist): „1. Starte … 2. Fang ein Pokémon auf Route 202 … 3. Erwartet: …“. Danach auf sein Ergebnis warten, nicht raten.
- **Ein Punkt nach dem anderen:** einen Schritt umsetzen, berichten, auf Nicos OK warten, dann erst der nächste.
- **Fortschritt anzeigen (Nico, 13.12.2026):** größere Vorhaben in nummerierte Phasen teilen und in jeder Antwort
  sagen, wo wir stehen („S2/W2 – Phase 1 von 8“, bei mehreren Teilen „Teil 2 von 3“).
- **Nach jedem fertigen Aufgabenteil (Nico, 06.12.2026, sehr wichtig):** diese .md **selbst und ungefragt** aktualisieren
  (Abschnitt 15 + betroffene Fachabschnitte) – z. B. Recherche fertig, Schritt gebaut + Testanleitung gegeben, Test
  ausgewertet, Commit gemacht. Die .md muss jederzeit für einen neuen Chat reichen. **Dabei kurz halten** (Kopf):
  Erledigtes (alte Übergabe-Einträge, Details, bestandene Testanleitungen) ins Archiv `melonDS/docs/ARCHIV.md`.
- **Neuen Chat vorschlagen** (kurz und locker in eigenen Worten – „jo öffne hier nen neuen chat“ war nur ein Beispiel,
  nicht wörtlich und nicht jedes Mal denselben Satz, Nico 07.12.2026) nur, wenn ein **ganzer Aufgabenblock** fertig ist
  (z. B. Story-Marker gebaut, getestet, committet) **oder** der Chat schon lang ist – **nicht** nach jedem kleinen Teil in
  einem frischen Chat (Nico, 06.12.2026: „der Chat hier ist ja noch frisch“). Grund: lange Chats werden teuer.
  **Block fertig, aber der Chat ist frisch** (z. B. nur den Commit eines Blocks aus dem vorigen Chat gemacht) →
  **nicht** vorschlagen, einfach weitermachen (Nico, 08.12.2026: „bro das ist der neue chat -_-“).
- **Direkt bauen:** keine Testbilder/Mockups vorab, außer er fragt danach. Screenshots für ihn als VS-Code-Tab öffnen (`code -r <png>`).
- UI-Gestaltung darfst du selbst entscheiden; bei Kleinkram nicht nachfragen, bei größeren Richtungsentscheidungen kurz Optionen zeigen.
  Er mag **keine überladenen Oberflächen**: das Wichtigste steht allein, Optionen hinter Menü/Schublade/Schalter. Keine knallgelben Bedienelemente.
- Er speichert per Gewohnheit alles in **Downloads**. Dateien, die an einen festen Ort gehören (Dumps, Fixtures, Run-Daten), daher
  ohne Datei-Dialog an den richtigen Ort schreiben – höchstens nach einem Namen fragen.
- Meldet er einen Fehler, **die ganze Fehlerklasse** prüfen (alle Seiten/Zustände), nicht nur die Stelle auf dem Screenshot.
- Er pflegt den **Pokémon Hub** (PWA auf GitHub Pages). Viel Logik dort ist erprobt und getestet – **wiederverwenden statt neu erfinden** (Abschnitt 13).
- Sie spielen **randomisiert** (der Hub hat einen Randomizer; bestätigt 02.12.2026) → nie Basiswerte, Erfahrungskurven oder Learnsets zur
  Plausibilitätsprüfung benutzen, nur zur Anzeige.

---

## 3. Features

**Kern (muss)**
- Platin spielen wie im normalen melonDS (Spielstände, Savestates, Steuerung)
- Menü „PokéHub“: App-Seiten neben dem Spiel öffnen – **Spiel läuft weiter, Wechsel Spiel ↔ Seite fließend** (4.1)
- Seiten, erste Runde: **Pokédex, Typen, Fangrate, Schaden**; danach Team & Boxen live, Run-Dashboard
- **Duo:** Live-Session direkt zwischen beiden Apps (Windows ↔ Android)
- Live-Anzeige: Team (Spezies, Spitzname, Level, KP-Balken, Status) und Boxen
- Fang automatisch eintragen: Pokémon + **Fangort** + Fanglevel + Ball + Datum
- Tod automatisch: KP fällt auf 0 → tot. **Bleibt tot**, auch nach dem Pokémon-Center (Zustand wird gespeichert, nicht aus dem RAM abgeleitet)
- Friedhof, Entwicklung und Schlüpfen korrekt behandeln (gleiches Pokémon, kein neuer Fang)
- Erstbegegnung pro Route – zuerst **manuell** markierbar (Regeln inkl. gesperrter Familien: 10.1)
- Level-Cap-Warnung (Reihenfolge aus Hub `Duo/level-caps.js`, Wert = Ass-Level im Spiel – Nico 14.12.2026)
- Soul Link: Paare automatisch nach Fangort, manuelle Korrektur, Partner-Tod anzeigen
- Sync zwischen Windows (Nico) und Android (Freund)

**Später**
- Erstbegegnung automatisch (Kampfbeginn + Gegner-Spezies + aktuelle Map-ID aus dem RAM)
- In-App-Update auf Android (GitHub Releases prüfen, APK laden, installieren)
- Overlay im Spielbild

---

## 4. Architektur

```
                 ┌──────────────────────────────────────────┐
                 │ nuzlocke-core (C++17, OHNE melonDS/Qt)   │
                 │ Eingabe: const uint8_t* ram, size_t size │
                 │ ram_view · pk4 · locator · tracker ·     │
                 │ run_state · soul_link · data             │
                 └───────────────────┬──────────────────────┘
              ┌──────────────────────┴───────────────────────┐
   melonDS Desktop (Qt6)                           melonDS Android
   Hook: EmuThread.cpp nach                        Hook: app/src/main/cpp/MelonInstance.cpp
   emuInstance->nds->RunFrame() (~Z. 311)          nach nds->RunFrame() (~Z. 359, in runFrame())
   Seiten: Qt (Widgets oder QML, Phase 2)          Seiten: Jetpack Compose, Modul per JNI
   Dev-Werkzeuge: Qt-Dialoge                       Emulator-Screens: Jetpack Compose
              └──────────────────────┬───────────────────────┘
                 Duo-Live-Session über Supabase (Backend des Hubs)
```

**Bausteine von `nuzlocke-core`**
| Teil | Aufgabe |
|---|---|
| `pk4` ✓ | Entschlüsseln (auch Zwischenstände), Entmischen, Prüfsumme, Felder, Wiederverschlüsseln (Port von Hub `pt-save.js`) |
| `save_block` ✓ | Platin-Layout: Trainer, Team, Boxen, Pension – gleicher Code für .sav und RAM; Blockwahl für .sav |
| `save_b2w2` ✓ | S2/W2-Layout (8.5): ein Bereich statt General/Storage, Trainer, Team (PK5 220 Byte), 24 Boxen, Pension; .sav aus Haupt- und Sicherungskopie zusammensetzen wie das Spiel. `pk4` liest PK5, wenn `GameData::generation` 5 ist |
| `locator` ✓ | Spielstand-Kopien im RAM finden, Live-Kopie wählen, Kampf-Kopien des Teams einmischen, „zweimal gleich“ |
| `session` ✓ | eine pro Emulator-Instanz: RAM-Kopie alle 15 Frames → Hintergrund-Thread (Locator + Run) → Schnappschüsse |
| `tracker` ✓ | zwei Abzüge vergleichen → Ereignisse (Port von Hub `live-diff.js`) |
| `run_state` ✓ | dauerhafter Run: Fänge, Tote (bleiben tot), Verschwundene, Protokoll; JSON + events.jsonl |
| `soul_link` ✓ | Paarbildung (Port von Hub `SaveViewer/soul-link.js`) – Phase 7a |
| `duo_state` ✓, `duo_client` ✓ | geteilter Duo-Stand (Seite, prüfen, zusammenführen) · Supabase-Protokoll als Zustandsautomat ohne Netz (7b) |
| `duo_host` ✓ | Duo für eine App (7e): eigene Seite aus der Session, Soul-Link-Tod, Ansichten mit Zwischenspeicher, Aktionen – Android + Windows, nur das Netz ist Plattform |
| Daten (`data/pt-original.json`, `data/b2w2-original.json`) ✓ | Namen, Orte, Typen, Zeichentabelle, Level-Caps – **generiert** (`tools/pokehub/gen-data-pt.mjs`, `gen-data-b2w2.mjs`), nie von Hand |
| `type_calc`, `catch_calc`, `damage_calc`, `pokedex` ✓ | Rechner-/Seiten-Logik einmal in C++ → Windows direkt, Android per JNI. Nur die Oberfläche doppelt. Fang/Schaden rechnen nach `GameData::generation` (Gen 4 Platin, Gen 5 S2/W2) |
| `game_data`, `games`, `nds_rom`, `rom_data` ✓ | Spieldaten (eingebaut oder aus der ROM), Spielerkennung am ROM-Code |
| `battle` ✓, `encounters` ✓ | Kampf im RAM erkennen (Art, Karte, Gegner, Ergebnis) · Wildkampf → Begegnung im Run · Erstbegegnung je Ort + gesperrte Familien nach 10.1 (Phase 8) |
| `game_module` ✓, `game_platinum` ✓, `game_b2w2` ✓ | Alles Spielabhängige hinter `GameModule` (S2/W2 Phase 1): Team-Suche, Spielstand ausschneiden/lesen, Fingerabdruck, Kampf-Suche, Datendatei, Starter-Ort, KP im Kampf (Kampf-Kopien einmischen oder BattleMons), ob das Kampfergebnis bekannt ist. `moduleForCode("CPUD")`, `nullptr` = nicht unterstützt. Neues Spiel = neues Modul in `allModules()` + Daten. S2/W2 seit Phase 5 (14.12.2026) |

**Threading**
- Das Modul läuft im **Emulations-Thread direkt nach `RunFrame()`**. Dann steht die emulierte CPU, der RAM ist in sich konsistent
  (keine halb geschriebenen Daten wie beim externen Auslesen im Hub-LiveTest).
- **So gebaut (3b/4b):** Der Emu-Thread kopiert nur alle 15 Frames den 4-MB-Main-RAM (< 1 ms), wenn der Hintergrund-Thread
  frei ist. Der Hintergrund-Thread (`std::thread` in `Session`) sucht/vergleicht (≈ 1–2 ms), führt den Run und schreibt Dateien.
  Ergebnisse als **unveränderliche Schnappschüsse** (`shared_ptr<const …>` + Revisionszähler); die Oberfläche fragt per Timer
  (250 ms) die Revision ab (Android später genauso: Kotlin pollt einen Getter). **Nie** aus dem Emu-Thread UI anfassen,
  **nie** Netzwerk oder Dateien im Emu-Thread. `RunFrame()` endet manchmal mitten in der Spiellogik → Zwischenstände (8.3).

**Warum ohne melonDS-Abhängigkeit:** So lässt sich `nuzlocke-core` mit RAM-Dumps unit-testen, ohne Emulator, ohne UI (Abschnitt 11).
Anfangs liegt es als Ordner `src/nuzlocke/` im Desktop-Fork. Spätestens in Phase 6 (Android) in ein eigenes Repo auslagern und in beiden
Forks als Git-Submodul einbinden (Alternative: per Skript kopieren – Nico entscheiden lassen, Submodule kurz erklären).

### 4.1 Seiten im Emulator – Entscheidung 02.12.2026

- **Nicos Entscheidung:** keine WebView, keine Website. Die **wichtigsten** Hub-Seiten werden als echte App-Seiten **neu gebaut**;
  der Hub-Code ist Vorlage für Logik, Daten und Texte. Die frühere WebView-Idee ist verworfen.
- **Fokus Handy (Nico, 07.12.2026):** Die Windows-Version war das Testbett („erstmal obs überhaupt gut läuft“).
  Neue Komfort-Funktionen (z. B. Typen ziehen) **nur auf Android** bauen, Windows nicht nachziehen, außer Nico
  will es. Kern-Änderungen gelten natürlich weiter für beide.
- **Erst Windows (Qt), dann Android (Compose).** Nico muss es selbst sehen und testen können. Doppelte Oberflächen-Arbeit ist bewusst
  akzeptiert → Logik (Rechner, Daten) möglichst einmal in C++ (`calc`, `data`) und auf Android per JNI wiederverwenden.
- **Oberste Anforderung: Das Spiel wird beim Öffnen einer Seite nie pausiert oder unterbrochen.** Wechsel Spiel ↔ Seite fließend.
  - **Entschieden (Phase 2a):** eigenes handygroßes Fenster rechts neben dem Spiel (`PokeHubPanel`), nicht eingebettet (Archiv C, Phase 1–2).
  - melonDS hat die Option `PauseLostFocus` (`Window.cpp` ~Z. 1043, Standard aus). Darf beim Wechsel in eine PokéHub-Seite **nicht**
    greifen, auch wenn sie an ist (Seitenfenster zählt nicht als „Fokus verloren“).
  - Seiten-Code läuft im UI-Thread, nie im Emu-Thread; nichts Blockierendes im UI-Thread (Netzwerk asynchron, große Daten vorab laden).
    Ton und Bildrate dürfen beim Öffnen/Tippen nicht stocken.
  - Tastatur: Tippt man in einer Seite (Suchfeld), darf das Spiel die Tasten nicht bekommen. Zurück zum Spiel = ein Klick/Hotkey.
    Controller (SDL) soll weiter ans Spiel gehen.
  - Android (entschieden 6e): Seiten als **Vollbild über dem Spiel**, Emulation läuft im Hintergrund weiter (melonDS Android pausiert sonst beim
    Öffnen von Menüs – prüfen).
- **Seiten, erste Runde:** Pokédex, Typen, Fangrate, Schaden (Nachschlagen/Rechner, brauchen keine Live-Daten).
  **Danach:** Team & Boxen live, Run-Dashboard, Duo (Live-Session zwischen beiden Apps, Abschnitt 10).
- **Entscheidungen Phase 2 (02.12.2026, Nico):**
  - **QML** (Qt Quick) mit **Qt Quick Controls Material-Stil** – gleiche Designsprache wie Android/Compose.
  - **Mobil zuerst:** Nico selbst nutzt am PC weiter die Website. Die Windows-Seiten sind vor allem eine **Vorschau, wie es beim Freund
    auf dem Handy aussieht** → Hochformat, große Tippflächen, Handy-Navigation; am PC in einem handygroßen Bereich neben dem Spiel.
    Desktop-Optik ist zweitrangig. Farben/Stil angelehnt an die Handy-Startseite des Hubs (`mobile.html/.css`: dunkles Blau, Menüfenster
    wie im Spiel).
  - **Daten:** erst Platin-**Originaldaten** (eingebaut, offline), danach **Werte aus der geladenen ROM** – mit **Schalter** Original ↔ ROM.
- Hub-Seiten laden ihre Daten zur Laufzeit von PokeAPI (online). Die App bekommt sie **vorab generiert und eingebaut** (offline).
  Sprites nicht ins Repo (Urheberrecht) – wie im Hub online laden und lokal zwischenspeichern.

---

## 5. Repos, Ordner, Git

| Repo (geplant) | Herkunft | Zweck |
|---|---|---|
| `NicoCzieczor/melonDS` | Fork von `melonDS-emu/melonDS`, Branch `master` | Windows-Version |
| `NicoCzieczor/melonDS-android` | Fork von `rafaelvcaetano/melonDS-android`, Branch `master` | Android-App |
| `NicoCzieczor/Pokemon-Hub` | Nicos eigenes | **nur lesen**, Referenz-Code und Vorlage für die Seiten |

**Workspace:** eigener VS-Code-Workspace **`C:\dev\pokehub`** – nicht der Hub-Ordner. Diese Datei liegt dort als `C:\dev\pokehub\CLAUDE.md`;
Claude Code liest sie auch, wenn es in einem Unterordner gestartet wird. Sie liegt **nicht in Git** → nach größeren Änderungen eine Kopie
in den Fork committen als **`docs/CLAUDE-kopie.md`** (nicht `CLAUDE.md` – die würde Claude Code beim Lesen von Dateien in
`docs/` zusätzlich laden). Daneben liegt das Archiv **`docs/ARCHIV.md`** (nur dort, keine Kopie).

**Lokale Ordner:**
- `C:\dev\pokehub\melonDS`, `C:\dev\pokehub\melonDS-android`
- Hub: **`C:\Users\Cziec\Dateien\PokemonHub-PWA`** (Nicos Arbeitsordner, enthält oft ungepushte Änderungen) → diesen Ordner lesen,
  **keinen zweiten Klon** anlegen. Ist über `C:\dev\pokehub\.claude\settings.json` (`permissions.additionalDirectories`) freigegeben –
  `/add-dir` gibt es in der VS-Code-Erweiterung nicht. Lesen geht ohnehin per absolutem Pfad.
  **Nicht verwechseln** mit `C:\Users\Cziec\Dateien\Pokemon` (vermutlich älterer Stand, ohne `SaveViewer/`).

Keine Leerzeichen oder Umlaute im Pfad und **nicht in OneDrive-synchronisierten Ordnern** (Desktop, Dokumente) – das bremst oder
zerschießt CMake, MSYS2 und Gradle.

**Upstream-Updates** (nur bei Bedarf, z. B. wichtiger Bugfix):
```bash
git remote add upstream https://github.com/melonDS-emu/melonDS.git   # einmalig
git fetch upstream && git merge upstream/master
```

**`.gitignore` ergänzen (in beiden Forks):**
```
*.nds
*.sav
*.dsv
*.ml[1-8]
*.mln
bios*.bin
firmware.bin
fixtures/
local/
*.jks
*.keystore
```
(melonDS speichert Savestate-Slots als `<ROM>.ml1` … `.ml8`, per Dialog als `.mln`.)

**GitHub Actions in Forks:** Sind standardmäßig **aus**. Nico muss im Fork einmal auf den Tab „Actions“ und sie aktivieren.

---

## 6. Setup & Build – Windows (Desktop-Fork)

Offizielle Anleitung: `BUILD.md` im melonDS-Repo. Kurzfassung (x64):
1. **MSYS2** installieren (`C:\msys64`), Terminal **„MSYS2 UCRT64“** öffnen, `pacman -Syu` (ggf. Terminal neu öffnen und wiederholen).
2. Abhängigkeiten:
   ```bash
   pacman -S git mingw-w64-ucrt-x86_64-{toolchain,cmake,SDL2,libarchive,enet,zstd,faad2}
   pacman -S mingw-w64-ucrt-x86_64-{qt6-base,qt6-svg,qt6-multimedia,qt6-tools}
   pacman -S mingw-w64-ucrt-x86_64-{qt6-declarative,qt6-imageformats}   # PokéHub: QML-Seiten, WebP-Bilder
   ```
   (MSYS2 hat Qt 6.12.1, Stand 02.12.2026.)
3. Bauen: `cmake -B build` und dann `cmake --build build -j$(nproc)`. Ergebnis: `build/melonDS.exe`.
4. Dynamischer Build → die DLLs liegen in MSYS2. **Starten aus der UCRT64-Umgebung** (oder `C:\msys64\ucrt64\bin` in den PATH).
   **Seit 11.12.2026:** `scripts/deploy-dlls.sh` kopiert alle DLLs (windeployqt6 + `ldd`, ≈ 1 min, `build/` dann
   ≈ 280 MB) und schreibt `build/qt.conf` (`QmlImports = qml` – ohne sucht Qt die QML-Module unter
   `../share/qt6/qml` und die PokéHub-Seiten laden nicht). Danach startet `build\PokeHubEmu.exe` per Doppelklick und
   lässt sich direkt an die Taskleiste anheften (Nico benutzt das statt der `.cmd`; Builds überschreiben die .exe an
   derselben Stelle → angeheftet = immer neuester Stand). **Neu laufen lassen nach jedem `pacman -Syu` und wenn ein
   neues Qt-/QML-Modul oder eine neue Bibliothek dazukommt** (z. B. neuer `import` in QML, neues `find_package`) –
   sonst fehlt es beim Start ohne MSYS2. Ein neuer Build löscht die DLLs nicht. Geprüft: Start mit PATH nur Windows → Oberfläche lädt.

**MSYS2 aus Claude Code heraus nutzen:** Claude Code läuft unter Windows in Git Bash, gebaut werden muss aber in MSYS2 UCRT64.
Dafür gibt es `scripts/msys.sh` im Fork (angelegt 02.12.2026):
```bash
#!/usr/bin/env bash
WINPWD="$(pwd -W)"
MSYSTEM=UCRT64 /c/msys64/usr/bin/bash.exe -lc "cd \"\$(cygpath -u '$WINPWD')\" && $*"
```
`CHERE_INVOKING=1` funktioniert aus Git Bash **nicht** (kommt in MSYS2 nicht an → Login-Shell landet in `/home/Cziec`), daher das explizite `cd`.
`.gitattributes` erzwingt `*.sh text eol=lf` (Git für Windows hat `core.autocrlf=true`, CRLF würde bash brechen).
Nutzung: `scripts/msys.sh "cmake --build build -j\$(nproc)"`, Start: `scripts/msys.sh ./build/melonDS.exe`.
Falls das zickt: `C:\msys64\msys2_shell.cmd -ucrt64 -defterm -no-start -here -c "<befehl>"`.
Builds dauern → **im Hintergrund laufen lassen** und Fehlermeldungen gezielt lesen (nach `error:` filtern).

**CI:** `.github/workflows/build-windows.yml` baut bei Push auf `master` mit MSVC + vcpkg (Preset `release-windows-x86_64`) und lädt
`melonDS.exe` als Artifact hoch. Die Workflows für macOS/BSD/Ubuntu können im Fork deaktiviert werden (spart Minuten).
**Stand 07.12.2026:** Im Desktop-Fork ist Actions **aus** (0 Läufe). Würde auch scheitern: `vcpkg.json` hat kein
`qtdeclarative` (QML) – und ab Phase 7 kein `qtwebsockets`. Gebaut wird nur lokal mit MSYS2. Erst angehen, wenn Nico
eine Windows-EXE aus der CI will.

**ROM/BIOS:** melonDS bringt eine freie BIOS-Ersatzimplementierung mit (`freebios/`, `src/FreeBIOS.*`). Pfade zu ROM, Spielstand und
Savestates nie hart in den Code schreiben.

**Neben dem normalen melonDS:** Nico hat sein bisheriges melonDS (1.0 RC) installiert. Eigene Version darf dessen Einstellungen und
Spielstände nicht überschreiben → **geprüft 02.12.2026:** Der Windows-Build ist standardmäßig portabel (`PORTABLE=ON`), `melonDS.toml`
liegt neben der eigenen `.exe` – getrennt von Nicos Installation. Die `.sav` schreibt melonDS neben die ROM →
zum Testen Kopien in `C:\dev\pokehub\testspiel\` benutzen, nie die Originale.

---

## 7. Setup & Build – Android (ab Phase 6)

**Entscheidungen Phase 6 (Nico, 06.12.2026):**
- Kern per **Kopier-Skript** (`scripts/sync-core-android.sh` im Desktop-Fork, kommt in 6c) nach
  `melonDS-android/app/src/main/cpp/nuzlocke/` – **bearbeitet wird nur im Desktop-Fork**, die Kopie nie von Hand.
- App **„PokéHub Emu“**, `applicationId = de.nicoczieczor.pokehubemu` (seit 6b; Debug-Build `….pokehubemu.dev`,
  „PokéHub Emu Dev“). Version `AppConfig.versionName` = **`0.<Phase>.x`** (6b: `0.6.0`, 6h: `0.6.1`), `versionCode` bleibt 41
  (gleicher Code darf drüber installiert werden, nur kleiner nicht).
- Getestet wird im **Android-Emulator (AVD) am PC** – Nico hat kein Android-Gerät. Ich mache Fotos/Taps per `scripts/avd.sh`.
- Seiten-Logik aus `PokeHubBridge.cpp` wandert als JSON in den Kern (6d), damit Kotlin sie nicht nachbauen muss.
- **Daten je Spiel (S2/W2 Phase 8 Teil 1):** Kotlin gibt alle `*-original.json` aus den Assets an den Kern
  (`addDataFile`), `PokeHubAndroid.cpp` lädt je Datei + Edition beim ersten Bedarf (`originalData`; Platin immer mit
  Edition „platinum“, sonst läge es doppelt im Speicher). Bild-Adressen kommen aus dem Kern (`data.spriteBase` →
  `spriteUrl` ist `@Composable` und liest `LocalHubInfo`; Orden `image`/`badgeImage`, Trainer `sprite`).
- **6e (Nico, 07.12.2026):** PokéHub als **Vollbild-Seite** über dem Spiel (wie das Windows-Fenster, Spiel läuft hörbar
  weiter, Zurück = wieder Spiel) – keine halbe Schublade. Geöffnet über einen **Pokéball-Knopf in der Tastenleiste**
  (neben Vorspulen) als echte melonDS-Taste (`LayoutComponent`/`Input`): im Layout-Editor verschiebbar und auf eine
  Controller-Taste legbar.

**Stand des Klons (06.12.2026):** `C:\dev\pokehub\melonDS-android`, Upstream-Commit `909647ba` (v2.0.1+), Submodule
`melonDS-android-lib`, `oboe`, `faad2`, `enet` (rcheevos liegt direkt im Repo). Remotes: `origin` = Nicos Fork
(`NicoCzieczor/melonDS-android`, muss Nico auf GitHub noch anlegen), `upstream` = rafaelvcaetano. `.gitignore` ergänzt,
`.gitattributes` (`*.sh` LF). Gradle **9.7.1**, Kotlin 2.4.10, compileSdk **37**, minSdk 24, AGP mit JDK 21.
Schon im Projekt: Coil 2.7 (Bilder), OkHttp, kotlinx.serialization, navigation-compose, Hilt, Room.
**Andockstellen (gefunden 06.12.2026):**
- Native Bibliothek wird über **`app/CMakeLists.txt`** gebaut (nicht `app/src/main/cpp/`), Ziel `melonDS-android-frontend`.
- Hook: `app/src/main/cpp/MelonInstance.cpp` Z. 359 `u32 nLines = nds->RunFrame();` in `MelonInstance::runFrame()`.
- `EmulatorActivity.kt` hat eine Compose-Ebene `binding.layoutCompose`. Pausiert wird nur explizit
  (`viewModel.pauseEmulator`), Overlays über `EmulatorOverlayTracker`/`EmulatorOverlay`; **Controller-/Tasten-Eingaben
  gehen nur ans Spiel, wenn kein Overlay aktiv ist** (`dispatchKeyEvent`, Z. ~890) → PokéHub dort **nicht** eintragen.
  `onPause()` pausiert das Spiel → PokéHub muss in derselben Activity bleiben (keine eigene Activity).
- **CI** (`.github/workflows/main.yaml`, „PokéHub Emu APK“, seit 6h): Push auf `master` (oder von Hand) →
  `assembleGitHubProdRelease` → Artifact `PokeHubEmu.apk`. **Release = Versionsnummer hochzählen:** Gibt es zu
  `AppConfig.versionName` (z. B. `0.6.1`) noch keinen Tag, legt die CI ein **echtes Release** an (Tag = Version ohne
  „v“, Name „PokéHub Emu 0.6.1“, Text aus **`.github/pokehub-release.md`** – für den Freund auf Deutsch, erscheint
  auch im Update-Dialog –, APK dran, „latest“). Sonst nur bauen. Ob ein Android-Commit ein Release wird, entscheide
  ich selbst (Abschnitt 2; dann Version + Notiz-Datei anpassen). Die alte Vorabversion `pokehub-latest` (6b–6g) wird nicht mehr
  aktualisiert. **Link für den Freund:** https://github.com/NicoCzieczor/melonDS-android/releases/latest.
  Fehlen die Secrets, bricht der Build sofort mit Hinweis ab. Kein `gh` installiert → Status über die öffentliche API
  (`curl -s https://api.github.com/repos/NicoCzieczor/melonDS-android/actions/runs?per_page=3`).
- **Eingebauter Updater** (gitHub-Flavor, `app/src/gitHub…/GitHubApi.kt`, `GitHubProdUpdatesRepository`): prüft
  `releases/latest` (ignoriert Vorabversionen) und vergleicht den **Tag-Namen** mit der eigenen Version. Seit 6b auf
  `NicoCzieczor/melonDS-android` umgebogen. Seit 6h: eigene Version per `Version.fromAppVersionName` (erste `x.y[.z]`
  im versionName, Upstream warf bei „0.6.0 (abc1234) GH“), Schalter „Check for updates“ aus = wirklich aus
  (Upstream-Fehler), Prüfung bei jedem App-Start (höchstens alle 5 min, Upstream 22 h). Ablauf: `RomListActivity` →
  `UpdatesViewModel` → `ProdUpdateAvailableDialog` (Englisch, Release-Text als Markdown; Skip/Cancel/Update) →
  `GitHubUpdateInstallManager` (DownloadManager → PackageInstaller-Session). RetroAchievements bekommt User-Agent
  `melonDS-android/0.6.x-…` (egal: Random-ROM).
**Skripte (im Android-Fork, seit 6a committet, beide erprobt):** `scripts/gradle.sh <tasks>` (setzt `JAVA_HOME` auf
Android Studios `jbr` und ruft `gradlew.bat`), `scripts/avd.sh shot <png> | tap x y | log | install [apk] | adb …` (adb aus
`%LOCALAPPDATA%\Android\Sdk`).

- **AVD startete nicht (06.12.2026):** „Windows Hypervisor Platform is not enabled“ trotz Neustarts. Ursache:
  **Virtualisierung im BIOS aus** (`Win32_Processor.VirtualizationFirmwareEnabled = False`; Ryzen 9 5900X, Gigabyte
  X570 UD, BIOS F36e) → Entf beim Start, F2 (Advanced), **Tweaker → Advanced CPU Settings → SVM Mode → Enabled**, F10.
  Danach Windows-Feature „Windows-Hypervisorplattform“ an. Prüfen: `emulator.exe -accel-check` (SDK `emulator\`).
  Nach SVM an: AVD **„Pixel 8“** (API 37, x86_64) läuft, `adb` sieht es als `emulator-5554`.
- **Installiert (06.12.2026):** SDK `C:\Users\Cziec\AppData\Local\Android\Sdk` (NDK 28.0.13004108, CMake 3.22.1,
  Plattform android-37.0), `local.properties` (`sdk.dir`, nicht in Git). Android Studios `jbr` ist **Java 25** (nicht 21).
- `scripts/avd.sh` setzt `MSYS_NO_PATHCONV=1` – sonst macht Git Bash aus `/sdcard/…` einen Windows-Pfad.
  Folge: Lokale Pfade für `adb push` selbst umwandeln (`"$(cygpath -w /c/…)"`), sonst „cannot stat“.
- Testspiel-**Kopie** im AVD: `/sdcard/Download/PokeHub/Platin-Random-2026-10-27-0054.nds/.sav` (= Champ-Stand),
  in der App als ROM-Ordner gewählt (Datei-Auswahl → Downloads → PokeHub → „Use this folder“).
- **AVD selbst starten lassen** (Nico über den Device Manager). Mein Start per `emulator.exe -avd Pixel_8` aus Git Bash
  hing 4+ min auf „offline“. AVD hat 8 GB RAM / 4 Kerne – reicht.
- Bildschirm-Tasten melonDS Android (Hochformat, unter dem DS-Bild): DS zuklappen · Touch an/aus · Mikrofon · Vorspulen.
  Render-Standard ist **Software** (`video_renderer`, `SharedPreferencesSettingsRepository.kt`).
- Voraussetzungen: Android Studio (bringt SDK), **NDK 28.0.13004108** und CMake über den SDK-Manager, **JDK 21** (wie in der CI).
  Installiert ist ein Oracle-JDK 23 (`C:\Program Files\Java\jdk-23`) → nicht benutzen, sondern Android Studios `jbr`.
- Klonen **mit Submodulen**: `git clone --recurse-submodules <fork-url>` (Submodule: `melonDS-android-lib`, `oboe`, `faad2`, `enet`).
- Debug-Build: `scripts/gradle.sh :app:assembleGitHubProdDebug` → APK
  `app/build/outputs/apk/gitHubProd/debug/app-gitHub-prod-debug.apk` (≈ 53 MB, ID `de.nicoczieczor.pokehubemu.dev`,
  Titel „PokéHub Emu Dev“; bis 6a `me.magnum.melonds.dev` „melonDS Dev“ – die liegt noch im AVD). Erster Build
  06.12.2026: **8½ min, ohne Fehler** (mit Java 25 aus `jbr` kein Problem). Installieren + starten: `scripts/avd.sh install`,
  `scripts/avd.sh adb shell monkey -p de.nicoczieczor.pokehubemu.dev -c android.intent.category.LAUNCHER 1`.
- **Zeilenenden:** Einzelne Upstream-Dateien liegen mit CRLF im Repo (z. B. `values-b+id/strings.xml`). `sed -i` aus
  Git Bash macht daraus LF → riesiger Diff. Solche Dateien mit dem Edit-Werkzeug ändern; vorher `git ls-files --eol`.
  Der gitHub-Flavor baut 3 ABIs (arm64, x86_64, armeabi-v7a) – für schnelle Probe-Builds später nur x86_64.
  **Achtung:** Jede Änderung in `buildSrc` (z. B. Versionsnummer in `AppConfig.kt`) baut lokal **alles** neu
  (≈ 11 min statt 12 s) → Version erst direkt vor dem Commit hochzählen, nicht zwischen Probe-Builds.
- Testen ohne das Handy des Freundes: Android-Emulator aus Android Studio (x86_64-Image; die App baut auch für x86_64).
- **Eigene App-Identität**, damit sie neben dem echten melonDS installiert werden kann:
  - In `app/build.gradle.kts` nur `applicationId` ändern (z. B. `de.nicoczieczor.pokehubemu`), **`namespace` bleibt** `me.magnum.melonds`
    (sonst müssten alle Kotlin-Packages umziehen). App-Name in den String-Ressourcen ändern.
- Versionen: `buildSrc/src/main/kotlin/AppConfig.kt` (`versionCode`, `versionName`). Für jedes Update `versionCode` erhöhen.
- UI-Stack: Kotlin + **Jetpack Compose** (Compose BOM in `gradle/libs.versions.toml`); Seiten nativ in Compose, siehe 4.1.
- Hook: `app/src/main/cpp/MelonInstance.cpp`, Funktion `MelonInstance::runFrame()`, direkt nach `u32 nLines = nds->RunFrame();`.
  → `melonDS-android-lib` (der Kern) muss dafür **nicht** geforkt werden. Modul über `app/src/main/cpp/CMakeLists.txt` einbinden.
- **CI:** seit 6b eigene `main.yaml` (oben). Secrets `MELONDS_KEYSTORE` (Keystore als Base64) und
  `MELONDS_KEYSTORE_PASSWORD`, Key-Alias `melonds` – alles eingerichtet (Archiv C, Phase 6b).
- **Keystore** (`C:\dev\pokehub\keystore\pokehub-emu.jks`, nie ins Repo) ist erzeugt und gesichert. Geht er verloren,
  kann der Freund keine Updates mehr installieren (andere Signatur), und die Registrierung bei Google hängt am Schlüssel.
- **Android-Entwicklerverifizierung:** 2027 weltweit Pflicht für Installationen auf zertifizierten Geräten. Für diesen Fall passt die
  „Limited distribution“ (für Studierende/Hobby, Freund nimmt eine Einladung an). Vorher auf developer.android.com/developer-verification
  den aktuellen Stand prüfen.

---

## 8. Platin-Fachwissen

### 8.1 Pokémon-Datenstruktur (PK4)
Quelle: Hub `SaveViewer/pt-save.js` (selbst nach PKHeX) – dort ist alles getestet.

- Größe: **Box 136 Byte (0x88)**, **Team 236 Byte (0xEC)** = Box-Teil + 100 Byte Kampfwerte.
- Kopf: `0x00` PID (u32), `0x04` Flags (u16), `0x06` **Prüfsumme** (u16).
- `0x08–0x87`: 4 Blöcke à 32 Byte (A, B, C, D), **verschlüsselt und gemischt**:
  - Verschlüsselung: LCG mit Startwert = Prüfsumme. Pro u16: `seed = seed * 0x41C64E6D + 0x6073` (32 Bit), dann `wert ^= seed >> 16`.
  - Mischung: `sv = (PID >> 13) & 31` → Tabelle `BLOCK_POSITION` aus `pt-save.js` (32×4 Einträge) übernehmen.
  - Prüfsumme = Summe aller u16 von `0x08–0x87` (entschlüsselt + entmischt) `& 0xFFFF`. Stimmt sie → echtes Pokémon.
- Team-Zusatz `0x88–0xEB`: gleiche Verschlüsselung, aber Startwert = **PID**.
- Komplett leer (alles 0) = leerer Platz.

**Felder (nach Entschlüsseln und Entmischen)**
| Offset | Feld |
|---|---|
| 0x08 | Spezies (u16, Nationaldex 1–493) |
| 0x0A | Item (u16) |
| 0x0C / 0x0E | TID / SID (u16) |
| 0x10 | EXP (u32) |
| 0x14 / 0x15 / 0x17 | Freundschaft / Fähigkeit / Sprache |
| 0x18–0x1D | EVs |
| 0x28–0x2F | 4 Attacken (u16) · 0x30–0x33 AP · 0x34–0x37 AP-Plus |
| 0x38 | IVs (u32, je 5 Bit) · **Bit 30 = Ei** · Bit 31 = hat Spitzname |
| 0x40 | Bit 0 Schicksalsbegegnung · Bits 1–2 Geschlecht (0 ♂, 1 ♀, 2 –) · Bits 3–7 Form |
| **0x44 / 0x46** | **Ei-Ort / Fangort (Platin-Feld)** |
| 0x48 | Spitzname: 11 × u16 im Gen-4-Zeichensatz, Ende `0xFFFF` (Tabelle `chars` in `data-pt.js`) |
| 0x5F | Herkunftsspiel |
| 0x68 | OT-Name (8 × u16) |
| 0x78–0x7A / 0x7B–0x7D | Ei-Datum / Fangdatum (Jahr−2000, Monat, Tag) |
| **0x7E / 0x80** | **Ei-Ort / Fangort (DP-Feld)** |
| 0x82 / 0x83 | Pokérus / Ball (0x86 = HGSS-Ball; Hub nimmt `max(0x83, 0x86)`) |
| 0x84 | Fanglevel (Bits 0–6) · OT-Geschlecht (Bit 7) |
| 0x85 | Begegnungsart |
| **Team:** 0x88 | Status (u32) · 0x8C Level · **0x8E KP aktuell** · 0x90 KP max · 0x92–0x9A Ang/Vert/Init/SpAng/SpVert |

- **Fangort** = `u16@0x46` wenn ≠ 0, sonst `u16@0x80`. **Ei-Ort** analog `0x44` / `0x7E`. (So macht es `pt-save.js`, Z. ~296.)
- **Begegnungsort für Nuzlocke/Soul Link** = Ei-Ort falls vorhanden, sonst Fangort (wie `encounterLocation()` in `soul-link.js`).
- Starter erkennen: Fangort 16 (Route 201) + Fanglevel 5 + kein Ei-Ort (wie `hub-save.js`).
- Ortsnamen: Tabellen `loc0`, `loc2000`, `loc3000` in `data-pt.js` (`text.de` / `text.en`); Lookup wie `HubSave.locName()`:
  ID ≥ 3000 → `loc3000[id-3000]`, ≥ 2000 → `loc2000[id-2000]`, sonst `loc0[id]`.
- Shiny: `(TID ^ SID ^ (PID >> 16) ^ (PID & 0xFFFF)) < 8`.
- **Dauerhafter Schlüssel eines Pokémon:** `PID-TID-SID` – **PID hex (klein, ohne Nullen vorn), TID und SID dezimal**, genau wie
  Hub `SoulLink.monKey` (z. B. `4fbba15c-13706-52857`; Pins/Duo hängen daran). `Pokemon::key()` in `core/pk4`. Bleibt bei
  Entwicklung, Box-Umzug, Spitznamenänderung gleich.
- **Formen:** Das Spiel speichert eine Form-Nummer (0x40, Bits 3–7). In unseren Daten stehen die Formen seit 3a in
  Spiel-Reihenfolge mit Feld `game` (`forms[i].game == i + 1`, beim Laden geprüft); `GameData::formIndex()` übersetzt.
  Rotom 1 Hitze … 5 Schneid, Arceus 9 = „???“ (wie Hub `SaveViewer/main.js`). **Anzeige** (Nico): „???“ steht in der
  Formen-Auswahl ganz unten (`speciesDetail` in `PokeHubBridge.cpp`; ausgewählt wird über `index`, nicht über die Position).
- Getauscht (TID/SID ≠ Spieler) → nie automatisch verknüpfen.
- **Plausibilität Team-Eintrag** (aus Hub `live-mem.js`, siehe 13): Level 1–100, alle 6 Werte 1–999, KP ≤ KP max. Ohne Basiswerte (Randomizer!).

### 8.2 Spielstand (.sav, 512 KB)
- melonDS-`.sav` = rohe 0x80000 Byte. Zwei Partitionen à **0x40000**; das Spiel schreibt abwechselnd.
- **General-Block** ab Partitionsanfang, Größe **0xCF2C**. **Storage-Block** (PC) ab **0xCF2C**, Größe **0x121E4**.
- Footer (0x14 Byte am Blockende): Spar-Zähler (u32 @ Ende−0x14 und −0x10), Größe (u32 @ −0xC), Magic `0x20060623` (@ −0x8),
  CRC16 (u16 @ −0x2) über den Block ohne Footer. Neuerer Block per Zähler; ist er kaputt, den älteren nehmen (`pickBlock()` in `pt-save.js`).
- General-Block: Trainer `0x68`, **Team-Anzahl `0x9C`, Team `0xA0`** (6 × 236), Pokédex `0x1328`, Pension `0x1654`, Rivale `0x27E8`.
- Storage-Block: 4 Byte Kopf, dann **18 Boxen × 30 Plätze × 136 Byte**, danach Boxnamen (18 × 40 Byte) und Hintergründe.

### 8.3 RAM
- DS-Main-RAM: 4 MB ab `0x02000000`. In melonDS: `nds->MainRAM` (`u8*`), `nds->MainRAMMask` (`0x3FFFFF` beim DS) →
  `MainRAM[addr & MainRAMMask]`. Desktop: `emuInstance->getNDS()` bzw. `emuInstance->nds`.
- **Keine festen Adressen benutzen.** Sie hängen von Sprache/Version ab, und Platin legt seine Daten dynamisch ab.
- Die Pokémon liegen im RAM **im gleichen verschlüsselten Format wie im Spielstand** (vom Hub-LiveTest bestätigt).
- **Es gibt mehrere Kopien** (Erfahrung aus dem Hub): die aktuelle, Kopien vom letzten Speichern und bei Platin den vorletzten Stand
  (zweite Hälfte der Datei). Regel aus `live-mem.js`: Es gilt die Kopie, die sich **zuletzt geändert** hat; bei Gleichstand eine, die
  so in keiner Fassung der Datei steht; der vorletzte Stand zählt nie.
- **Bestätigt 03.12.2026** (Dump `test-phase1.bin`, Archiv E): Der General-Block liegt im RAM 1:1 wie im Save, der
  Storage-Block (Boxen) direkt dahinter. `blockBase = teamAdresse − 0xA0`; `+0x68` Trainername, `+0x9C` Team-Anzahl,
  `+0xCF2C + 4` Box 1 Platz 1, Footer (Größe, Magic, Zähler) wie in der Datei. Alle Save-Offsets gelten also auch im RAM.
- **Geklärt 03.12.2026 (Details Archiv E):**
  - Das Spielstand-Team ändert sich **im Kampf nie**. Der Kampf legt eigene Team-Strukturen an (gleicher Aufbau: Kapazität 6,
    Anzahl, 6 × 236 verschlüsselt, aber ohne Trainer davor), eine davon läuft live mit → KP/K.O. im Kampf von dort.
  - Auf dem Titelbild liegen nur **Ladepuffer** (beide Hälften der Speicherdatei, stehen still, werden teils überschrieben).
    Live = die Kopie, deren Spielzeit läuft.
  - **Zwischenstände:** Das Spiel entschlüsselt Box-Teil und Kampfwerte eines Pokémon nacheinander im RAM und setzt dabei
    Flags @0x04 – jeder Teil kann verschlüsselt oder offen gelesen werden; Flags gehören nicht zum Inhalt.
- **Aktuelle Karte – gefunden 10.12.2026** (pret `field_overworld_state.h`, `save_table.c`): General **`+0x1280`** =
  `FieldOverworldState.player` (`struct Location`: i32 Karte, Warp, x, z, Blickrichtung), danach entrance/previous/
  special/exit (je 20 Byte). Karte = Nummer in pret `generated/map_headers.txt` (593 Karten, 342 Route 201, 391 Route
  219, 418 Sandgemme). Das Spiel schreibt **live** hinein, auch beim Übergang Route → Stadt ohne Tür; x/z bei jedem
  Schritt. Ortsname: `res/field/maps/<karte>/header.json` `locationName` → Index in `res/text/location_names.json` =
  **dieselbe Nummer wie der Fangort** im PK4 (das Spiel schreibt beim Fangen `MapHeader_GetMapLabelTextID`). Geprüft an
  9 Dumps + Testspiel-.sav (Test `map-test`). In den Daten: `maps[]` (key, loc, type, wild).
- **Kampf-Struktur – gefunden 10.12.2026** (pret `field_battle_data_transfer.h`): `FieldBattleDTO` im Heap, in Nicos
  Kampf-Dumps bei `0x022A66CC`: `+0x00` battleType (Bit 0 Trainer, 1 Doppel, 2 Link, 3 2vs2, 4 Tag, 5 Safari,
  6 KI-Partner, 8 Roamer, 9 Pal Park, 10 Fang-Tutorial; 0 = Wild einzeln), `+0x04` 4 Zeiger auf Teams (0 = Spieler-
  Kopie vom Kampfbeginn, 1 = Gegner, 2/3 Partner/2. Gegner), `+0x14` resultMask (im Kampf 0, danach 1 Sieg, 2
  Niederlage, 4 gefangen, 5 Spieler geflohen, 6 Gegner geflohen), `+0x18` 4 Trainer-IDs, `+0x158` Ortsname
  (Fangort-Nummer), `+0x15C` Karte, `+0x190` battleStatusMask (Bit 1 Honigbaum, 3 Legendär/Static, 6 Giratina).
  **Wildes Pokémon hat die TID/SID des Spielers als OT** (pret `CreateWildMon`) → sein Schlüssel ist schon im Kampf
  der spätere Fang-Schlüssel. Trainer-Pokémon: zufällige OT-ID. **Kampf läuft** = Gegner-Team liegt zweimal im RAM
  (Kampf-Struktur + live mitlaufende Kopie des Kampfsystems, z. B. `0x022CA1DC`); nach dem Kampf bleibt die
  Kampf-Struktur als **Rest** liegen (`nach-kampf`: resultMask 5 = geflohen, `nach-trainer`: Trainer 360, Sieg), die
  Kopie ist weg. Statics ohne Legendär-Bit nur Rotom (Kanto-Schloss) und Kryppuk (Route 209), alle anderen Statics
  (auch Driftlon) haben Bit 3.

### 8.4 Flags & Variablen (Story-Fortschritt) – gefunden 06.12.2026
- Im General-Block (Save und RAM gleich): **Variablen ab `0xDAC`** (u16, Index = Var-Nr. − 0x4000, 288 Stück),
  **Flags ab `0xFEC`** (Bit `n` = Byte `0xFEC + n/8`, Bit `n % 8`). Nummern aus pret `generated/vars_flags.txt`
  (Aufzählung, jede Zeile +1, `X = Y` setzt auf Y; Kopie in `C:\dev\pokehub\cache\pokeplatinum\generated\`).
  Belegt: Dumps `fixtures/vor-trainer.bin`/`nach-trainer.bin` (Testspiel, Live-Kopie @`0x0227E340`) → genau Flag 1720
  = `0x550 + 360` (Schwimmreifen Mariel, Route 219) neu, dazu `VAR_TOTAL_TURNS_LAST_BATTLE` 25 → 2.
- **Normale Trainer:** Flag „besiegt“ = `0x550 + Trainer-ID` (211 gesetzt im Testspiel, keine Platzhalter-IDs).
- **Story-Kämpfe setzen dieses Flag NICHT** (alle 28 = 0, auch mit Champ-Titel). Stattdessen eigene Marker, aus den
  pret-Skripten (`res/field/maps/<karte>/scripts.s`) – jeder wird **nur nach dem Sieg** auf den Wert gesetzt, alle anderen
  Schreibstellen setzen kleinere Werte (alle 643 Skripte durchsucht) → Prüfung „Var ≥ Wert“ bzw. „Flag gesetzt“:

| Kampf (fights-Index) | Marker | Nr. |
|---|---|---|
| 0 Rivale Route 201 | `VAR_FOLLOWER_RIVAL_STATE` ≥ 2 (oder einfach: Team vorhanden) | 0x4086 |
| 1 Rivale Route 203 | `VAR_ROUTE_203_RIVAL_STATE` ≥ 1 | 0x4088 |
| 2/4/6/8/11/15/16/21 Arenen | Orden (wie bisher) | – |
| 3 Mars Windkraftwerk | `VAR_VALLEY_WINDWORKS_STATE` ≥ 2 | 0x4089 |
| 5 Jupiter Ewigenau | Flag `FLAG_TEAM_GALACTIC_LEFT_ETERNA_BUILDING` | 129 |
| 7 Rivale Route 209 | `VAR_ROUTE_209_GATE_TO_HEARTHOME_CITY_STATE` ≥ 2 | 0x407B |
| 9 Rivale Weideburg | `VAR_PASTORIA_CITY_STATE` ≥ 2 | 0x407C |
| 10 Zyrus Elyses | `VAR_CELESTIC_TOWN_STATE` ≥ 1 | 0x4074 |
| 12 Rivale Fleetburg | `VAR_CANALAVE_CITY_STATE` ≥ 1 | 0x4078 |
| 13 Mars Wahrheitssee | Flag `FLAG_TEAM_GALACTIC_LEFT_LAKE_VERITY` | 186 |
| 14 Saturn Höhle am Kühnheitssee | Flag `FLAG_DEFEATED_COMMANDER_SATURN_VALOR_CAVERN` | 318 |
| 17 Saturn Galaktik-Zentrale | Flag `FLAG_DEFEATED_GALACTIC_HQ_CONTROL_ROOM_SATURN` | 173 |
| 18 Zyrus Galaktik-Zentrale | `VAR_GALACTIC_HQ_4F_STATE` ≥ 1 | 0x40D6 |
| 19+20 Jupiter & Mars Speersäule (ein Doppelkampf) | `VAR_SPEAR_PILLAR_STATE` ≥ 2 | 0x4098 |
| 22 Rivale an der Liga | `VAR_RIVAL_BEAT_SUNYSHORE_GYM` ≥ 1 | 0x40EF |
| 23–26 Top Vier | Flags `FLAG_DEFEATED_AARON/BERTHA/FLINT/LUCIAN` | 176–179 |
| 27 Cynthia | Flag `FLAG_DEFEATED_CYNTHIA` (+ Champ-Titel `gameClear`) | 180 |

- **Top-Vier-Flags werden bei jedem Betreten des Liga-Pokémon-Centers (Nord) gelöscht** (`OnTransition`) → nach einer
  Niederlage fängt die Top Vier richtig wieder bei Herbaro an. Nach dem Champ zählt `gameClear` (Flags können später weg sein).
- `FLAG_SPEAR_PILLAR_IS_DISTORTED` taugt nicht (wird später wieder gelöscht). Arenaleiter nie über Flags, nur Orden.
- Gegenprobe: Testspiel-.sav (beide Hälften), `test-phase1.bin`, `vor-trainer.bin` → alle 28 erfüllt. Ein Stand **vor**
  der Liga fehlt als Fixture (Nicos echte Run-.sav vom 04.11. hat auch schon den Champ-Titel) – Beleg für „vorher nicht
  gesetzt“ ist die Skript-Analyse oben.
- **Eingebaut 06.12.2026** (Phase 5b, Abschnitt 15): Marker kommen generiert in die Daten (`fights[].done`), Auswertung
  `readFightsDone` in `core/save_block`. Rivale Route 201 = „Team vorhanden“.

---

### 8.5 Schwarz 2 / Weiß 2 (Gen 5) – Spielstand und PK5 (S2/W2 Phase 3, 14.12.2026)
Quellen: PKHeX (`PK5.cs`, `SAV5B2W2.cs`, `SaveBlockAccessor5B2W2.cs`, `Substructures/Gen5/*`; Teil-Klon
`C:\dev\pokehub\cache\pkhex`), Speicherlogik im Decomp pokebw2 (`src/gfl/save/save_backup_system.c`,
`src/system/save_data/save_data_save_table.c`). Gegen PKHeX.Core selbst geprüft (`check-save5.mjs`, 11).
- **PK5** = PK4-Aufbau (gleiche Verschlüsselung, Sortierung, Prüfsumme, Box-Teil 136 Byte, Kampfwerte an denselben
  Stellen), aber Team **220 Byte** (Zusatz 84 statt 100). Anders: **Wesen eigenes Feld 0x41** (nicht PID % 25),
  **0x42 Bit 0 = versteckte Fähigkeit**, Bit 1 N's Glitzern; Orte nur 0x7E/0x80 (Platin-Felder 0x44/0x46 leer); Ball nur
  0x83 – Nummern 1–16 wie Items, **17–24 = Items 492–499** (Turbo … Turnierball), **25 = Traumball (576)**; 0x85 =
  Bodenart; 0x87 Pokéstar-Ruhm. Texte **UTF-16** (Ende 0xFFFF), ♂/♀ im Spiel als 0x246D/0x246E. Arten bis 649.
- **.sav (512 KB):** zwei Kopien – **Hauptkopie bei 0, Sicherung bei 0x26000** (Decomp `SAVE_BACKUP_ADDR`), das Spiel
  schreibt beide. Je Kopie ein Bereich mit 73 Blöcken an festen Stellen, hinter jedem 4 Byte (u16 Spar-Zähler des
  Blocks, u16 CRC16 wie Gen 4), bei **0x25F00 eine Tabelle aller Block-CRCs** (0x94 Byte), dahinter die Fußzeile
  **0x25F94**: u32 Spar-Zähler, u32 Größe **0x25FA4**, u32 Magic **0x31053527**, u16 frei, u16 CRC der Tabelle.
  Laden (Spiel und `readSaveFileB2W2`): Tabelle der Kopie mit dem höheren Zähler zuerst; jeder Block aus der Kopie, in
  der Anhang-CRC = Tabelle, Daten-CRC = Tabelle und Block-Zähler = Zähler der Tabellen-Kopie (Hauptkopie zuerst).
  Danach ab 0x4C000 Zusatzdaten (Kampfvideos, Ruhmeshalle …, nicht gebraucht).
- **Blöcke** (Nummer = Index in der CRC-Tabelle): 0 Boxen-Kopf `0x0` (aktuelle Box u8 @0, Namen @4 je 0x28 Byte davon
  0x14 Text, Hintergründe @0x3C4), 1–24 **Box n bei 0x400 + n × 0x1000** (30 × 136), 25 Beutel 0x18400, **26 Team
  0x18E00** (u32 Kapazität 6, u32 Anzahl, 6 × 220), **27 Trainer 0x19400** (Name @4 8 × u16, TID @0x14, SID @0x16,
  Sprache @0x1E, Edition @0x1F – 22 Weiß 2, 23 Schwarz 2 –, Geschlecht @0x21, Spielzeit @0x24 u16 h + u8 m + u8 s),
  28 Position 0x19500 (Karte i32 @0x80 – noch nicht benutzt), 45 EventWork 0x1FF00 (Flags/Variablen, Phase 6),
  **50 Pension 0x20D00** (2 × [u32 belegt = 1, 220 Byte Pokémon, u32 gesammelte EP]), **52 Geld/Orden 0x21100**
  (u32 Geld @0, Orden-Bits @4), 66 Rivale 0x23B00 (Name @0xA4, 7 Zeichen). Die vollständige Liste steht in PKHeX
  `SaveBlockAccessor5B2W2.cs`.
- **Umgesetzt in S2/W2 Phase 5 (`core/game_b2w2`, 14.12.2026):** Spielstand über SaveData→data, laufende Spielzeit
  und Zone aus GameData werden beim Herauskopieren dort eingesetzt, wo das Spiel sie beim Speichern ablegt
  (Trainer-Block +0x24, **Spieler-Block 28 @0x19500 +0x80 = `PlayerSave.location.zoneId`**, u16; in Nicos .sav 448 =
  Vapydro City). Auf dem Titelbild (keine GameData) zählt der Stand nie als „läuft“ (`SaveCandidate::canTick`).
- **Skript-Flags/-Variablen (Phase 6, `readFlagB2W2`/`readVarB2W2`):** Block 45 EventWork `0x1FF00`: 431 × u16
  Variablen ab Nr. 0x4000, Flags ab `+0x35E` (= `0x2025E`, PKHeX `EventWork5B2W2`), Nummern aus pokebw2
  `generated/flags.txt`/`vars.txt` (Namen wie `EVENT_FLAG_0x094b` verraten die Nummer). Geprüft an Nicos .sav und live
  (angekommen Eventura/Vapydro/Dausing, Starter-Var 2). `EVENT_FLAG_GAME_CLEARED` **0x960** = durchgespielt, Liga-Flags
  0x967 Anissa, 0x968 Astor, 0x969 Eugen, 0x96A Kattlea (Liga-Eingang löscht sie, wie Platin). **Achtung:**
  `EVENT_FLAG_BEAT_CHEREN_ASPERTIA_GYM` (0x96E) ist in Nicos Stand trotz Orden **nicht** gesetzt, obwohl das Skript es
  setzt → BEAT_*-Arena-Flags nicht als Marker nehmen; die Variablen passen (`…BIANCA_CHEREN_REUNION_STATE` = 4).
- **Story-Marker S2/W2 (15.12.2026, `gen-data-b2w2.mjs` STORY, wie Platin 8.4):** Arenen = Orden, Top Vier =
  Liga-Flags, Lilia = `GAME_CLEARED`, Rivale 1 = Team. Die anderen über die Zustands-Variable des Orts („≥ min“),
  die das Kampf-Skript nur nach dem Sieg setzt; der Generator prüft alle Schreibstellen (andere Skripte/Werte → Hinweis):
  Rivale Dausing-Hof `FLOCCESY_RANCH_2_RIVAL_HERDIER_STATE` ≥ 1 · Achromas Route 4 `ROUTE_4_COLRESS_STATE` ≥ 3 ·
  Rivale Ondula `UNDELLA_TOWN_RIVAL_BATTLE_STATE` ≥ 1 · Violaceus Tessera `LACUNOSA_TOWN_ZINZOLIN_CHALLENGE_STATE` ≥ 3 ·
  Violaceus Twindrake `OPELUCID_CITY_ICE_WORLD_CUTSCENE_STATE` ≥ 6 (Lysanders Haus 1, Vereisung 2, je Rüpel +1,
  Violaceus +1) · Finstertyp `OPELUCID_CITY_SHADOW_TRIAD_BATTLE_STATE` ≥ 2 · Achromas Fregatte
  `PLASMA_FRIGATE_4_COLRESS_BATTLE_STATE` ≥ 3 · G-Cis `GIANT_CHASM_GHETSIS_KYUREM_STATE` ≥ 4 · Rivale Siegesstraße
  `VICTORY_ROAD_16_RIVAL_BATTLE_STATE` ≥ 1. **Reihenfolge korrigiert:** Lysander → vereiste Stadt (Violaceus, dann
  Finstertyp) → Benson (Phase 6 hatte Violaceus nach Benson).
- **Decomp-Skripte lesen:** `VMJumpIf CMP_STACK, L` springt, wenn die Bedingung **nicht** gilt (`script_command_vm.c`:
  Sprung bei Stapelwert ≠ 1) – sonst liest man jede Verzweigung falsch herum. `CallTrainerLose` = Niederlage →
  `VM_Halt`, alles danach läuft nur nach einem Sieg. Schreibstellen einer Variable: `WorkSetConst`/`WorkAdd`.
- **ROM (Phase 7, `core/rom_data`):** Archive nach Nummer als Pfad `a/<H>/<Z>/<E>` (pokebw2 `include/constants/arc.h`):
  16 Personal (Formen ab Feld `formFile` @28, Anzahl @32), 18 Level-Attacken, 19 Entwicklungen, 21 Attacken,
  127 wilde Pokémon (je Edition eigene ROM-Datei). Formate im Kopf von `rom_data.h`/`.cpp`.
- Im RAM hält das Spiel den Bereich laut Decomp in **einem** Puffer (`SaveData::data`) – ob 1:1 wie bei Platin, klärt
  Phase 4 (Dumps). `readSaveB2W2` bekommt deshalb den Bereich als Ganzes.
  **Decomp (14.12.2026, `src/gfl/save/save_backup_system.c`, `save_data.c`, `system/save_data/save_data_save_control.c`):**
  `sv->data` = Heap-Puffer in **Datei-Layout** (Blöcke 0x100-ausgerichtet mit 4-Byte-Anhang, CRC-Tabelle, Fußzeile),
  `SaveData_GetBlockPtr` = `data + Block-Offset`. Geladen wird **schon beim Spielstart** (`SaveControl_Create` →
  `SaveData_Load`), also vor dem Titelbild. Team-Adresse − 0x18E00 = Bereichsanfang (Trainer +0x19400, **hinter** dem
  Team – bei Platin davor). Decomp-Dateien liest man ohne Sparse-Checkout mit `git -C cache/pokebw2 show HEAD:<pfad>`.
- **RAM – an Nicos Dumps bestätigt (14.12.2026, `fixtures/w2-*.bin`, W2-Run DE-Random, Werkzeug `nuzlocke_check
  …/b2w2-original.json scan5 <dump>`, Archiv E). Anders als Platin – vieles liegt NICHT im Spielstand:**
  - **SaveData-Struktur** (Heap, gleich in allen Dumps `0x02204FA4`): u32 0, 0x26000, 0x26000, Magic 0x31053527, …,
    +0x28 Spar-Zähler, +0x30 saveSize 0x25FA4, **+0x34 `data*`** → der eine Live-Spielstand (`0x02205544`), schon auf
    dem Titelbild. Muster ist eindeutig (die statische Tabelle im ARM9 hat dieselben ersten 4 Wörter, aber nicht
    saveSize/data). **Live im Spielstand:** Team (Box raus/rein sofort, KP erst nach dem Kampf wie Platin), Boxen,
    Beutel, EventWork (Flags/Variablen, Zeiger in GameData), vermutlich Geld/Orden (Block 52, nicht kopiert).
  - **Nicht live im Spielstand** (GameData hält Kopien, `GameData_SaveBackup` schreibt sie erst beim Speichern zurück):
    **Spielzeit**, Position/Karte, PlayerInfo. Spielzeit im Trainer-Block bleibt beim gespeicherten Wert stehen.
  - **GameData** (0x318 Byte, Heap `0x0223B290`, gibt es erst nach „Weiter“/„Neues Spiel“): +0 SaveControl* (dessen
    +0x10 = SaveData*), **+0x114 eigener Spieler** (`playerStates[4]`, `GAME_DATA_PLAYER_MINE`): u16 **Zone**, +0x20
    PlayerInfo (Name …); **+0x190 bag\* = data + 0x18400, +0x194 party\* = data + 0x18E00** (Erkennungsmerkmal: diese
    zwei Zeiger nebeneinander), **+0x2F0 PlayTime\*** → eigener Heap-Block {u16 h, u8 m, u8 s, u32 zuletzt gespeichert}
    = **die laufende Spielzeit**. Zone = Nummer in pokebw2 `generated/zones.txt` (Zeile − 2: 448 Vapydro City, 446
    Route 20, 454 Pokémon-Center Vapydro) – Ortsname über `res/field/zones/<zone>.json` `place`.
  - **Weitere Kopien** (nie live, Locator darf sie nicht nehmen): nach „Weiter“ ein Spielstand-Rest bei `0x0223B238`
    (Team voll, Boxen teils überschrieben, ändert sich nie, GameData liegt in seinem Speicher) und eine Fußzeile bei
    `0x021259E0` ohne gültiges Team. Über SaveData→data gibt es kein Raten wie bei Platin.
  - **Kampf:** `BattleSetup` (Heap `0x022471F0`, nur während des Kampfs, danach sofort überschrieben – anders als
    Platins Rest): +0 Kampfart, +4 Stil, +0x12 Zone, **+0x24 party\*[4]** (0 Spieler, 1 Gegner – Kopien vom
    Kampfbeginn, bekommen am Ende das Ergebnis), +0x34 PlayerInfo\*[4], **+0x70 GameData\*** (Erkennung), +0x98 Orden,
    +0x9C Flags (`BATTLE_SETUP_FLAG_*`: Angeln, Legendär, Wanderer, dunkles Gras …), +0xA8 Ergebnis, +0xAC gefangener
    Platz (6 = keiner). Wildes Pokémon hat wie bei Platin die TID/SID des Spielers.
    Das Kampfsystem legt eigene Team-Kopien an (Kapazität 6, gleiches Format; eine wird beim Auswechseln umsortiert
    und bekommt dann KP) – **die KP darin laufen nicht live**. **Live-KP stehen in den `BattleMon`s** (0x1F8 Byte,
    Abstand 0x224, zwei Sätze – Server + Client, immer gleich): +0 `PartyPkm*` (zeigt auf das Pokémon in einer der
    Kampf-Kopien → Schlüssel), +8 EP, +0xC Art, +0xE KP max, **+0x10 KP**, +0x18 Level, +0x19 monId. Gesehen:
    Cresselia 64 → 63 nach dem Treffer, Pantimos 0/37 beim K.O. Nach dem Kampf zeigen Reste auf verschwundene
    Kopien → nur gelten lassen, wenn `PartyPkm*` auf ein gültiges Pokémon gleicher Art zeigt (besser: nur solange ein
    BattleSetup da ist). Status im Kampf steckt in `conditions[]` (noch nicht ausgewertet).
  - Nach dem Kampf übernimmt der Spielstand das Ergebnis (Pantimos 0/37) → Tod wie bei Platin aus dem Spielstand.
  - **Kampfausgang (Mitschnitt 15.12.2026, `fixtures/auto-kampf-*`):** `BattleSetup.result` (+0xA8, Decomp
    `BATTLE_RESULT_*`: 0 Niederlage, 1 Sieg, 2 Remis, 3 Flucht, 4 Gegner flieht, 5 Fang) steht **schon im Kampf
    auf 1** und bleibt bei einem Sieg 1 (dann Gegner-KP 0 in den BattleMons). Fang → 5 ≈ 7 s vor dem Ende (Pokédex,
    Spitzname; `capturedSlot` +0xAC = 0), Flucht → 3 ≈ 1 s vorher, danach ist das Setup weg. Der Fang steht im
    selben Lesevorgang im Spielstand-Team, in dem das Setup verschwindet. Trainerkampf = Art 1; nach dem Sieg über
    einen normalen Trainer (Kramurx, Route 20) wird **Flag 0x6A0** gesetzt (Trainer-Flags – für die Story-Marker).

## 9. Erkennungslogik (tracker)

Vorlage im Hub: `LiveTest/live-diff.js` (aus Commit `41aeb58`, siehe 13) – vergleicht zwei Snapshots und erzeugt genau diese Events,
mit Tests (`tests/live-diff.test.cjs`, ebenfalls dort).

**Finden (`locator`) – so gebaut (3b), anders als ursprünglich geplant, weil der Spielstand 1:1 im RAM liegt (8.3):**
1. Bei **jedem** Lesen (alle 15 Frames, ≈ 1–2 ms) alle Team-Strukturen suchen: „Kapazität 6, Anzahl 1–6“ an 4-Byte-Stellen,
   dahinter gültige Team-Pokémon (Platz 1 oder 2 als Vorfilter, Plausibilität 8.1, Zwischenstände lesbar).
2. **Spielstand-Kopie** = Team-Struktur, vor der ein Trainer steht, dem eines der Pokémon gehört, mit plausibler Spielzeit.
   Boxen/Pension liegen dann an festen Abständen dahinter (8.2) – kein „Stimmen“ wie im Hub nötig.
3. **Live** = Kopie, deren Spielzeit sich zuletzt bewegt hat (Gleichstand: höhere Spielzeit, dann bisherige). Ist die
   Live-Kopie nur kurz ungültig, nicht auf eine ältere wechseln.
4. **Team zusammensetzen:** je Pokémon-Schlüssel die zuletzt geänderte Kopie (im Kampf die Kampf-Kopie); neu Gesehenes zählt
   nur beim Spielstand sofort, sonst erst bei Änderung (liegengebliebene Kopien gewinnen nie).
5. Ein neuer Stand gilt erst, wenn er **zweimal gleich** gelesen wurde (ungültige Lesevorgänge dazwischen zählen nicht).
6. Der Run (`run_state`) zählt nur, wenn die Spielzeit der gewählten Kopie läuft – nie der Ladepuffer auf dem Titelbild.

**Events (Vergleich alter ↔ neuer Snapshot, Schlüssel = `PID-TID-SID`)**
| Event | Erkennung |
|---|---|
| Fang | neuer Schlüssel irgendwo (Team, Box, Pension), kein Ei, eigene TID/SID → Ort = Fangort, plus Fanglevel, Ball, Datum |
| Geschenk/Tausch | neuer Schlüssel mit fremder TID/SID oder bekannter Geschenk-Ort → als solches markieren, nicht als Fang |
| Ei erhalten / geschlüpft | Ei-Bit gesetzt / Ei-Bit verschwindet beim selben Schlüssel |
| **Tod** | Team-Pokémon: KP > 0 → **KP = 0**. In `run_state` speichern; ab dann immer tot |
| Entwicklung | gleicher Schlüssel, andere Spezies |
| Freigelassen/weg | Schlüssel überall verschwunden (Team, Boxen, Pension) **≥ 30 s Spielzeit** (PC-Cursor!) → „verschwunden“ (Tote: „war tot“) |
| Level-Cap | Team-Pokémon > Cap des nächsten Pflichtkampfs (Eintrag Nr. „Anzahl Orden“) → Level an der Kachel orange „▲“ |

- Beim **ersten Start** eines Runs nichts als „Fang“ melden, sondern den Ist-Stand übernehmen (Grundstand). Starter über 8.1 erkannt. ✓
- Jedes Ereignis als Zeile in `events.jsonl` protokolliert (`%APPDATA%\PokeHubEmu\runs\`). ✓
- **K.O. = sofort tot, von Hand zurücknehmbar** (Nico, 03.12.2026). Die App erzwingt keine Regeln (nur Gentlemen's Agreement). ✓

---

## 10. Soul Link & Sync

**Seit 02.12.2026 (4.1):** Duo läuft **nativ in beiden Apps** – Nicos Wunsch ist eine Live-Session direkt zwischen Windows- und
Android-App. Paarbildung als C++-Port (`soul_link`), Sync über einen eigenen Client gegen das vorhandene Supabase-Backend (unten).

**Paarbildung** – Logik von Hub `SaveViewer/soul-link.js` (dort mit Tests in `tests/soul-link.test.cjs`):
- Gleicher Begegnungsort auf beiden Seiten = Paar.
- Genau ein Fang pro Seite → Paar „sicher“. Mehrere → nach Fangdatum, dann Fanglevel sortiert verknüpfen → „zu prüfen“.
- Getauschte Pokémon nie automatisch.
- Manuelle Korrekturen („Pins“) pro Schlüssel: `pins[key] = partnerKey` (beide Richtungen), `null` = bewusst ohne Partner, `'x'` = ignoriert.
- „Fixes“: Regelverstoß festlegen, ohne im Spiel umzuräumen; gilt nur, solange beide Status unverändert sind.
- Stirbt einer, ist der Partner laut Soul-Link-Regel auch dran. **Tod = Tod (Nico, 08.12.2026):** kein Bestätigen,
  nichts „zu klären“ – das Paar ist sofort tot (Friedhof), und jede App trägt den Tod ihres Pokémon automatisch in
  ihren Run ein („Soul Link (Partner gestorben)“). Nimmt der Partner seinen Tod zurück, lebt es automatisch wieder;
  nimmt man einen Soul-Link-Tod selbst von Hand zurück, bleibt das so (Gentlemen's Agreement). So gebaut: Archiv C, 7d2.
- **„Automatisch“ heißt wirklich automatisch (Nico, 08.12.2026):** Zurückstellen gibt auch das gesperrte Gegenstück
  am gleichen Ort frei (Hub verlangt das auf beiden Seiten).
- **Tod im Duo (Nico, 08.12.2026):** Tod zurücknehmen und als tot markieren geht direkt in der Paar-Schublade.
  Zurücknehmen gilt für **beide** Pokémon des Paars (das des Partners per Auftrag an seine App).
- **Hinweis am Pokémon (Nico, 08.12.2026):** Team-Pokémon ohne Partner bzw. mit Partner nicht im Team bekommen auf der
  Kachel einen orangen Rand + Schildchen – sonst übersieht man es ohne die Paare-Ansicht und spielt einfach weiter.
- **Shiny-Link (Nico, 07.12.2026):** Ein Shiny darf frei mit jedem Pokémon gelinkt werden (nicht an den Fangort
  gebunden), aber sobald der Link steht, ist er fest – Korrektur danach nicht mehr erlauben.
  **Zweiter Partner (Nico, 08.12.2026):** Der Shiny-Link nimmt dem Ziel seinen bisherigen Partner **nicht** weg –
  das Ziel hat dann zwei Partner (Groudon ═ Bisaflor bleibt, dazu Turtok✦ ═ Bisaflor). **Tod als Kette:** jedes Paar
  teilt immer sein Schicksal (Turtok✦ stirbt → Bisaflor → Groudon, und umgekehrt). **Team:** Ist das Ziel im Team,
  muss **genau einer** seiner Partner im Team sein – Groudon ODER Turtok✦, **nie beide** (Nico, 08.12.2026: „NUR
  EINES der Linkpartner bei Shinys“). Keiner drin → Warnung „Partner nicht im Team“, beide drin → Warnung „nur einer
  darf ins Team“. Umgekehrt: Groudon oder Turtok✦ im Team → Bisaflor muss ins Team. Weitere Regeln zu
  Begegnungen/Dupes: 10.1.
- **Verschwunden ≠ Verlust (Nico, 04.12.2026):** Verschwindet bei gekoppelten Spielern ein Pokémon (freigelassen), heißt das
  fast immer: **Der Link kam nicht zustande** – einer hatte auf der Route schon gefangen, der Partner nicht, und das
  überzählige Pokémon wird wieder freigelassen. Oder **Doppelte**: z. B. belebt der Freund dreimal dasselbe Fossil
  (Bergbaumuseum) und lässt die Doppelten frei. → Ein verschwundenes Pokémon nie als Partner-Tod/Regelbruch werten, sondern
  als „kein Link“: Paar auflösen bzw. gar nicht bilden, Partner bleibt frei. Bei der Paarbildung (gleicher Ort, mehrere
  Fänge) verschwundene Kandidaten aussortieren. In Phase 7 einplanen und mit Nico abstimmen.

**Sync** – Backend existiert schon: Supabase-Projekt des Hubs (`Pokemon-Hub/supabase/duo-setup.sql`, URL in `Duo/main.js`):
- Tabellen `duo_sessions` (Code, `state` jsonb, `rev`) und `duo_members` (anonyme Nutzer, Platz 1/2), Row Level Security.
- Schreiben nur über RPCs: `duo_create_session`, `duo_join_session`, `duo_save_state(p_session, p_state, p_rev)` (speichert nur, wenn
  `rev` passt – sonst kommt der aktuelle Stand zum Zusammenführen zurück), `duo_touch`, `duo_leave_session`.
- Format des geteilten Stands und Zusammenführen: `Duo/shared-state.js` (`cleanSharedState`, `mergeSharedState`) – Felder u. a.
  `team1/2`, `box1/2`, `graves1/2`, `linkedTeam/Box`, `routeMarks`, `game`, `wild1/2`.
- **Entschieden (Nico, 07.12.2026): eigenes Format, Duo-Seite in beiden Apps (erst Android, dann Windows), Hub bleibt
  unverändert. KP laufen auch im Kampf live mit.** Begründung aus der Recherche (07.12.):
  - Web-Duo ist eine **Tafel**: je Spieler 6 Team- + 30 Box-Plätze mit `{id, name (PokeAPI), sprite, germanName, types,
    route}`, Paar = **gleicher Platz** (`linkedTeam`/`linkedBox` = Platz-Nummern). Keine Schlüssel, kein Level/KP/Status.
    Die echte Paarbildung macht der SaveViewer (`soul-link.js`) und schiebt das Ergebnis per „In Duo übernehmen“
    (localStorage `duo-import`, Namen nach Platz) rüber.
  - `cleanSharedState`/`mergeSharedState` lassen **nur bekannte Felder** durch → schreibt die Website in eine Session,
    sind fremde Felder weg. App-Sessions daher **nie** mit der Website teilen (Stand mit `app: "pokehub-emu"`
    kennzeichnen, Website-Sessions beim Beitreten ablehnen).
  - Datenbank passt ohne Änderung: RPCs nehmen beliebiges jsonb-Objekt ≤ 300 000 Byte, Code (6 Zeichen 0–9/A–Z) vergibt
    der Server, Platz 1/2 atomar, Übernahme eines Platzes nach 2 min ohne Lebenszeichen (`p_takeover`), max. 10
    Fehlversuche/h, Sessions verfallen nach 180 Tagen ohne Änderung. Lesen per REST `duo_sessions?id=eq.…&select=state,rev`
    (RLS: nur Mitglieder). Realtime: `duo_sessions` ist in der Publikation `supabase_realtime`.
  - Web-Client (`Duo/main.js` Z. ~900–1270, Vorlage für den Ablauf): anonyme Anmeldung (`signInAnonymously`),
    Kanal `duo-sync-<id>` mit `postgres_changes` (UPDATE, Filter `id=eq.<id>`) + Presence (`track({slot})`),
    eigenes Echo über `state.lastWriter` ausfiltern, `rev` merken, Schreiben 400 ms entprellt, bei Konflikt
    zusammenführen und neu schreiben, `duo_touch` alle 45 s, nach Wiederverbinden erst neu laden, dann schreiben.
  - Supabase-URL + `anon`-Key stehen öffentlich in `Duo/main.js` Z. 4–5 (darf ins Repo, Regel 6).
- Clients: anonyme Anmeldung, REST/RPC + Realtime-WebSocket (Phoenix-Protokoll). Desktop braucht dafür **Qt WebSockets**
  (`mingw-w64-ucrt-x86_64-qt6-websockets`, Stand 07.12. **nicht** installiert), Android OkHttp (hat WebSocket).
  Netzwerk nie im Emu-Thread. Bauplan Phase 7: Abschnitt 15.
- **So gebaut (7b, `core/duo_client`):** Plattform führt nur `takeRequests()` aus (HTTP, WebSocket öffnen/senden/
  schließen) und meldet `httpDone`/`ws…`/`tick(Unix-ms)` zurück. Auth `POST /auth/v1/signup` (`{"data":{}}`),
  Auffrischen `POST /auth/v1/token?grant_type=refresh_token` 5 min vor Ablauf (Refresh-Token rotiert → sofort in die
  Datei); RPCs per PostgREST `POST /rest/v1/rpc/<name>` (Fehler = 400 mit `message` = SQL-`raise`, abgelaufen = 401),
  Laden `GET /rest/v1/duo_sessions?id=eq.<id>&select=state,rev`. Realtime `wss://…/realtime/v1/websocket?apikey=…&vsn=1.0.0`
  (JSON-Objekte `{topic, event, payload, ref, join_ref}`), Kanal `realtime:pokehub-duo-<id>` (eigener Name, nicht der
  der Website), `phx_join` mit `config` (broadcast self:false, presence key = Geräte-Kennung, postgres_changes UPDATE)
  + `access_token`, Heartbeat `phoenix`/`heartbeat` alle 25 s (keine Antwort bis zum nächsten → neu verbinden),
  neues Token → Event `access_token`. Broadcast `live` = `{slot, battle, party: [{key, hp, maxHp, status, lv}]}`.
  Speichern: echte Änderung der eigenen Seite nach 2 s, nur KP/Status spätestens nach 30 s, Spielzeit allein nie,
  Pins nach 0,4 s. Neue Kennung (Refresh-Token weg) → erst nach 2½ min mit `p_takeover` den eigenen alten Platz holen.
- **Mehrere Spiele (S2/W2 Phase 8 Teil 3):** Paare nur, wenn beide dasselbe Spiel spielen (`duo::sameGame` über
  `Side::game`, S2 und W2 = „b2w2“) – sonst keine Paare, kein Soul-Link-Tod, Hinweis auf der Duo-Seite. Arten bis 649.
- **Supabase/Cloudflare antwortet zeitweise mit 526** (Invalid SSL certificate) – am 07.12. zweimal hintereinander
  beim Anmelden, curl/Node kurz danach ok. Client behandelt 5xx wie „kein Netz“; Erstellen/Beitreten versucht es
  2× still nach 1,5 s, sonst Fehler „offline“.

### 10.1 Begegnungen & gesperrte Familien – Regeln von Nico und Freund (07.12.2026)
Für „Erstbegegnung automatisch“ (Phase 8). Die App **zeigt an, erzwingt nichts** (Gentlemen's Agreement, 15 „Geklärt“).
- **Begegnung = nur die erste pro Route.** Nicht jedes wilde Pokémon ist eine Begegnung – man muss ja durchs Gras, um
  weiterzukommen. Spätere Wildkämpfe auf einer Route sind egal.
- **Erstbegegnung verpasst** (nicht gefangen: geflohen, besiegt, weggelaufen) → **die ganze Entwicklungsreihe ist
  gesperrt**, für immer (auch 20 Stunden und 200 Routen später).
- **Gefangen sperrt auch** die ganze Entwicklungsreihe (Dupes-Klausel).
- **Gilt im Soul Link für beide:** Hat Nico Schiggy gefangen, darf der Freund kein Turtok fangen (und umgekehrt).
- **GILT – mit dem Freund geklärt (Nico, 07.12.2026; ersetzt Variante A/B und die Evoli- und
  Geschlechts-Ausnahmen darunter – die Ausnahme für Statics/Geschenke/Eier/Honigbäume gilt weiter):**
  - **Verzweigte Familien** (Trasla, Schneppke, Burmy, Myrapla, Duflor, Quapsel, Flegmon, Nincada, Rabauz, Perlu):
    Stirbt der Stamm **oder flieht er bei der Erstbegegnung** (Trasla/Kirlia), sind Stamm + Zwischenstufen weg. Von den
    Endzweigen darf man danach noch **genau einen** fangen – **wer zuerst kommt, mahlt zuerst** (wildes Guardevoir
    gefangen → Galagladi gesperrt, und umgekehrt). Kein fester Hauptzweig.
  - Hat man Trasla, **entwickelt es sich und stirbt dann → die ganze Familie ist weg**.
  - **Evoli:** Fang einer Entwicklung (Flamara) sperrt nur diese. **Stirbt Evoli (oder flieht), dreht die App ein
    Glücksrad** unter den **noch offenen** Evoli-Entwicklungen → die gezogene ist gesperrt (Nico: „bau ein Glücksrad
    ein :D“). Im Duo müssen beide dasselbe Ergebnis sehen (Phase 7).
  - Bestätigt (Nico, 07.12.): Trasla gefangen und lebt → wildes Galagladi/Guardevoir = **Dupe** (gesperrt). Evoli
    darf man wieder fangen, solange eine Entwicklung offen ist. Entwickeltes Evoli (z. B. Aquana) stirbt → **nur
    Aquana** weg. **Rabauz** (3 Endstufen): nach Tod/Flucht des Stamms bleiben **zwei** offen (allgemein: eine Endstufe
    fällt weg, die übrigen nach „wer zuerst kommt“).
  - **Falsch entwickelt** (Nico, 07.12.): Entwickelt sich ein Pokémon in eine gesperrte Art (Dupe, z. B. Rabauz
    → schon benutztes Kapoera), **stirbt es – und der Soul-Link-Partner auch**. **Entschieden (Nico, 13.12.2026):
    direkt als tot markieren**, von Hand zurücknehmbar wie ein K.O. Gebaut: `wrongEvolution` (`core/encounters`) –
    gerechnet ohne das Pokémon selbst; ist die alte Art aus **demselben Grund** gesperrt (Ei/Geschenk aus toter
    Familie), zählt es nicht. `RunTracker::update(…, data)` → Eintrag „death“ `from` 3, `RunMon::wrongEvo` = Grund, `wrongEvoText` = Satz zum
    Nachlesen (woraus, wozu, welches Pokémon sperrt – Nico: „20 Stunden später weiß ich doch nicht mehr, was los war“).
  - **Familien aus den Originaldaten** (nicht aus der ROM): Nico und Freund spielen **verschiedene Seeds/Randomizer**,
    aber Entwicklungen sind bei beiden nicht randomisiert. Geprüft an Nicos Random-ROM (Scratch-Programm `evodiff`,
    07.12.): Bei allen 33 geänderten Pokémon ist nur die **Methode** anders (Tausch → Level 37/Item, Level gesenkt auf
    30/40 – „Entwicklungen erleichtern“), die **Ziele sind gleich** → beide Spieler haben dieselben Familien.
- **Ausnahme: Statics, Geschenke, Eier, Honigbäume usw. sind beim Erhalten von allen Regeln ausgenommen** – darf man immer
  fangen/annehmen, auch aus gesperrten Familien, und sie sperren beim Erhalten nichts. **Stirbt so ein Pokémon,
  ist die Reihe trotzdem weg** (gesperrt) – die Ausnahme gilt nur für den Erhalt.
- **Reroll (Dupes-Klausel):** Ist die Erstbegegnung auf einer neuen Route eine gesperrte Familie, zählt sie nicht –
  die nächste Begegnung dort zählt.
- ~~Familien aus den ROM-Daten bilden~~ → überholt: Familien aus den **Originaldaten** (siehe „GILT“ oben). Zweige
  trotzdem aus den Daten erkennen (`evolutions` je Art), nicht von Hand auflisten.
- **Overlay subtil** (Nico zur Skizze vom 07.12.: „geile Idee, aber etwas subtiler“): Kein Aufpoppen bei jedem
  Wildkampf. Skizze (grüne Leiste „Erstbegegnung · zählt“, rote Leiste + 3-s-Karte „gesperrt“) war zu laut.
  Vorschlag für später: nur bei der Erstbegegnung einer neuen Route etwas zeigen (zählt / zählt nicht, weil gesperrt).
- **Doppelkämpfe** (zwei Wilde, z. B. mit Begleiter im Gras): zählen nicht – „machen wir, sobald wir alleine
  herkommen können“. Die Erstbegegnung dieser Route ist dann die erste Einzel-Begegnung später.
- **Shiny als erste Begegnung (Nico, 10.12.2026):** zählt als Erstbegegnung der Route – „Pech und Glück
  zugleich“, der Partner steht dann direkt fest (Shiny-Link). Gilt auch aus gesperrter Familie; danach normaler
  Fang (Dupe). **Großmoor** = ein Ort, nur die erste Begegnung zählt. **Verpasste Endstufe** einer verzweigten
  Familie → allgemeine Regel, ganze Reihe weg (Ausnahme nur für den Stamm). **Rotom/Kryppuk** (kein Static-Bit im
  Spiel) zählen wie normale Wildkämpfe – passt so.
- **S2/W2 (Nico, 15.12.2026):** Phänomene (rauschendes Gras, Staubwolken, Wasserblasen, Flugschatten) **zählen
  ganz normal** als Erstbegegnung. **Verborgene Lichtungen = frei wie Statics** (im Spiel ein gemeinsamer Ort,
  Zone 518 `hidden_grotto`). Ortsliste in Story-Reihenfolge baue ich selbst im Generator (Hub-Liste veraltet, Hub
  bleibt unverändert). Doppelkämpfe im dunklen Gras zählen nicht (allgemeine Regel unten).
- **Shinys darf man immer fangen.** Im Soul Link darf ein Shiny **frei mit jedem Pokémon gelinkt** werden – aber
  **sobald der Link steht, nicht mehr ändern** → braucht in Phase 7 eine eigene Funktion (Partner frei wählen, dann
  festgeschrieben; Pins in 10 dafür sperren).
- **Pokéradar** (und Ketten) benutzen sie nicht → ignorieren.
- Alles mit Nico geklärt am 07.12.2026. Technisch beim Bauen noch zu lösen: Static/Geschenk/Ei/Honigbaum von einer
  normalen Erstbegegnung unterscheiden (Begegnungsart 0x85 / Fangort im PK4, Kampfart im RAM) und Doppelkampf erkennen
  (zwei Gegner in der Kampf-Kopie).
- Technisch nötig: Map-ID im RAM (8.3, **gefunden 10.12.**), Wild- vs. Trainerkampf im RAM (8.3, **gefunden 10.12.**:
  `FieldBattleDTO.battleType`), Gegner-Team im Kampf (gefunden, 14).

---

## 11. Zaubertricks (Werkzeuge & Vorgehen)

1. **Fixtures statt Rätselraten.** Nico legt an markanten Stellen Savestates an und benennt sie sprechend:
   `vor-fang-route202`, `nach-fang-route202`, `team-voll-fang-in-box`, `pokemon-0kp-im-kampf`, `nach-kampf-0kp`, `nach-pokecenter`,
   `entwicklung`, `pension`, `ei-schluepft`. Die liegen in `fixtures/` (in `.gitignore`!).
2. **Dev-Menü im Desktop-Fork** (Menü „PokéHub → Entwickler“; ✓ = gebaut):
   - ✓ „RAM-Dump speichern“ → fragt nur nach einem Namen → `fixtures/<name>.bin` (4 MB Main-RAM). ✓ „Log anzeigen“.
   - ✓ „Live-Spielstand…“ (`PokeHubLiveDialog`): Adresse, Kopien, Trainer, Team mit KP/„(Kampf)“, Pension, Boxen, Lesedauer.
   - ✓ „Mitschnitt (Kämpfe, Story)“ (`core/recorder`, 15.12.2026, bisher nur S2/W2): Nico spielt einfach, Log +
     Auto-Dumps zeigen Kampf-Struktur, Fang im Spielstand und Flag-/Variablen-Änderungen. Jeder Start aus.
   - Noch nicht gebaut: „RAM-Snapshot A/B + Diff“ wie Cheat Engine (geänderte u8/u16/u32, Filter gleich/geändert/gestiegen/
     gefallen/= Wert) – für die Map-ID (Phase 8): Snapshot auf Route 201 → nach Route 202 laufen → „geändert“ → zurück → „gleich wie A“.
3. **Unit-Tests ohne Emulator:** ✓ in `nuzlocke_check` (eigene kleine `expect`-Prüfungen, kein Framework): `locator-test`,
   `battle-test`, `tracker-test`, `run-test` (mit `fixtures/` zusätzlich Nicos Dumps). Tests laufen auf Nicos PC; Dumps nie committen.
   Netz-Protokolle genauso: `duoclient-test` spielt den Duo-Client gegen einen in C++ nachgebauten Supabase-Server
   durch (`tools/duo_client_test.cpp`); echt gegen Supabase über `duo-pipe` + `tools/pokehub/duo-partner.mjs`.
4a. **Gen 5 gegen PKHeX prüfen** (Hub kann kein Gen 5): `tools/pokehub/pkhex-dump` (C#, NuGet PKHeX.Core, .NET 10 als
   Ordner `C:\dev\pokehub\cache\dotnet`, keine Installation) + `check-save5.mjs`, auch mit Zufalls-Spielständen
   (README dort). Muster für alles Gen-5-Spielstand-Lesen (RAM-Stand in Phase 4/5 genauso prüfen).
4. **Hub-Logik mit Node gegenprüfen:** `pt-save.js` lässt sich direkt in Node laden (UMD). Für jedes C++-Feld einmal denselben Dump/
   dieselbe `.sav` mit Node und mit C++ decodieren und vergleichen.
5. **Datentabellen generieren:** ✓ `tools/pokehub/gen-data-pt.mjs` → `src/nuzlocke/data/pt-original.json` (Quellen und Aufruf in
   `tools/pokehub/README.md`). C++ und später Kotlin lesen dieselbe Datei. Nie Tabellen von Hand abtippen. Enthält seit 3a auch
   die Gen-4-Zeichentabelle (`chars`) und die Fang-/Ei-Ortsnamen (`metLocations`, Bereiche 0/2000/3000) aus Hub `data-pt.js`.
6. **Eingebaute melonDS-Werkzeuge:** Menü „RAM search“ (`RAMInfoDialog`) für schnelle Wertsuchen; GDB-Stub (`ENABLE_GDBSTUB`,
   Ports in der Konfiguration unter `Gdb`) für Haltepunkte im Spielcode – nur falls RAM-Diff nicht reicht.
7. **Headless-Runner (optional, später):** Kern ohne Oberfläche bauen (`-DBUILD_QT_SDL=OFF`, Bibliothek `core`), ROM + Savestate laden,
   N Frames laufen lassen, RAM dumpen. Achtung: Der Kern verlangt eine Implementierung von `src/Platform.h`; Vorlage:
   `src/frontend/qt_sdl/Platform.cpp`. Erst angehen, wenn manuelle Dumps zum Engpass werden.
8. **Bei großen Schritten erst planen:** Plan-Modus nutzen, Plan zeigen, dann umsetzen. Im großen melonDS-Code gezielt suchen (grep)
   statt ganze Dateien zu lesen.
9. **Nicht kaputtoptimieren:** Lesen alle 30 Frames + Hash reicht völlig. Performance erst messen, dann optimieren.
10. **Test-ROM mit mehr Shinys (Idee, nicht gebaut – Nico 11.12.2026 nur aus Interesse):** Shiny steht nirgends, das
    Spiel rechnet `(TID^SID^PIDhi^PIDlo) < 8`. Die Grenze hochsetzen bringt nichts (nur Anzeige, App/normale ROM sagen
    „nicht shiny“). Richtig: wilde Pokémon mit echter Shiny-PID erzeugen wie der Pokéradar – pret
    `Pokemon_FindShinyPersonality` (`src/pokemon.c`), Aufrufer `src/overlay006/wild_encounters.c`. pret = US-ROM →
    Stelle in der deutschen ROM per Bytemuster suchen, Overlay evtl. entpacken. Als Patch-Skript in `tools/` auf eine
    Kopie (`testspiel/…-shiny.nds`), nie ROM ins Repo, nur mit Test-Spielständen (Shiny-Links im Duo sind fest).
    Bauen, wenn ein Test echte Shinys im Spiel braucht.

---

## 12. Stolperfallen

- Savestates sind an die melonDS-Version gebunden. Nach Upstream-Merges können alte Fixtures unbrauchbar werden → Dumps (`.bin`) sind robuster.
- Das Spiel hat mehrere Kopien des Teams im RAM (siehe 8.3) – nicht die erstbeste nehmen.
- Im Kampf ist das Spielstand-Team veraltet (8.3) – die aktuellen KP stehen in der Kampf-Kopie; der Locator mischt sie ein.
- Ladepuffer auf dem Titelbild sind teils überschrieben **und können ältere Boxen haben** (Box-Block steht evtl. in der anderen
  Hälfte der Datei, 14) → nie als Grundstand für einen Run nehmen. Der Run bekommt nur `Locator::runSave()` (Stand der gewählten
  Kopie, Spielzeit läuft) – nie `save()`, darin steckt nach einem Kopie-Wechsel bis „zweimal gleich“ noch der alte Stand.
- Testspiel und Nicos echter Run haben **denselben Trainer** → dieselbe Run-Datei. Nach Tests mit dem Testspiel die Run-Datei
  in `%APPDATA%\PokeHubEmu\runs\` wegräumen (mit Nico absprechen); eigene Probeläufe mit umgeleitetem `APPDATA` starten.
- Pokémon-Center heilt → KP wieder > 0. Tod nie aus dem aktuellen RAM ableiten, sondern aus `run_state`.
- Entwicklung ändert die Spezies, nicht den Schlüssel. Spitznamenänderung ebenso.
- Leere Box-Plätze sind komplett 0 – vor dem Entschlüsseln prüfen, sonst Unsinn.
- MSYS2-Build: In der normalen Windows-Eingabeaufforderung fehlen die DLLs → aus UCRT64 starten (Abschnitt 6).
- Android: Updates nur mit **gleicher `applicationId` und gleichem Keystore** installierbar.
- GitHub Actions im Fork erst aktivieren, sonst passiert bei Pushes nichts.
- Kein `--force`-Push auf `master`, ohne Nico zu fragen.
- `PauseLostFocus` (melonDS-Option): pausiert das Spiel, wenn das Hauptfenster den Fokus verliert → darf bei PokéHub-Seiten nie greifen (4.1).
- Tests nur mit Kopien in `C:\dev\pokehub\testspiel\` – melonDS schreibt die `.sav` neben die ROM.
- **`nuzlocke_check.exe` braucht die MSYS2-DLLs** (`libstdc++-6.dll` …, `C:\msys64\ucrt64\bin`). Aus Git Bash
  findet es sie, aus Nicos PowerShell nicht → bricht stumm mit `0xC0000135` ab (07.12. beim Test 7b passiert).
  `duo-partner.mjs` ergänzt den Ordner selbst; andere Aufrufe aus PowerShell: PATH ergänzen oder Git Bash nehmen.
- **Mutex in `duo::Host` (früher `g_duoMutex` auf Android) ist nicht rekursiv:** Methoden, die sie selbst sperren
  (`soulLinkTick`, `page` …), nie aus einem Block heraus aufrufen, der sie schon hält – sonst hängt der Duo-Thread, und
  die Oberfläche (pollt die Revision) friert ein → ANR „isn't responding“ (08.12.2026 auf Android passiert).
- **Duo-Tests unter Windows nie mit dem normalen Starter:** Testspiel = gleicher Trainer wie Nicos echter Run → ein
  Soul-Link-Tod vom Testpartner landet sonst in `%APPDATA%\PokeHubEmu\runs`, die Test-Session in dessen `duo.json`.
  Nico testet mit `scripts\start-pokehub-test.cmd` (APPDATA = `melonDS\local\appdata`), ich mit `SHOT_APPDATA=…`.
- **Kern muss auch mit clang (NDK) bauen:** clang lehnt z. B. `int` → `double` in `{…}`-Listen ab, GCC nicht. Vor dem
  Sync schnell prüfen (≈ 1 min, ohne Gradle): `for f in src/nuzlocke/core/*.cpp; do $NDK/bin/clang++.exe
  --target=x86_64-none-linux-android24 --sysroot=$NDK/sysroot -std=c++17 -fsyntax-only -Isrc -DANDROID $f; done`
  mit `NDK=/c/Users/Cziec/AppData/Local/Android/Sdk/ndk/28.0.13004108/toolchains/llvm/prebuilt/windows-x86_64`.
- **Nach jeder Kern-Änderung** `scripts/sync-core-android.sh` (Desktop-Fork) laufen lassen und die Kopie im
  Android-Fork mitcommitten – nie dort von Hand ändern.
- **Keine QML-`Shortcut`s im PokéHub-Fenster:** Es ist transient zum Spielfenster → `QWindow::isActive()` ist true, sobald das
  Spielfenster aktiv ist → gleiche Taste wie im Spielfenster-Menü wird „mehrdeutig“ und löst nie aus (so passiert mit Strg+P).
  Tasten im PokéHub-Fenster per Event-Filter in `PokeHubPanel` abfangen.
- **Vor jedem Commit `git status` lesen, nie blind `git add -A`** (Android: einmal `common/bin/` der VS-Code-Java-
  Erweiterung mitcommittet). Upstream-Dateien mit CRLF (Android) nur mit dem Edit-Werkzeug ändern.
- **GitHub schaltet Workflows in Forks ab** („disabled … to reduce wasted compute“, 10.12.2026): Push ohne CI-Lauf →
  Actions-Tab des Forks ansehen (Nico schaltet wieder an), nicht weiter pushen. Status ohne `gh`:
  `curl -s https://api.github.com/repos/NicoCzieczor/melonDS-android/actions/runs?per_page=3`.
- `runToJson` speichert das Protokoll **nicht** (steht in `.events.jsonl`) – in Tests nicht `log.back()` nach dem Laden.
- Echte NUL-Bytes im Quelltext (einmal in `PokeHubJNI.cpp` – Git hielt die Datei für binär) nie per `sed` reparieren,
  sondern per Skript.
- Tasten per Skript testen (PowerShell `SendKeys`): vorher kurz Alt drücken (`keybd_event 0x12`), sonst verweigert Windows
  `SetForegroundWindow`. Nico vorher warnen, nicht dazwischenzuklicken.

---

## 13. Pokémon Hub als Referenz (`NicoCzieczor/Pokemon-Hub`, lokal `C:\Users\Cziec\Dateien\PokemonHub-PWA`)

Viel ist dort schon gelöst und mit Tests abgesichert (`node --test "tests/*.test.*"`). Bei Fragen zuerst dort nachsehen.

| Datei | Was drinsteckt |
|---|---|
| `SaveViewer/pt-save.js` | Platin-Save lesen, PK4 entschlüsseln, alle Felder, Blockwahl, CRC16 |
| `SaveViewer/hub-save.js` | Spiel-Einträge, `locName()`, Starter-Erkennung, `HubSave.parse` |
| `SaveViewer/data-pt.js` | generiert aus PKHeX/PokeAPI: Zeichentabelle, Namen DE/EN, Orte, Basiswerte, Typen |
| `SaveViewer/soul-link.js` | Soul-Link-Paarbildung, Pins, Fixes |
| `LiveTest/live-mem.js` ¹ | Team/Boxen im RAM per Scan finden, Kopien-Regel, Plausibilitätsprüfung, „zweimal gleich“ |
| `LiveTest/live-diff.js` ¹ | zwei Snapshots vergleichen → Events (Fang, Geschenk, Ei, Schlüpfen, Entwicklung, K.O., Heilung, Level, Umzug, weg, Orden) |
| `LiveTest/bridge/PokeHub-Live.cmd` ¹ | bisherige externe Lösung (ReadProcessMemory auf melonDS) – wird durch den eingebauten Weg ersetzt |
| `Duo/shared-state.js`, `Duo/main.js` | Duo-Sync-Format, Zusammenführen, Supabase-Client |
| `supabase/duo-setup.sql` | Tabellen, RLS, RPCs des Duo-Syncs |
| `Duo/level-caps.js` | Level-Caps pro Spiel (Eintrag `'platin'`) |
| `locations.js` | Routenlisten/Reihenfolge je Spiel (DE-Namen als Schlüssel) |
| `Rules/` | Nuzlocke-Regeln und Klauseln |
| `tests/` | `soul-link.test.cjs`, `savefile.test.cjs`, `shared-state.test.mjs`; `live-mem.test.cjs`, `live-diff.test.cjs` ¹ |

¹ **Am 02.12.2026 aus dem Hub gelöscht** (Live-Test entfernt). Im Commit `41aeb58` noch vollständig vorhanden – lesen mit
`git -C C:/Users/Cziec/Dateien/PokemonHub-PWA show 41aeb58:LiveTest/live-mem.js` (bzw. `…:LiveTest/live-diff.js`, `…:tests/live-mem.test.cjs`).
Nicht in den Hub zurückholen; bei Bedarf als Vorlage nach `C:\dev\pokehub` kopieren.

Den Hub **nicht verändern**, außer Nico will es ausdrücklich.

**Vorlagen für die Seiten (4.1):** `PokemonInfo/` (Pokédex), `Typrechner/`, `Catchrate/`, `DamageCalc/`, später `RunDashboard/`,
`SaveViewer/`, `Duo/`. Formeln und Daten dort übernehmen (und gegen den Hub gegenprüfen), Gestaltung an Qt/Compose anpassen.

---

## 14. Roadmap mit Abnahme

Neu geordnet am 02.12.2026 nach Nicos Entscheidungen (4.1): Seiten-Rahmen + Nachschlage-Seiten (brauchen kein RAM) vorgezogen,
dann Tracking, dann Live-Seiten, dann Android, dann Duo live.

| Phase | Inhalt | Fertig, wenn … |
|---|---|---|
| **0 Emulator läuft** ✓ | Fork, Klon, MSYS2, unveränderter Build, `scripts/msys.sh`, `.gitignore` (erledigt 02.12.2026) | Nico startet sein selbst gebautes melonDS, Platin läuft mit (einer Kopie) seinem Spielstand |
| **1 Eigene App + Gerüst** ✓ | Name/Fenstertitel „PokéHub Emu“ (Konfig-Ort ist durch Portabel-Build schon getrennt, 15); `src/nuzlocke/` + CMake, Hook nach `RunFrame()`, Menü „PokéHub“ mit Dev-Untermenü: RAM-Dump + Diff, Log-Fenster | Titel „PokéHub Emu“, Dump-Datei hat 4 MB, Log zeigt „Modul aktiv“, Spiel läuft flüssig wie vorher |
| **2 Seiten-Rahmen + Nachschlagen (Windows)** ✓ | QML-Fenster neben dem Spiel, **Spiel läuft immer weiter** (4.1); Daten (eingebaut + aus der ROM, Schalter); Seiten **Pokédex, Typen, Fangrate, Schaden** (2a–2g, erledigt 02.12.2026) | Seite öffnen, wechseln, tippen → Spiel und Ton laufen ohne Ruckler weiter; Ergebnisse stimmen mit dem Hub überein |
| **3 Team & Boxen** ✓ | `pk4`, `locator`, Datentabellen, Unit-Tests auf Dumps, Hypothese 8.3 prüfen, Team-Seite (3a–3c, erledigt 03.12.2026; KP auch im Kampf) | Team korrekt (deutsche Namen, Level, KP); Änderungen erscheinen in ≤ 1 s |
| **4 Events** ✓ | `tracker`, `run_state`, `events.jsonl`, Fang/Tod/Entwicklung/Ei/Verschwunden; Tot-Markierung, Level-Cap, Seite „Verlauf“ | Fang auf Route X erscheint automatisch mit richtigem Ort; K.O. bleibt nach Pokémon-Center tot |
| **5 Live-Seiten (Windows)** ✓ (Run-Seite + Story-Marker 06.12.; Nachspiel gestrichen) | Run-Seite: nächster Kampf + Cap, Orden, Bilanz, 28 Story-Kämpfe als „Weg“, Friedhof (Nico 03./04.12.2026: **keine Routenliste** – ans Ende, Phase 8); Team/Boxen/Verlauf gibt es schon | Nico spielt eine Session nur mit der App, alles erscheint live |
| **6 Android** (geplant 06.12.2026, Plan `C:\Users\Cziec\.claude\plans\temporal-shimmying-piglet.md`) | **6a** ✓ Android Studio/SDK/NDK, Fork, unveränderter Build läuft im AVD · **6b** ✓ App-ID/Name, Keystore (Nico selbst), Secrets, CI auf `gitHubProdRelease` · **6c** ✓ Kern-Kopie + CMake + Hook + JNI, logcat zeigt Team · **6d** ✓ Seiten-Logik aus `PokeHubBridge.cpp` als JSON in den Kern (`core/hub_views`), Desktop unverändert · **6e** ✓ (getestet) PokéHub als Vollbild über dem Spiel + Pokéball-Knopf/Controller-Taste, Startseite · **6f** Nachschlage-Seiten (6f1 ✓ Typen, 6f2 ✓ Pokédex + Pokémon, 6f3 ✓ Fangrate + Schaden) · **6g** ✓ Live-Seiten (6g1 Team + Boxen, 6g2 Run + Verlauf, 6g3 Daten aus dem Spiel/ROM mit Schalter) · **6h** ✓ In-App-Update (0.6.1/0.6.2, 07.12.): Versionsvergleich repariert, Release = Version hochzählen, App aktualisiert sich selbst (7) · **6i** Abnahme beim Freund | APK aus GitHub Actions läuft beim Freund, Seiten + sein Team live |
| **7 Duo live** (Plan 07.12.2026, `C:\Users\Cziec\.claude\plans\glittery-sauteeing-candle.md`) | Live-Session zwischen beiden Apps über Supabase (10); Soul-Link-Paare, Partner-Tod. **7a** ✓ (07.12.) Kern `soul_link` (Port Hub) + `duo_state` (Seite, prüfen, zusammenführen) · **7b** ✓ (gebaut 07.12., echt gegen Supabase geprüft) Kern `duo_client` (Protokoll als Zustandsautomat ohne Netz: Auth, RPCs, Realtime mit Broadcast für KP) + Node-Testpartner · **7c** ✓ (07.12., getestet) Android Transport (OkHttp) + Duo-Seite Teil 1 (verbinden, beide Teams live) · **7d** ✓ (08.12., getestet) Android Paare, Warnungen, Partner wählen, Shiny (7d1 Anzeige, 7d2 Bedienen + Tod = Tod, 7d3 Shiny-Zusatzlink + Reiter Team/Box/Friedhof/Offen) · **7e** ✓ (08.12., getestet) Windows: Kern `duo_host`, `PokeHubDuo` (Qt WebSockets), `DuoPage.qml` mit allen Reitern + Schublade (7e1, 7e2) · **7f** Abnahme beide, Release 0.7.0 | Beide fangen auf Route 203 → Paar erscheint auf beiden Geräten; KP im Kampf ≤ 1 s beim Partner |
| **8 Komfort** (8a–8h ✓ 10.12., getestet, Release 0.8.0) | Erstbegegnung automatisch (Map-ID, Kampf) **+ gesperrte Familien nach Nicos Regeln (10.1), subtil im Overlay** (≈ 3–4 Schritte; Nico fand die Idee gut, 07.12.), **Routenliste mit Begegnungen + „Verpasst“** (Recherche fertig, s. 15 Phase 5), weitere Seiten (Boss-Planer, Karte, Regelwerk …), In-App-Update, Overlay | nach Bedarf |

**Forschungsnotizen** (RAM-Funde mit Spielversion/Methode): **Archiv E**. Neue Funde dort oben
eintragen, das Ergebnis kurz im Fachabschnitt (8.x).

---

## 15. Aktueller Stand (am Ende jeder Session aktualisieren)

### Kurz (Übergabe für die nächste Session)
- **Stand 15.12.2026 – Block „Story-Marker S2/W2“ fertig** (von Nico getestet, Desktop `033cd14b`, Android
  `0975f336`, kein Release – kommt mit dem nächsten größeren Android-Stand, S2/W2-Run startet erst nach ORAS):
  alle 9 Kämpfe ohne Orden/Flag über Skript-Variablen (8.5 „Story-Marker“), Violaceus Twindrake vor
  Finstertyp/Benson, Generator prüft die Schreibstellen. **Als Nächstes: ORAS** (Azahar, 3DS – Einschätzung und
  Fixture unter „Mehrere Spiele“ → „3DS / Azahar“; erst Plan mit Phasen machen und Nico zeigen).
- Block „Begegnungen S2/W2“ fertig, Release 0.9.1 (Android `7f8a08bd`, Details Archiv B). Windows-Live-Test der
  Begegnungen-Seite steht noch aus (Nico: „wird schon passen“). Werkzeug für die Forschung: Entwickler →
  „Mitschnitt (Kämpfe, Story)“ (11.2). S2/W2-Regeln: 10.1. Nicos Test-Run (`local/appdata`) hat 7 Begegnungen auf
  Route 20 (erste: Reshiram besiegt → verpasst).
  **Android:** ROM-Wechsel geht über „Exit“ = neue Activity = neuer `PokeHubController` → offene Seiten sind danach
  weg. Im AVD liegen `W2-Run.nds/.sav` in `Download/PokeHub`; AVD-Duo-Session K9THKC (Partner „Nico“).
  Duo: Paare nur im selben Spiel (10). Startbild Android: `gen-icon.mjs` (wie das Symbol).
- **Level-Caps = Höchstlevel im Spiel** (Nico 14.12.2026: „Der Hub nimmt Daten nicht direkt aus dem Spiel, nimm
  das, was tatsächlich im Spiel so ist“): Generator ersetzt Hub-Werte durch das Ass-Level aus pokebw2 und meldet es
  (Top Vier S2/W2 56 → 58). Hub bleibt unverändert. Platin: Hub = Spiel, nichts ersetzt.
- **Offen nebenbei:** 7f Duo-Abnahme mit dem Freund (beide Apps, echte Spielstände) und 6i Abnahme beim Freund –
  warten auf den Freund. Anleitungen für ihn als **Text zum Reinkopieren** (Messenger, `*fett*`), keine Webseite.
- **Git Android:** `C:\dev\pokehub\melonDS-android` (`origin` = `NicoCzieczor/melonDS-android`, `upstream` =
  rafaelvcaetano), `master` = `0975f336`. Letztes Release **0.9.1** (`7f8a08bd`, Begegnungen S2/W2). Ältere Hashes: `git log`.
  Jeder Push auf `master` baut die APK (≈ 13 min); neue `versionName` → neues Release (7). Config `core.safecrlf=false`.
- **Git Desktop:** `C:\dev\pokehub\melonDS` (`origin` = `NicoCzieczor/melonDS`, `upstream` = melonDS-emu), `master` =
  Notizen-Commit nach `033cd14b` (Story-Marker S2/W2). **Commit + Push ohne Rückfrage** (2, außer Zerstörerischem). Hub (`PokemonHub-PWA`) nie ändern.
- **Wichtig zum Testen:**
  - Testspiel und Nicos echter Platin-Run haben **denselben Trainer** (Nico, 13706/52857) → dieselbe Run-Datei. Nico
    testet mit `scripts\start-pokehub-test.cmd` (APPDATA = `local/appdata`), ich mit `SHOT_APPDATA=<scratchpad>`.
  - Auf dem Titelbild legt die App keinen Run an (Spielzeit steht) → Fotos mit `shot.sh` schreiben nie in Nicos Runs.
  - Run-Ordner: `APPDATA` fehlt, wenn aus MSYS2 gestartet → Fallback `%USERPROFILE%\AppData\Roaming`.
  - Live-Daten (Team, Verlauf, Kampf) kann nur Nico im Spiel testen (ich habe keinen Controller). Aussehen prüfe ich
    per Fotos mit Vorschau-Haken (`previewRun`/`previewLog`/`previewRunPage`, `SHOT_RUN`, `SHOT_DUO`) und Klicks
    (`SHOT_CLICKS`). Run-Seite mit Testspiel: `SHOT_ROM=../testspiel/…nds SHOT_DELAY=4500 scripts/shot.sh <png> run '{}'`
    (8-Orden-Fall per `'{"previewRunPage":{"next":22,"capLevel":53,"hasRun":true}}'`).

### Was es gibt (Überblick – Details je Phase: Archiv C)
- **melonDS-Stellen** (alle mit `// PokéHub`): `CMakeLists.txt` (`add_subdirectory(src/nuzlocke)`),
  `src/frontend/qt_sdl/CMakeLists.txt` (`include(…/desktop.cmake)` am Ende), `EmuThread.cpp` (`pokehub::onFrame` nach
  `RunFrame()`, Titel), `Window.cpp` (Titel, `pokehub::addMenu`), `Screen.cpp` (Startbild), `res/melon.rc.in` (.ico).
- **Kern** `src/nuzlocke/core/` – Tabelle in 4. Seiten-Logik nur in `hub_views` (beide Oberflächen sind reine
  Darstellung; Android ruft `views::call` per JNI). Daten generiert: `pt-original.json` (`gen-data-pt.mjs`),
  `b2w2-original.json` (`gen-data-b2w2.mjs`), Anleitung `tools/pokehub/README.md`.
- **Windows** `src/nuzlocke/desktop/`: `PokeHub` (Menü, Strg+P, Entwickler: RAM-Dump, Log, Live-Spielstand),
  `PokeHubPanel` (QML-Fenster 412 × 860 rechts neben dem Spiel, Tasten per Event-Filter, Foto-Modus), `PokeHubBridge`
  (QML-Singleton `Hub`: Kern-JSON → QVariant über `PokeHubJson`), `PokeHubData` (`originalData(datei, edition)`,
  `romData(emu, original)` Platin + S2/W2), `PokeHubNet` (Bild-Cache), `PokeHubDuo` (Qt WebSockets). QML-Seiten: Home, Team (+ Boxen,
  Schublade), Run, Verlauf, Begegnungen, Duo, Pokédex, Pokémon, Typen, Fangrate, Schaden. Runs in
  `%APPDATA%\PokeHubEmu\runs\<Name>-<TID>-<SID>.json` + `.events.jsonl` (andere Spiele mit Präfix, z. B. `b2w2-…`).
- **Android** (0.9.1): `app/src/main/cpp/pokehub/PokeHubAndroid.cpp` + `PokeHubJNI.cpp`, Kotlin
  `me.magnum.melonds.pokehub` (`PokeHubNative`, `DuoNative`, `DuoTransport`, `ui/`). PokéHub = Vollbild über dem Spiel
  (`PokeHubOverlay`), geöffnet per Pokéball-Taste (`Input.POKEHUB`, auf Controller legbar). Seiten 1:1 nach den
  QML-Seiten. Daten aus der ROM mit Schalter (Platin, S2/W2). In-App-Update über `releases/latest` (7). S2/W2 seit
  Phase 8 Teil 1 (Daten je Spiel, 7).
- **Duo** (Phase 7): Kern `soul_link`, `duo_state`, `duo_client`, `duo_host`; Seiten mit Reitern Team | Box | Friedhof |
  Offen + Paar-Schublade (Windows `DuoPage.qml`, Android `DuoPage.kt`/`DuoLinks.kt`). Regeln in 10.
- **Begegnungen** (Phase 8, Platin): `battle`, `encounters` (Regeln 10.1), Daten `routes[]`/`placeAnchors[]`/`maps[]`,
  Seite „Begegnungen“, Android zusätzlich kleines Schild über dem Spiel. „Falsch entwickelt“ → tot (10.1).
- **S2/W2** (Phasen in „Mehrere Spiele“): Nachschlage-Seiten + Rechner Gen 5, PK5 + Spielstand (8.5), live (Team,
  Boxen, Fänge, Tode mit Ort, KP im Kampf), Run-Seite mit Story-Markern, Daten aus der ROM, Android (Phase 8), Duo,
  Begegnungen (0.9.1).
- **App-Symbol** „Spielkarte“: `tools/pokehub/gen-icon.mjs` erzeugt Windows-.ico/PNGs und Android-Symbole (Archiv C
  „App-Symbol“; CMake merkt eine neue .ico nicht → `build/…/res/melon.rc.obj` löschen).
- **Test-Werkzeuge:** `nuzlocke_check` (Tests in „Werkzeuge & Abläufe“), Testpartner fürs Duo
  `tools/pokehub/duo-partner.mjs` (`--create` | `--join CODE`, `--other` = fremder Trainer, `--battle`, `--sav`; Befehle
  `dead/revive/box/release/shiny <Platz 1–6>`, `leave`, `quit`), Duo-Vorschau `nuzlocke_check … duo-preview` + `SHOT_DUO`.

### Bausteine & Regeln für neue Seiten
- **Android Compose:** Material 2 (kein `material3`). Schubladen nur mit `HubSheet` (Runterziehen, Zurück, Tippen
  daneben). Rückfragen in der Schublade, nie als Dialog (wäre ein eigenes Fenster über dem Spiel). Seitenzustand über
  `HubEntry.state(key)` (bleibt beim Schließen, Zurück wirft ihn weg), `LocalHubController`. Textfelder brauchen
  `Modifier.hubTextInput` (sonst gehen Tastatur-Tasten ans Spiel). Sprites mit `PixelSprite` (ganzzahlig vergrößert,
  `FilterQuality.None`). Nachschlage-JSON per `rememberView(name, args)`. Bausteine: `MenuWindow`/`MenuRow`, `HubCard`,
  `Segmented`, `SearchBox`, `Toggle`, `Stepper`, `Picker`, `MonPicker`, `MonTile`, `TypeChip`.
- **Windows QML:** Bausteine `Theme`, `Card`, `MenuWindow`/`MenuRow`, `Segmented`, `Toggle`, `Stepper`, `Picker`,
  `SearchBox`, `MonPicker`, `MonTile` & Co.; Fallen in „QML-Fallen“. Neue Komfort-Funktionen nur Android (4.1).
- **Kern:** In `views` gleichnamige Kern-Funktionen → Aufrufe mit `views::`/`nuzlocke::` schreiben (ADL, „ambiguous“).
  Texte für die Oberflächen kommen fertig aus dem Kern (deutsch).

### Werkzeuge & Abläufe
- Bauen: `scripts/msys.sh "cmake --build build -j\$(nproc)"` (dauert → ggf. im Hintergrund, nach `error` filtern). Nur Kern:
  `--target nuzlocke_check`. Starten: `scripts/start-pokehub.cmd`, für Tests `scripts/start-pokehub-test.cmd` (eigener
  APPDATA in `local/appdata` – Runs + Duo getrennt von Nicos echten). Log: `build/pokehub.log` (pro Start neu).
- **Vor Build/Bildschirmfoto prüfen, ob Nico PokeHubEmu offen hat** (`tasklist`), sonst „Permission denied“ beim Linken.
  **Nie `taskkill /IM PokeHubEmu.exe`** (hat einmal Nicos ungespeicherten Fortschritt gekillt).
- **Live-Daten im Bildschirmfoto:** `SHOT_ROM=../testspiel/…nds scripts/shot.sh <png> team '{}'` – schon auf dem Titelbild
  findet der Locator den Ladepuffer → echtes Team aus der .sav. `'{"view":"boxes"}'` = Boxen.
- **Bedienabläufe ohne Bildschirm testen:** `SHOT_CLICKS="x,y@ms;…" SHOT_DELAY=ms scripts/shot.sh …` schickt echte
  Mausklicks (Fensterkoordinaten 412 × 860, Kopfzeile 56 px; ms ab Seitenstart, Daten sind nach ≈ 2 s da). Mit Klicks wird
  das Fenster wirklich angezeigt – Deckkraft 0, ohne Fokus, für die echte Maus durchklickbar – sonst verhalten sich Popups
  falsch. Vor jedem Klick wird einmal gezeichnet (Layouts!). Log: „Klick … – oben liegt: <Element>“. Zum Nachverfolgen in
  QML `Hub.log(…)`. Team-Seite: Groudon-Kachel 100,200 · Mamutel 300,200 · daneben 300,140 · Boxen 254,92 · Team 160,92.
- `shot.sh` löscht vor dem Start `build/pokehub.log` (sonst fand die Warteschleife „Bildschirmfoto“ vom letzten Lauf und
  beendete die App zu früh – passierte beim ersten Start nach einem Build).
- `scripts/shot.sh <png> [seite] [props-json] [scroll]` – startet die App kurz, fotografiert PokéHub (z. B. `pokemon '{"speciesId":1}' 2400`).
  Optional `SHOT_ROM=../testspiel/<…>.nds` (mit Spiel starten) und `SHOT_SOURCE=original|rom`. Spielwechsel bei offener
  Seite: `SHOT_SWITCH='pt-original.json#platinum@6000'`. Bricht ab, wenn PokeHubEmu läuft.
  Bilder in den Scratchpad, nicht ins Repo. Sprites/Symbole kommen übers Netz – im Bild fehlen manchmal noch welche (Ladezeit).
- `qmllint` (`/c/msys64/ucrt64/bin/qmllint.exe`): Meldungen `import`/`unqualified` (Hub kommt aus C++) und `comma` (bewusst, s. u.) ignorieren.
- **Umgebungsvariablen kommen aus Git Bash nicht in MSYS2 an** (nur `MSYSTEM`) → direkt in den `-lc`-Befehl schreiben.
- Lange Heredocs mit Anführungszeichen scheitern im Bash-Tool → Text per Write in eine Datei schreiben.
- Weiß-2-Run (Juni 2025, frei zum Testen): **Fixture `testspiel\w2\W2-Run-main.sav`** (Kopie von `main.sav`, nie
  im Spiel öffnen – Tests erwarten genau diesen Stand: Nico 52661/49893, 3:56:23, 1 Orden, Cresselia/Pantimos/Dragonir/
  Galapaflos, Boxen leer). Zum Spielen/Dumpen: **`W2-Run.nds`** (Kopie von `main.nds`, Random, `IRDD`) + `W2-Run.sav`
  (zweite Kopie, darf sich ändern). Original-Notizen dort: `Links.txt` (Cresselia–Empoleon, Pantimos–Papinella,
  Galapafloss–Ambidiffel), `Routen.txt`, `Verbrannt.txt`.
- Weiß 2: saubere DE-ROM als Kopie `C:\dev\pokehub\testspiel\w2\Weiss2-DE.nds` (Code `IRDD`, ohne Spielstand; Original
  `OneDrive\Desktop\Neuer Ordner\Pokemon\Pokemon Weiß 2\` – dort auch `main.nds` (288 MB, vermutlich Random) +
  `main.sav`/`main.ml1` vom **Juni 2025** = alter, 2025 abgebrochener Run von Nico und Freund (Nico 13.12.2026) →
  **frei zum Testen** (trotzdem nur Kopien nach `testspiel\w2\` nehmen), Fixture für S2/W2 Phase 3).
- **Android/AVD** (Details Archiv C, Phase 6): Probe-Build nur x86_64 `scripts/gradle.sh :app:assembleGitHubProdDebug
  -Pandroid.injected.build.abi=x86_64` (APK dann unter `app/build/intermediates/apk/…`, „test-only“, `scripts/avd.sh
  install` nimmt `-t`). Bedienen: `input tap` ist fürs Spiel zu kurz → `input swipe x y x y 200`; Hochformat Pixel 8:
  A 1012,2215 · START 597,2345 · ROM in der Liste 540,360; Ziehen mit `input motionevent DOWN|MOVE|UP`. Log:
  `run-as de.nicoczieczor.pokehubemu.dev tail files/pokehub.log`. Run-Datei ersetzen: `am force-stop`, `adb push` nach
  `/data/local/tmp`, `chmod 644`, `run-as … cp … files/runs/…`; Dateien holen nur mit `adb exec-out` (`adb shell cat`
  macht CRLF daraus). Vorschau Run-Seite (nur Dev-App): `files/preview-run.json` wie `previewRunPage`, danach löschen.
  Flugmodus: `adb shell cmd connectivity airplane-mode enable|disable`. Installierte Version immer selbst prüfen:
  `dumpsys package <paket> | grep versionName` (Nico dachte einmal, ein Update lief – war abgebrochen).
- Testspiel: nur Kopien in `C:\dev\pokehub\testspiel\` (`Platin-Random-2026-10-27-0054.nds/.sav`). Originale in
  `C:\Users\Cziec\OneDrive\Desktop\Neuer Ordner\Pokemon\Pokemon Platin\` (DE-ROM + Random-ROM + aktueller Run, 8 Orden **und Champ-Titel**, 56:41 – geprüft 06.12.) nie anfassen.
- `.sav` schnell prüfen: Node lädt Hub `data-pt.js` per `vm` (`window.PT_DATA`) und `pt-save.js` per `require` → `PtSave.parse(buf, D)`.
- Fixtures (`melonDS/fixtures/`, nicht in Git, je 4 MB Main-RAM): `test-phase1.bin` (Testspiel kurz nach dem Laden, 2 Kopien
  A/B), Kampf-Dumps vom 03.12.2026 `IMKAMPF`, `kampf-besiegt`, `kampf-start`, `kampf-schaden` (Rossana 118/158),
  `nach-kampf`, `nach-kampf-spaeter` – benutzt von `locator-test`, `battle-test`, `tracker-test`, `run-test`;
  `vor-trainer`/`nach-trainer` (06.12., Trainer-Flag, 8.4). **S2/W2:** `w2-titel`, `w2-spiel`, `w2-route`,
  `w2-kampf-start`, `w2-kampf-schaden`, `w2-kampf-ko`, `w2-nach-kampf`, `w2-box` (14.12., Inhalt Archiv E),
  `w2-fang|sieg|flucht|trainer-start|ergebnis|weg` (15.12., Mitschnitt, 8.5 „Kampfausgang“),
  ansehen mit `nuzlocke_check src/nuzlocke/data/b2w2-original.json scan5 fixtures/w2-…bin`, einen Stand mit
  `… sav fixtures/w2-box.bin 0x205544` (Offset = SaveData→data − 0x02000000). Diff-Skript für Dumps war nur im Scratchpad – bei Bedarf neu
  (General-Block der Live-Kopie byteweise vergleichen, Adresse per `nuzlocke_check … ram <dump>`).
- Alle Kern-Prüfungen auf einmal: `build/nuzlocke_check.exe src/nuzlocke/data/pt-original.json <test> …` mit
  `locator-test fixtures/test-phase1.bin`, `battle-test fixtures`, `tracker-test fixtures`, `run-test fixtures`,
  `fights-test ../testspiel/Platin-Random-2026-10-27-0054.sav fixtures`, `duo-test ../testspiel/…sav`, `duoclient-test`,
  `games-test fixtures/test-phase1.bin`, dazu `encounter-test`, `map-test fixtures`, `kampf-test fixtures` und mit
  `src/nuzlocke/data/b2w2-original.json` statt Platin `b2w2-test`, `save5-test ../testspiel/w2/W2-Run-main.sav` und
  `live5-test fixtures ../testspiel/w2/W2-Run-main.sav` (S2/W2 live an Nicos `w2-*`-Dumps, `tools/live5_test.cpp`),
  `kampf5-test fixtures` (S2/W2 Kampfausgang + Begegnungsarten),
  mit `…b2w2-original.json#white2` `rom5-test ../testspiel/w2/Weiss2-DE.nds ../testspiel/w2/W2-Run.nds` (ROM-Daten;
  einzelne ROM ansehen: `… rom <nds>`, mit `POKEHUB_DIFF=1` je Pokémon, was anders ist);
  S2/W2-Spielstand gegen PKHeX `node tools/pokehub/check-save5.mjs <.sav>` bzw. `--random 20 <vorlage.sav>`;
  Hub-Gegenproben `node tools/pokehub/check-save.mjs --hub … <.sav> [--ram …] [--random 40 <vorlage.sav>]`,
  `node tools/pokehub/check-soullink.mjs --hub … [anzahl] [seed]` und die alten
  `check-types/-catch/-damage.mjs` (Gen 5: `check-catch.mjs --gen5` – gegen den Decomp, ohne Hub –,
  `check-damage.mjs --hub … --gen5`). Seiten-JSON ansehen: `nuzlocke_check … view speciesDetail '{"id":479,"form":0}'`.

### Gestaltungsregeln (Nico, gelten für alle Seiten)
- Handy-Vorschau zuerst (Hochformat, große Tippflächen); **Hub-CSS als Vorlage**, nicht frei erfinden. Nicht überladen.
- **Nichts halbtransparent** – Flächen deckend; Mischungen nur über `Theme.tint(base, farbe, anteil)`, kein `Qt.rgba(…, 0.x)`.
- Typ-Plaketten in **voller Typfarbe** mit Symbol (`TypeChip`), Auswahl = weißer Ring. Typfarben = Kreisfarbe der Symbole in Hub
  `Types.png` (zur Laufzeit geladen, nicht im Repo). Gift = [2,3] Totenkopf, Psycho = [3,2] Spirale.
- Sprites ohne Kreis/Schein/Plattform – nur das Bild. Formen: ≤ 3 → `Segmented`, mehr → Auswahlliste; ♂/♀ oben rechts.
- Umschalter `Segmented`, **zentriert**. Lange Texte immer umbrechen (`wrapMode`), nie abschneiden.
- Texte nie fest „Platin“/„Originaldaten“ → `Hub.gameName`, `Hub.dataLabel`.
- Sprite-Adressen immer mit der App-Logik (`Theme.spriteUrl`) prüfen, nicht nur die Dateien (Stand: 157 Adressen ok).

### QML-Fallen (alle schon einmal passiert)
- Eigenschaften nie `onXyz` nennen (gilt als Signal-Handler) → z. B. `accentText`.
- Keine eigenen Typen mit Namen aus QtQuick.Controls (`SearchField` gibt es seit Qt 6.10 → unseres heißt `SearchBox`).
- Material-`TextField` lässt den Platzhalter hochrutschen → `SearchBox` benutzen.
- JS-`sort` in QML ist nicht stabil → Gleichstand explizit auflösen. In Layouts `implicitHeight` statt `height`.
- In `onXyzChanged` nichts schreiben, was eine laufende Bindung liest (Bindungsschleife) → berechnete Eigenschaft.
- `Theme.tint` mit Textfarben nur über `Qt.color()`. `PathRectangle`: Elternteil ist `ShapePath` → per `id` ansprechen.
- Hub-Aufrufe in Bindungen als `(Hub.revision, Hub.xyz(…))` schreiben, sonst rechnen sie nach dem Datenwechsel nicht neu.
- Keine QML-`Shortcut`s im PokéHub-Fenster (siehe 12).
- `console.log`/`console.warn` aus QML sieht man unter Windows nicht (Fenster-App ohne Konsole) → `Hub.log("…")` schreibt
  ins PokéHub-Log. Echte QML-Fehler landen ohnehin dort (`QQmlEngine::warnings`).
- Popups/`Drawer` nicht an der Overlay-Ebene ausrichten: Im Foto-Modus ist das Fenster unsichtbar und die Ebene 0 × 0
  (Drawer landete oben rechts verschoben). Popup in der Seite mit `width: page.width`, `y: page.height - height * slide`.
- **`contentItem` eines Controls nie so breit wie das Control selbst** (Nicos Fehler 15.12.2026: Fangrate zerfallen,
  FPS weg): `Column` mit Kind `width: box.width - 44` → implizite Breite folgt der Breite → Control wird breiter → …
  endlose Polish-Schleife („possible QQuickItem::polish() loop“ im Log). Als Inhalt `Item` nehmen (implizite Breite 0).
  Log nach jedem Foto auf „QML“/„polish“ prüfen – das Bild allein zeigt es nicht immer (vorgewählt war alles gut).
- **Handler in Listen-Zeilen:** Ändert der Klick das Modell (Liste verschwindet), stirbt die Zeile mitten im Handler →
  „page is not defined“. Alles in eine Funktion der Seite legen (`page.chooseMove(modelData)`).
- **Popup-`enter`/`exit` nie auf `x`/`y` animieren** (Nicos Fehler 03.12.2026: nach einmal Öffnen/Schließen ging nichts
  mehr): Die Animation überschreibt die Bindung, beim zweiten Öffnen stand die Schublade bei y = Seitenhöhe (unsichtbar),
  war aber offen und modal → schluckte jeden Klick. Stattdessen Hilfswert animieren (`slide` 0 → 1) und y daraus binden.
- Kein halbtransparenter Abdunkel-Schleier hinter Popups (`dim: false`) – stattdessen klarer Rand; Tippen daneben schließt.
- **C++:** In Kern-Headern, die Qt-Code einbindet, keine Namen `slots`, `signals`, `emit`, `foreach` – das sind Qt-Makros
  (`BoxInfo::slots` → „declaration does not declare anything“, heißt deshalb `mons`).

### Erkenntnisse zur Umgebung
- Windows-Build ist portabel (`melonDS.toml` neben der `.exe` in `build/`) → Nicos normales melonDS bleibt unberührt.
- Nico spielt mit **Controller**; Tastatur ist komplett unbelegt. Controller-Eingaben gehen ans Spiel, auch wenn PokéHub den Fokus hat.
- Nico nutzt den **Software-Renderer** (`UseGL = false`) → der UI-Thread zeichnet das Spielbild mit, QML-Seiten schlank halten.
- Eigenes Fenster statt eingebettet, weil melonDS' OpenGL-Bild ein natives Fenster ist (Qt Quick daneben würde die Komposition umstellen).

### Mehrere Spiele (Nicos Wunsch, später)
- `core/games` erkennt das Spiel am ROM-Code (`CPU` Pt, `IPK`/`IPG` HG/SS, `ADA`/`APA` D/P, `IRB`/`IRA` S/W, `IRE`/`IRD` S2/W2).
  Für andere Spiele zeigt die Startseite einen Hinweis. Später je Spiel eine Datendatei `<spiel>-original.json` (HG/SS aus
  pret/pokeheartgold + Hub `Karte/hgss.json`; S/W über PokeAPI + Hub `Karte/unova*.json`). RAM-Tracking ist ebenfalls spielabhängig.
- **Nico 07.12.2026:** Ziel ist, dass die App **modular** jedes unterstützte Spiel kann (S/W, S2/W2, HG/SS …), egal
  welche ROM geladen ist. Daraus für jetzt:
  - Oberflächen (QML, Compose) nie Platin fest einbauen – alles aus dem Kern-JSON (`hub_views`), Texte über
    `gameName`/`dataLabel`. Neue Spiele sollen nur Kern + Daten brauchen, keine neuen Seiten.
  - Spielabhängig im Kern: Datendatei, Spielstand-Layout (`save_block` ist heute nur `pt::`), Story-Kämpfe/Marker,
    Level-Caps, Ortsnamen, Locator-Prüfungen. Allgemein: `session`, `tracker`, `run_state`, `hub_views`.
  - HG/SS und D/P sind Gen 4 (gleiches PK4, anderes Layout). S/W und S2/W2 sind Gen 5 (eigenes Pokémon-Format und
    Spielstand-Layout) → größerer Schritt. Layouts wie immer aus PKHeX/pret holen, nie raten (Regel 4).
  - Mehr Spiele = mehr Updates → In-App-Update (6h) vorher fertig.
- **S2/W2:** Run von Nico und Freund kommt **nach ORAS** (das spielen sie gerade, 13.12.2026), beide mit melonDS
  (Freund Android). Decomp `fuddlesworth/pokebw2` (Cache `C:\dev\pokehub\cache\pokebw2`) → Story-Marker wie bei
  Platin möglich. Hub hat Level-Caps `schwarz2-weiss2` und Fundorte, aber keinen Gen-5-Spielstand-Leser und keine
  Einall-Kämpfe (`Bosse/`). Hub-Fangrate Gen 5 ist nur vereinfacht – die App rechnet nach dem Decomp. Startet der
  Run mitten drin: Grundstand + Tote von Hand. Schätzungen und Planung vom 07./11.12.: Archiv F.
- **S2/W2-Phasen (Nico OK 13.12.2026, „Phase X von 8“ immer mit angeben):**
  1. **Kern modular** – Platin hinter `GameModule`, nichts sichtbar (Plan `…\plans\compressed-popping-goblet.md`)
  2. **Daten** – Generator `b2w2-original.json` (649 Pokémon, Attacken, Typen Gen 5, Fundorte, Level-Caps
     `schwarz2-weiss2`), Sprite-Adresse aus dem Kern → Nachschlage-Seiten mit S2/W2 (**Teil 1** ✓ 13./14.12.),
     **Teil 2** ✓ Rechner (Fangrate, Schaden) nach Gen-5-Regeln (15.12., getestet)
  3. **PK5 + Spielstand** ✓ (14.12., getestet) – Pokémon-Format Gen 5 + S2/W2-.sav lesen (PKHeX `PK5`, `SAV5B2W2`), braucht Kopie von
     Nicos .sav als Fixture
  4. **RAM-Forschung** ✓ (14.12., Befunde 8.5 „RAM“; Trainer-Dumps folgen) – wo liegt der Spielstand, Kampf-Kopien
  5. **Live** ✓ (14.12., getestet) – S2/W2-Modul im Locator: Team/Boxen live, Fänge, Tode, Verlauf
  6. **Run-Seite** ✓ (14.12., getestet) – Orden, Level-Caps, Story-Kämpfe über Orden + Liga-Flags
  7. **ROM-Daten** ✓ (15.12., getestet) – Random-ROM lesen (Fundorte, Entwicklungen …), Schalter Original | Aus dem Spiel
  8. **Android** ✓ (15.12., Release 0.9.0, Update im AVD geprüft) – Teil 1 Daten/Modul/Bilder, Teil 2 Seiten Gen 5,
     Teil 3 Duo mit S2/W2, Teil 4 Release 0.9.0, danach Abnahme beim Freund
  Danach (eigene Blöcke, Nico 15.12.2026): Begegnungen S2/W2 ✓ (0.9.1), genaue Story-Marker ✓, dann ORAS.
- **3DS / Azahar (Nicos Frage 13.12.2026, nur Einschätzung, nicht geplant):** machbar. Kern + Seiten wiederverwendbar;
  Azahar ist aufgebaut wie melonDS (C++-Kern, Qt am PC, Kotlin + C++ auf Android) → gleiche Andockstellen. Neu: zwei
  Forks + Build-Umgebung, Gen-6/7-Format (PK6/PK7, Spielstände – PKHeX; Hub-SaveViewer kann schon ORAS), RAM-Forschung.
  Knackpunkt: 128 MB RAM statt 4 MB → nicht alle 15 Frames alles kopieren, sondern einmal suchen, dann nur den
  Spielstand-Bereich lesen. Grob ≈ 12–15 Schritte fürs erste Spiel (ORAS am leichtesten), sinnvoll erst nach S2/W2
  (Kern dann modular). Kein Decomp → Story-Kämpfe nur über Orden.
  **Nico 13.12.2026: Ziel wäre ORAS – spielen sie gerade auch** (Nico Windows-Azahar, Freund Azahar Android).
  Reihenfolge S2/W2 ↔ ORAS mit Nico klären. Nicos OR-Spielstand: Azahar `%APPDATA%\Azahar\sdmc\Nintendo 3DS\0…0\0…0\
  title\00040000\0011c400` ist ein **Link** auf `OneDrive\Desktop\Neuer Ordner\Pokemon\Pokemon Omega Rubin\Spielstand`
  (`data/00000001/main`, 0x76000 Byte; Original nie anfassen). Frühe Kopie als Fixture:
  `C:\dev\pokehub\testspiel\oras\OR-nach-arena2-2026-12-11.main` (2 Orden, 5:08, mit Hub `oras-save.js` gelesen).

### Offene Entscheidungen (Nico fragen, wenn sie relevant werden)
- Fork evtl. umbenennen (z. B. `PokeHub-Emu`) – dann `git remote set-url origin …`.
- ~~Duo-Format kompatibel zum Web-Hub oder eigenes?~~ → eigenes, Duo-Seite in beiden Apps (Nico, 07.12.2026, Abschnitt 10).

**Kleinkram, falls Zeit:** Datenquelle-Wahl speichern; Fangrate-Seite auf `MonPicker` umstellen (Android erledigt in
6f3, Windows nicht nötig – Fokus Handy). ~~Gegner-Level der Kämpfe aus der ROM~~ – nicht nötig (Nico, 11.12.2026:
Option „Trainer-Level ändern“ im Randomizer nie benutzt). Falls doch mal: Hub `Bosse/rando.js` liest `trpoke.narc`.

### Geklärt
- ROM-Sprache **Deutsch**; sie spielen **randomisiert** (→ Basiswerte/Learnsets nie zur Plausibilität, siehe 2).
- Seiten: QML + Material, eigenes Fenster, mobil zuerst; Daten Original + ROM mit Schalter (2g).
- **K.O. = sofort tot** (Nico, 03.12.2026), aber **von Hand zurücknehmbar** (z. B. wenn ein K.O. nicht zählen soll).
- **Regeln:** nur Gentlemen's Agreement zwischen Nico und Freund → die App **erzwingt keine Klauseln** (Dupes, Shiny,
  Geschenke …), sie zeichnet nur auf und zeigt an. Entscheidungen treffen die Spieler. Ihre Begegnungs-/Dupes-Regeln
  samt Ausnahmen (Evoli, Geschlechtszweige) stehen in **10.1**.

### Bekannte Probleme / Grenzen
- S2/W2: Spitzname-Feld kann Zeichensalat enthalten (Cresselia in Nicos Weiß-2-Run, nicht umbenannt; das Spiel zeigt
  „퉤?????????“). Die App zeigt es wie das Spiel (Nico, 14.12.2026: „irgendwie ist es ja doch akkurat“). Im Run heißt
  es nach der Art (kein Spitznamen-Bit). Fester Testfall für kaputte Namen in `save5-test`/`live5-test`. Android und
  Duo damit noch nicht geprüft (S2/W2 Phase 8).
- Story-Kämpfe einzeln erkannt seit 5b. Grenzen: ohne Live-Stand (kein Spiel) nur über die Orden des Runs; Rivale
  Route 201 zählt schon, sobald das Team da ist. Gegner-Level der Kämpfe sind Originalwerte – passt, Nico und Freund ändern die Trainer-Level im Randomizer nicht.
- Kein Spielstand **vor** der Liga als Fixture (OneDrive-Run und Testspiel haben beide den Champ-Titel) – Szenarien im
  Test entstehen durch gezieltes Zurücksetzen von Flags/Variablen.
- Foto-Läufe mit `SHOT_ROM` hinterlassen evtl. Diagnose-Dumps `fixtures/auto-kein-stand-*.bin` (Titelbild: Ladepuffer
  ändert sich, Locator „hängt“ ≥ 5 s) – vermutlich so entstanden `auto-kein-stand-20339.bin` (04.12., 12:41); harmlos.
- Tod mit Ort erst seit 8a (10.12.2026): ältere Tode, von Hand markierte und Soul-Link-Tode haben keinen Ort.
- Box-Level kommt aus den Original-Wachstumskurven (der Run-Worker bekommt die Originaldaten); bei Randomizern mit
  geänderter Wachstumskurve wäre das Level in Boxen evtl. falsch (nur Anzeige).
- `qmllint` meldet in `HistoryPage.qml` zweimal `parent.modelData` (Loader) – harmlos, läuft.
