# CLAUDE.md – PokéHub Emu

> Projektgedächtnis für Claude Code. **Am Anfang jeder Session komplett lesen.** **Am Ende jeder Session Abschnitt 15
> („Aktueller Stand“) aktualisieren** – das ist die Übergabe an die nächste Session.
>
> **Kurz halten (Nico, 14.12.2026):** Diese Datei geht bei *jeder* Anfrage komplett mit – jede Zeile kostet. Hier steht
> nur, was für die Arbeit gilt (Regeln, Fachwissen, aktueller Stand). Erledigtes – alte Übergaben, Details zu Gebautem,
> bestandene Testanleitungen, Forschungsnotizen, überholte Pläne – kommt ins **Archiv `melonDS/docs/ARCHIV.md`** (in
> Git, wird nicht automatisch geladen; gezielt per Grep/Read lesen). Faustregel: 15 „Kurz“ ≤ 30 Zeilen.
> Die ausführliche Fassung vor dem Aufräumen am 15.12.2026 (Geschichte, Begründungen, Recherche, alte Tabellen) steht
> wörtlich in **Archiv G**. Bei Abweichungen gilt der echte Code, und diese Datei wird korrigiert.

---

## 1. Kurzfassung

- **Was:** Emulator-App (Windows + Android) für Pokémon-Nuzlockes mit **eingebautem Pokémon Hub**. Sie liest den
  Spiel-RAM direkt und erkennt Team, Boxen, Fänge, Tode, Begegnungen und Story-Fortschritt automatisch – kein Export.
  Menü „PokéHub“ öffnet App-Seiten **neben dem laufenden Spiel**; das Spiel wird dabei nie pausiert.
- **Spiele:** **Platin** und **Schwarz 2 / Weiß 2** (S2/W2) komplett. Nico und Freund spielen gerade **ORAS** (3DS,
  Azahar) → nächster Block. Ihr S2/W2-Run (beide **Weiß 2**, Nico 15.12.2026) kommt danach.
- **Basis:** Kein eigener Emulator-Kern. Forks von **melonDS** (Windows, Qt) und **melonDS Android** (Kotlin + C++) plus
  eigenes C++-Modul `nuzlocke-core` (`src/nuzlocke/`). Seiten nativ (QML bzw. Compose), Hub-Code ist Vorlage (13).
- **Nutzer:** Nico spielt auf **Windows**, sein Freund auf **Android**, zusammen als **Soul Link**, **randomisiert**.
  Die App ist vor allem für den Freund (Fokus Handy, 4.1).

**Eiserne Regeln**
1. Spiel-RAM wird nur **gelesen**, nie geschrieben.
2. **Nichts Urheberrechtliches ins Repo:** keine ROMs, BIOS, Firmware, Spielstände, Savestates, RAM-Dumps (der RAM enthält Spielcode).
3. **melonDS-Code minimal anfassen:** ein paar Hooks und Menüeinträge, alles andere in `src/nuzlocke/`. Sonst wird jedes Upstream-Update zur Qual.
4. **Offsets und Strukturen nie raten.** Gegen echte Fixtures (RAM-Dumps, Spielstände) testen. Referenz: Hub-Code (13), Decomps (pret, pokebw2), PKHeX.
5. **Lizenz:** melonDS ist GPL-3.0 → beide Forks bleiben Open Source unter GPL-3.0. `LICENSE` nicht anfassen.
6. **Keine Geheimnisse committen:** Keystore, Passwörter, Supabase-`service_role`-Key. Der Supabase-`anon`-Key ist öffentlich gedacht (Schutz über RLS).

---

## 2. Über Nico – so arbeitest du mit ihm

- Informatikstudent, **stark in Java** (Kotlin fällt ihm leicht), **wenig C++** → nicht offensichtliche C++-Stellen
  (Zeiger, Lebensdauer, Threads, CMake) in ein, zwei Sätzen erklären.
- **Lockeres Deutsch, direkt, ohne Füllsätze.** Kurz antworten, nur erklären, wo es wirklich hilft.
- **Git-Neuling:** Ich führe die Git-Befehle aus und sage in einem Satz, was passiert.
  - **Commit + Push ohne Rückfrage** (Nico, 07.12.2026: „Hör auf zu fragen und mach, du bist eh der Obermacker hier“) –
    nach seinem Test committen und pushen, danach kurz sagen, was gepusht wurde. Ob ein Android-Commit ein Release wird
    (Version hochzählen), entscheide ich selbst. **Vorher fragen** bei Zerstörerischem: `reset --hard`, `rebase`, allem
    mit `--force`, Branches/Tags/Releases löschen, Submodule ändern.
  - Kleine Commits mit klaren deutschen Commit-Messages („Team-Panel: KP-Balken ergänzt“).
- **Testen macht Nico** (Windows 11, RTX 3070, 1440p/144 Hz). **Am Ende jedes Schritts** eine nummerierte
  Testanleitung („1. Starte … 2. Fang ein Pokémon auf Route 202 … 3. Erwartet: …“) – auch wenn sich kaum etwas ändert
  (dann prüfen, dass nichts kaputt ist). Danach auf sein Ergebnis warten, nicht raten.
- **Ein Punkt nach dem anderen:** einen Schritt umsetzen, berichten, auf Nicos OK warten, dann erst der nächste.
- **Fortschritt anzeigen (13.12.2026):** größere Vorhaben in nummerierte Phasen teilen und in jeder Antwort sagen, wo
  wir stehen („ORAS – Phase 1 von 8“, bei mehreren Teilen „Teil 2 von 3“).
- **Nach jedem fertigen Aufgabenteil (06.12.2026, sehr wichtig):** diese Datei **selbst und ungefragt** aktualisieren
  (15 + betroffene Fachabschnitte) – Recherche fertig, Schritt gebaut + Testanleitung gegeben, Test ausgewertet, Commit
  gemacht. Sie muss jederzeit für einen neuen Chat reichen. Dabei kurz halten (Kopf), Erledigtes ins Archiv.
- **Neuen Chat vorschlagen** (kurz, locker, in eigenen Worten, nicht jedes Mal derselbe Satz) nur, wenn ein **ganzer
  Aufgabenblock** fertig ist **oder** der Chat schon lang ist – nicht nach jedem kleinen Teil in einem frischen Chat
  (lange Chats werden teuer; Nico 08.12.: „bro das ist der neue chat -_-“).
- **Direkt bauen:** keine Testbilder/Mockups vorab, außer er fragt. Screenshots für ihn als VS-Code-Tab öffnen (`code -r <png>`).
- UI-Gestaltung entscheide ich selbst; bei Kleinkram nicht nachfragen, bei größeren Richtungsentscheidungen kurz Optionen
  zeigen. **Keine überladenen Oberflächen:** das Wichtigste steht allein, Optionen hinter Menü/Schublade/Schalter. Keine
  knallgelben Bedienelemente.
- Er speichert alles in **Downloads** → Dateien mit festem Ort (Dumps, Fixtures, Run-Daten) ohne Datei-Dialog an den
  richtigen Ort schreiben, höchstens nach einem Namen fragen.
- Meldet er einen Fehler, **die ganze Fehlerklasse** prüfen (alle Seiten/Zustände), nicht nur die Stelle auf dem Screenshot.
- Er pflegt den **Pokémon Hub** (PWA auf GitHub Pages) – erprobte Logik **wiederverwenden statt neu erfinden** (13).
- **Randomisiert** → nie Basiswerte, Erfahrungskurven oder Learnsets zur Plausibilitätsprüfung benutzen, nur zur Anzeige.
- Anleitungen für den Freund als **Text zum Reinkopieren** (Messenger, `*fett*`), keine Webseite.

---

## 3. Features (gebaut)

- Spielen wie im normalen melonDS (Spielstände, Savestates, Steuerung); PokéHub-Seiten neben dem Spiel (Pokédex,
  Typen, Fangrate, Schaden, Team & Boxen, Run, Verlauf, Begegnungen, Duo) – **Spiel läuft immer weiter**.
- Team & Boxen live (Spezies, Spitzname, Level, KP-Balken, Status), KP auch im Kampf.
- Fang automatisch (Fangort, Fanglevel, Ball, Datum); Geschenk/Tausch/Ei getrennt; Entwicklung/Schlüpfen = gleiches Pokémon.
- **Tod: KP 0 → tot und bleibt tot** (auch nach dem Pokémon-Center, Zustand im Run gespeichert), von Hand zurücknehmbar.
- Erstbegegnung je Ort automatisch + gesperrte Familien (10.1), Level-Cap-Warnung, Story-Kämpfe auf der Run-Seite.
- **Duo:** Live-Session Windows ↔ Android, Soul-Link-Paare nach Fangort, Partner-Tod (10). In-App-Update (Android).
- **Später/Ideen:** Overlay im Spielbild (Android hat ein kleines Begegnungs-Schild), Boss-Planer, Karte, Regelwerk.

---

## 4. Architektur

```
 nuzlocke-core (C++17, OHNE melonDS/Qt) – Eingabe: const uint8_t* ram, size_t size
   melonDS Desktop (Qt6)                          melonDS Android
   Hook: EmuThread.cpp nach RunFrame()            Hook: MelonInstance::runFrame() nach nds->RunFrame()
   Seiten: QML (+ Qt-Dialoge fürs Entwickler-Menü) Seiten: Jetpack Compose, Kern per JNI
                 └──── Duo-Live-Session über Supabase (Backend des Hubs) ────┘
```
Ohne melonDS-Abhängigkeit, damit der Kern mit Dumps/Spielständen ohne Emulator testbar ist (11). Bearbeitet wird er
nur im Desktop-Fork; Android bekommt eine Kopie per Skript (7).

**Bausteine von `nuzlocke-core`**
| Teil | Aufgabe |
|---|---|
| `pk4` | Entschlüsseln (auch Zwischenstände), Entmischen, Prüfsumme, Felder, Wiederverschlüsseln (Port von Hub `pt-save.js`); liest PK5/PK6 nach `GameData::generation` |
| `save_oras`, `game_oras` | ORAS-„main“ (Gen 6) lesen; Modul „oras“ (Title-ID statt ROM-Code) |
| `save_block` | Platin-Layout: Trainer, Team, Boxen, Pension – gleicher Code für .sav und RAM; Blockwahl für .sav; Story-Marker (`fightsDoneFrom`) |
| `save_b2w2` | S2/W2-Layout (8.5): ein Bereich, Trainer, Team (PK5 220 Byte), 24 Boxen, Pension, Flags/Variablen; .sav aus Haupt- und Sicherungskopie wie das Spiel |
| `locator` | Spielstand-Kopien im RAM finden, Live-Kopie wählen, Kampf-Kopien einmischen, „zweimal gleich“ (9) |
| `session` | eine pro Emulator-Instanz: RAM-Kopie alle 15 Frames → Hintergrund-Thread (Locator + Run) → Schnappschüsse |
| `tracker` | zwei Abzüge vergleichen → Ereignisse (Port von Hub `live-diff.js`) |
| `run_state` | dauerhafter Run: Fänge, Tote (bleiben tot), Verschwundene, Protokoll; JSON + events.jsonl |
| `soul_link` | Paarbildung (Port von Hub `SaveViewer/soul-link.js`) |
| `duo_state`, `duo_client`, `duo_host` | geteilter Duo-Stand (prüfen, zusammenführen) · Supabase-Protokoll als Zustandsautomat ohne Netz · Duo für eine App (Seite, Soul-Link-Tod, Ansichten, Aktionen); nur das Netz ist Plattform |
| Daten `data/<spiel>-original.json` | Namen, Orte, Typen, Zeichentabelle, Level-Caps, Story-Kämpfe … – **generiert** (`tools/pokehub/gen-data-pt.mjs`, `gen-data-b2w2.mjs`), nie von Hand |
| `type_calc`, `catch_calc`, `damage_calc`, `pokedex`, `hub_views` | Rechner- und Seiten-Logik einmal in C++ (Gen 4/5 nach `GameData::generation`); `hub_views` liefert fertiges Seiten-JSON – Oberflächen sind reine Darstellung |
| `game_data`, `games`, `nds_rom`, `rom_data` | Spieldaten (eingebaut oder aus der ROM), Spielerkennung am ROM-Code |
| `battle`, `encounters` | Kampf im RAM (Art, Karte, Gegner, Ergebnis) · Begegnungen je Ort + gesperrte Familien (10.1) |
| `game_module`, `game_platinum`, `game_b2w2` | Alles Spielabhängige hinter `GameModule`: Team-Suche, Spielstand ausschneiden/lesen, Fingerabdruck, Kampf-Suche, Datendatei, Starter-Ort, KP im Kampf. `moduleForCode("CPUD")`, `nullptr` = nicht unterstützt. **Neues Spiel = neues Modul in `allModules()` + Daten** |
| `recorder` | Entwickler → „Mitschnitt (Kämpfe, Story)“ (11) |

**Threading:** Das Modul läuft im **Emulations-Thread direkt nach `RunFrame()`** (CPU steht, RAM in sich konsistent).
Der Emu-Thread kopiert nur alle 15 Frames den Main-RAM (< 1 ms), wenn der Hintergrund-Thread frei ist; der
Hintergrund-Thread (`std::thread` in `Session`) sucht/vergleicht (≈ 1–2 ms), führt den Run und schreibt Dateien.
Ergebnisse als **unveränderliche Schnappschüsse** (`shared_ptr<const …>` + Revisionszähler); die Oberfläche pollt die
Revision (Qt-Timer 250 ms, Kotlin genauso). **Nie** aus dem Emu-Thread UI anfassen, **nie** Netzwerk oder Dateien im
Emu-Thread. `RunFrame()` endet manchmal mitten in der Spiellogik → Zwischenstände (8.3).

### 4.1 Seiten – Entscheidungen
- **Keine WebView/Website:** die wichtigen Hub-Seiten werden als echte App-Seiten **neu gebaut**, Hub-Code ist Vorlage
  für Logik, Daten und Texte.
- **Fokus Handy (Nico, 07.12.2026):** Windows war das Testbett. Neue Komfort-Funktionen **nur auf Android**, außer Nico
  will es; Kern-Änderungen gelten für beide.
- **Spiel nie pausieren oder unterbrechen**, Wechsel Spiel ↔ Seite fließend. Windows: eigenes handygroßes Fenster
  rechts neben dem Spiel (`PokeHubPanel`); melonDS' `PauseLostFocus` darf dabei nicht greifen. Android: **Vollbild über
  dem Spiel**, Emulation läuft hörbar weiter, Zurück = Spiel.
- Seiten-Code im UI-Thread, nichts Blockierendes (Netz asynchron, große Daten vorab). Ton und Bildrate dürfen nicht stocken.
- Tastatur: Tippt man in ein Feld, bekommt das Spiel die Tasten nicht. Controller (SDL) geht weiter ans Spiel.
- **QML + Qt Quick Controls Material** (gleiche Designsprache wie Compose), **mobil zuerst** (Hochformat, große
  Tippflächen); Farben nach der Handy-Startseite des Hubs (`mobile.html/.css`: dunkles Blau, Menüfenster wie im Spiel).
- **Daten:** Originaldaten eingebaut (offline, vorab generiert) **und** Werte aus der geladenen ROM, mit **Schalter**.
  Sprites nicht ins Repo – wie im Hub online laden und lokal zwischenspeichern.

---

## 5. Repos, Ordner, Git

| Repo | Herkunft | Zweck |
|---|---|---|
| `NicoCzieczor/melonDS` | Fork von `melonDS-emu/melonDS`, Branch `master` | Windows-Version |
| `NicoCzieczor/melonDS-android` | Fork von `rafaelvcaetano/melonDS-android`, Branch `master` | Android-App |
| `NicoCzieczor/azahar` | Fork von `azahar-emu/azahar`, Branch `master` | 3DS (ORAS): Windows **und** Android in einem Repo |
| `NicoCzieczor/Pokemon-Hub` | Nicos eigenes | **nur lesen**, Referenz und Vorlage |

- **Workspace `C:\dev\pokehub`**, diese Datei `C:\dev\pokehub\CLAUDE.md` (nicht in Git) → nach größeren Änderungen
  Kopie in den Desktop-Fork als **`docs/CLAUDE-kopie.md`** committen (nicht `CLAUDE.md` – die würde Claude Code beim
  Lesen in `docs/` zusätzlich laden). Daneben das Archiv **`docs/ARCHIV.md`**.
- Lokal: `C:\dev\pokehub\melonDS`, `C:\dev\pokehub\melonDS-android`. Hub: **`C:\Users\Cziec\Dateien\PokemonHub-PWA`**
  (Nicos Arbeitsordner, oft mit ungepushten Änderungen; freigegeben über `.claude\settings.json`
  `additionalDirectories`) – keinen zweiten Klon anlegen; **nicht** `C:\Users\Cziec\Dateien\Pokemon` (alter Stand).
- Decomps/Quellen als Cache unter `C:\dev\pokehub\cache\` (`pokeplatinum`, `pokebw2`, `pokeapi`, `pkhex`, `dotnet`).
  Sparse-Checkout: Dateien außerhalb per `git -C cache/<repo> show HEAD:<pfad>` lesen.
- Pfade ohne Leerzeichen/Umlaute, **nicht in OneDrive-Ordnern** (bremst/zerschießt CMake, MSYS2, Gradle).
- `.gitignore` beider Forks deckt ROMs, Spielstände, Savestates (`.ml1`–`.ml8`, `.mln`), BIOS/Firmware, `fixtures/`,
  `local/` und Keystores ab. Upstream nur bei Bedarf: `git fetch upstream && git merge upstream/master`.

---

## 6. Setup & Build – Windows (Desktop-Fork)

- **MSYS2 UCRT64** (`C:\msys64`), Qt 6 aus MSYS2. Pakete: `git mingw-w64-ucrt-x86_64-{toolchain,cmake,SDL2,libarchive,
  enet,zstd,faad2,qt6-base,qt6-svg,qt6-multimedia,qt6-tools,qt6-declarative,qt6-imageformats,qt6-websockets}`.
- Aus Claude Code (Git Bash) über **`scripts/msys.sh "<befehl>"`** (setzt MSYSTEM und wechselt ins aktuelle Verzeichnis;
  `CHERE_INVOKING` kommt aus Git Bash nicht an). Bauen: `scripts/msys.sh "cmake --build build -j\$(nproc)"`, nur Kern:
  `--target nuzlocke_check`. Builds dauern → ggf. im Hintergrund, nach `error` filtern. Notfalls
  `C:\msys64\msys2_shell.cmd -ucrt64 -defterm -no-start -here -c "<befehl>"`. `.gitattributes` erzwingt `*.sh` mit LF.
- **`scripts/deploy-dlls.sh`** kopiert alle DLLs nach `build/` und schreibt `build/qt.conf` (`QmlImports = qml`) →
  `build\PokeHubEmu.exe` startet per Doppelklick (Nico hat sie an die Taskleiste geheftet). **Neu laufen lassen nach
  jedem `pacman -Syu` und bei neuem Qt-/QML-Modul oder neuer Bibliothek** – sonst fehlt es beim Start ohne MSYS2.
- Build ist portabel (`melonDS.toml` neben der .exe) → Nicos normales melonDS bleibt unberührt. Die `.sav` schreibt
  melonDS neben die ROM → nur Kopien in `C:\dev\pokehub\testspiel\` benutzen. Pfade zu ROM/Spielstand nie hart einbauen.
- CI des Desktop-Forks ist aus und würde scheitern (`vcpkg.json` ohne `qtdeclarative`/`qtwebsockets`) – gebaut wird nur
  lokal. Erst angehen, wenn Nico eine Windows-EXE aus der CI will.

---

## 7. Setup & Build – Android

- **Kern** per **`scripts/sync-core-android.sh`** (Desktop-Fork) nach `melonDS-android/app/src/main/cpp/nuzlocke/`
  (mit `data/*-original.json`, werden Assets). **Nur im Desktop-Fork bearbeiten**, nach jeder Kern-Änderung syncen und
  die Kopie mitcommitten.
- App **„PokéHub Emu“**, `applicationId = de.nicoczieczor.pokehubemu` (Debug `….pokehubemu.dev`, „PokéHub Emu Dev“),
  `namespace` bleibt `me.magnum.melonds`. Version `AppConfig.versionName` (`buildSrc/…/AppConfig.kt`) = `0.<Phase>.x`,
  `versionCode` bleibt 41. Änderung in `buildSrc` baut lokal **alles** neu (≈ 11 min) → Version erst direkt vor dem Commit.
- **Daten je Spiel:** Kotlin gibt alle `*-original.json` aus den Assets an den Kern (`addDataFile`),
  `PokeHubAndroid.cpp` lädt je Datei + Edition beim ersten Bedarf (`originalData`; Platin immer Edition „platinum“).
  Bild-Adressen aus dem Kern (`data.spriteBase` → `spriteUrl` liest `LocalHubInfo`).
- **Andockstellen:** native Bibliothek über `app/CMakeLists.txt` (Ziel `melonDS-android-frontend`); Hook in
  `app/src/main/cpp/MelonInstance.cpp` `runFrame()` nach `nds->RunFrame()`. `EmulatorActivity.kt` hat eine
  Compose-Ebene; Controller-Eingaben gehen nur ans Spiel, wenn kein Overlay aktiv ist → PokéHub **nicht** in
  `EmulatorOverlayTracker` eintragen. `onPause()` pausiert → PokéHub bleibt in derselben Activity. Geöffnet per
  Pokéball-Taste (`Input.POKEHUB`, im Layout-Editor verschiebbar, auf Controller legbar).
- **CI** (`.github/workflows/main.yaml`): Push auf `master` → `assembleGitHubProdRelease` → Artifact `PokeHubEmu.apk`
  (≈ 13 min). Gibt es zu `versionName` noch keinen Tag, legt die CI ein **Release** an (Tag = Version, Text aus
  **`.github/pokehub-release.md`** – deutsch für den Freund, erscheint im Update-Dialog). Secrets `MELONDS_KEYSTORE`
  (Base64), `MELONDS_KEYSTORE_PASSWORD`, Alias `melonds`. Status ohne `gh`:
  `curl -s https://api.github.com/repos/NicoCzieczor/melonDS-android/actions/runs?per_page=3`.
  Link für den Freund: https://github.com/NicoCzieczor/melonDS-android/releases/latest.
- **In-App-Update** (gitHub-Flavor, `GitHubApi.kt`, `GitHubProdUpdatesRepository`): vergleicht den Tag von
  `releases/latest` mit der eigenen Version (`Version.fromAppVersionName`), prüft bei jedem App-Start (höchstens alle
  5 min) → `ProdUpdateAvailableDialog` → `GitHubUpdateInstallManager` (DownloadManager → PackageInstaller).
- **Keystore** `C:\dev\pokehub\keystore\pokehub-emu.jks` (nie ins Repo). Verloren = Freund kann keine Updates mehr
  installieren. **Entwicklerverifizierung** ab 2027 Pflicht → „Limited distribution“; vorher developer.android.com/developer-verification prüfen.
- **Werkzeuge:** SDK `C:\Users\Cziec\AppData\Local\Android\Sdk` (NDK 28.0.13004108, CMake 3.22.1, android-37),
  `local.properties` nicht in Git. Java = Android Studios `jbr` (Java 25), **nicht** das Oracle-JDK 23.
  `scripts/gradle.sh <tasks>`, `scripts/avd.sh shot <png> | tap x y | log | install [apk] | adb …` (setzt
  `MSYS_NO_PATHCONV=1` → lokale Pfade für `adb push` selbst mit `cygpath -w` umwandeln).
- **AVD „Pixel 8“** (API 37, x86_64) startet Nico selbst über den Device Manager (mein Start aus Git Bash hing).
  Testspiel-Kopien im AVD: `/sdcard/Download/PokeHub/` (Platin-Random + `W2-Run.nds/.sav`), dort als ROM-Ordner gewählt.
- **Upstream-Dateien mit CRLF** (z. B. `values-b+id/strings.xml`): nur mit dem Edit-Werkzeug ändern (`sed -i` macht
  LF → riesiger Diff), vorher `git ls-files --eol`. Config `core.safecrlf=false`.

---

## 8. Platin-Fachwissen

### 8.1 Pokémon-Datenstruktur (PK4)
Quelle: Hub `SaveViewer/pt-save.js` (nach PKHeX) – dort ist alles getestet.
- **Box 136 Byte (0x88)**, **Team 236 Byte (0xEC)** = Box-Teil + 100 Byte Kampfwerte. Kopf: `0x00` PID (u32),
  `0x04` Flags (u16), `0x06` **Prüfsumme** (u16).
- `0x08–0x87`: 4 Blöcke à 32 Byte, **verschlüsselt und gemischt**: LCG mit Startwert = Prüfsumme, pro u16
  `seed = seed * 0x41C64E6D + 0x6073`, `wert ^= seed >> 16`. Mischung `sv = (PID >> 13) & 31` → Tabelle
  `BLOCK_POSITION`. Prüfsumme = Summe aller u16 von `0x08–0x87` (entschlüsselt + entmischt) `& 0xFFFF`.
  Team-Zusatz `0x88–0xEB`: gleiche Verschlüsselung, Startwert = **PID**. Alles 0 = leerer Platz (vorher prüfen).

| Offset | Feld |
|---|---|
| 0x08 / 0x0A | Spezies (u16, 1–493) / Item |
| 0x0C / 0x0E | TID / SID |
| 0x10 | EXP (u32) |
| 0x14 / 0x15 / 0x17 | Freundschaft / Fähigkeit / Sprache |
| 0x18–0x1D | EVs |
| 0x28–0x2F | 4 Attacken · 0x30 AP · 0x34 AP-Plus |
| 0x38 | IVs (je 5 Bit) · **Bit 30 = Ei** · Bit 31 = hat Spitzname |
| 0x40 | Bit 0 Schicksalsbegegnung · Bits 1–2 Geschlecht (0 ♂, 1 ♀, 2 –) · Bits 3–7 Form |
| **0x44 / 0x46** | **Ei-Ort / Fangort (Platin-Feld)** |
| 0x48 | Spitzname: 11 × u16 im Gen-4-Zeichensatz, Ende `0xFFFF` |
| 0x5F / 0x68 | Herkunftsspiel / OT-Name (8 × u16) |
| 0x78 / 0x7B | Ei-Datum / Fangdatum (Jahr−2000, Monat, Tag) |
| **0x7E / 0x80** | **Ei-Ort / Fangort (DP-Feld)** |
| 0x82 / 0x83 | Pokérus / Ball (0x86 = HGSS-Ball; `max(0x83, 0x86)`) |
| 0x84 / 0x85 | Fanglevel (Bits 0–6), OT-Geschlecht (Bit 7) / Begegnungsart |
| **Team** 0x88 | Status (u32) · 0x8C Level · **0x8E KP** · 0x90 KP max · 0x92–0x9A Werte |

- **Fangort** = `u16@0x46` wenn ≠ 0, sonst `u16@0x80`; Ei-Ort analog `0x44`/`0x7E`. **Begegnungsort** für Nuzlocke/Soul
  Link = Ei-Ort falls vorhanden, sonst Fangort. Starter: Fangort 16 (Route 201) + Fanglevel 5 + kein Ei-Ort.
- Ortsnamen: Fangort-Nummer → `metLocations` (Bereiche 0/2000/3000). Shiny: `(TID ^ SID ^ PIDhi ^ PIDlo) < 8`.
- **Schlüssel eines Pokémon:** `PID-TID-SID` – PID hex (klein, ohne Nullen vorn), TID/SID dezimal, wie Hub
  `SoulLink.monKey` (z. B. `4fbba15c-13706-52857`). Bleibt bei Entwicklung, Umzug, Spitzname gleich.
- **Formen:** Form-Nummer 0x40 Bits 3–7; Daten haben Formen in Spiel-Reihenfolge (`forms[i].game == i + 1`),
  `GameData::formIndex()` übersetzt. Arceus „???“ steht in der Formen-Auswahl ganz unten.
- Getauscht (TID/SID ≠ Spieler) → nie automatisch verknüpfen.
- **Plausibilität Team-Eintrag:** Level 1–100, alle 6 Werte 1–999, KP ≤ KP max – ohne Basiswerte (Randomizer).

### 8.2 Spielstand (.sav, 512 KB)
- Zwei Partitionen à **0x40000**, das Spiel schreibt abwechselnd. **General-Block** ab Partitionsanfang (0xCF2C Byte),
  **Storage-Block** (PC) ab **0xCF2C** (0x121E4). Footer (0x14 Byte am Blockende): Spar-Zähler, Größe, Magic
  `0x20060623`, CRC16. Neuerer Block per Zähler, kaputt → älterer.
- General: Trainer `0x68`, **Team-Anzahl `0x9C`, Team `0xA0`** (6 × 236), Pokédex `0x1328`, Pension `0x1654`, Rivale `0x27E8`.
- Storage: 4 Byte Kopf, **18 Boxen × 30 × 136 Byte**, dann Boxnamen (18 × 40) und Hintergründe.

### 8.3 RAM
- Main-RAM 4 MB ab `0x02000000`; melonDS `nds->MainRAM[addr & nds->MainRAMMask]`. **Keine festen Adressen** (hängen
  von Sprache/Version ab, Platin legt dynamisch ab).
- Der **General-Block liegt 1:1 wie im Save** im RAM, Storage direkt dahinter (`blockBase = teamAdresse − 0xA0`) → alle
  Save-Offsets gelten auch im RAM. Pokémon im gleichen verschlüsselten Format.
- **Mehrere Kopien:** aktuelle, letzter Speicherstand, auf dem Titelbild nur **Ladepuffer** (beide Dateihälften, teils
  überschrieben). Live = die Kopie, deren Spielzeit läuft.
- **Kampf:** Das Spielstand-Team ändert sich im Kampf nie. Der Kampf legt eigene Team-Strukturen an (Kapazität 6,
  Anzahl, 6 × 236, ohne Trainer davor), eine läuft live mit → KP im Kampf von dort.
- **Zwischenstände:** Das Spiel entschlüsselt Box-Teil und Kampfwerte nacheinander und setzt dabei Flags @0x04 – jeder
  Teil kann offen oder verschlüsselt gelesen werden; Flags gehören nicht zum Inhalt.
- **Karte:** General `+0x1280` = `FieldOverworldState.player` (i32 Karte, Warp, x, z, Richtung), live. Karte = Nummer in
  pret `generated/map_headers.txt`; Ortsname der Karte = dieselbe Nummer wie der Fangort (Daten `maps[]`).
- **Kampf-Struktur** `FieldBattleDTO` (Heap): `+0x00` battleType (Bit 0 Trainer, 1 Doppel, 2 Link, 3 2vs2, 4 Tag,
  5 Safari, 6 KI-Partner, 8 Roamer, 9 Pal Park, 10 Fang-Tutorial; 0 = Wild einzeln), `+0x04` 4 Team-Zeiger (0 Spieler,
  1 Gegner, 2/3 Partner/2. Gegner), `+0x14` resultMask (im Kampf 0; 1 Sieg, 2 Niederlage, 4 gefangen, 5 geflohen,
  6 Gegner geflohen), `+0x18` 4 Trainer-IDs, `+0x158` Ortsname, `+0x15C` Karte, `+0x190` battleStatusMask (Bit 1
  Honigbaum, 3 Legendär/Static, 6 Giratina). **Wildes Pokémon hat die TID/SID des Spielers** (Schlüssel = späterer
  Fang-Schlüssel). Kampf läuft = Gegner-Team zweimal im RAM; danach bleibt die Struktur als Rest liegen. Statics ohne
  Legendär-Bit: nur Rotom und Kryppuk (zählen wie normale Wildkämpfe).

### 8.4 Flags, Variablen, Story-Marker
- General-Block (Save und RAM): **Variablen ab `0xDAC`** (u16, Index = Nr − 0x4000, 288 Stück), **Flags ab `0xFEC`**
  (Bit n = Byte `0xFEC + n/8`, Bit `n % 8`). Nummern aus pret `generated/vars_flags.txt` (Kopie im Cache).
- Normale Trainer: Flag „besiegt“ = `0x550 + Trainer-ID`. **Story-Kämpfe setzen es nicht** → je Kampf ein Marker
  („Var ≥ Wert“ oder Flag), den das Skript nur nach dem Sieg setzt – definiert in `gen-data-pt.mjs` (`fights[].done`),
  ausgewertet in `fightsDoneFrom`. Herleitung und Tabelle: Archiv G (alt 8.4).
- Arenen nur über Orden; Rivale Route 201 = Team vorhanden. **Top-Vier-Flags löscht das Spiel beim Betreten des
  Liga-Centers** → nach einer Niederlage geht es wieder bei der ersten los; nach dem Champ zählt `gameClear`.

### 8.5 Schwarz 2 / Weiß 2 (Gen 5)
Quellen: PKHeX (`PK5.cs`, `SAV5B2W2.cs`, `SaveBlockAccessor5B2W2.cs`; Teil-Klon im Cache), Decomp `pokebw2`
(`fuddlesworth/pokebw2`, Cache). Spielstand gegen PKHeX.Core prüfbar (`check-save5.mjs`, 11).
- **PK5** = PK4-Aufbau (Verschlüsselung, Sortierung, Prüfsumme, Box-Teil 136 Byte, Kampfwerte an denselben Stellen),
  Team **220 Byte**. Anders: **Wesen eigenes Feld 0x41**, **0x42 Bit 0 = versteckte Fähigkeit**; Orte nur 0x7E/0x80;
  Ball nur 0x83 (1–16 wie Items, 17–24 = Items 492–499, 25 = Traumball 576); Texte **UTF-16** (♂/♀ = 0x246D/0x246E);
  Arten bis 649.
- **.sav:** **Hauptkopie bei 0, Sicherung bei 0x26000**. Je Kopie 73 Blöcke an festen Stellen, hinter jedem 4 Byte
  (u16 Spar-Zähler, u16 CRC16), bei **0x25F00** Tabelle aller Block-CRCs, Fußzeile **0x25F94** (Zähler, Größe
  `0x25FA4`, Magic `0x31053527`, CRC der Tabelle). Laden wie das Spiel (`readSaveFileB2W2`).
- **Blöcke:** 0 Boxen-Kopf (aktuelle Box @0, Namen @4 je 0x28, Hintergründe @0x3C4), **Box n bei 0x400 + n × 0x1000**,
  25 Beutel 0x18400, **26 Team 0x18E00** (u32 6, u32 Anzahl, 6 × 220), **27 Trainer 0x19400** (Name @4, TID @0x14, SID
  @0x16, Sprache @0x1E, Edition @0x1F – 22 W2, 23 S2 –, Geschlecht @0x21, Spielzeit @0x24), 28 Position 0x19500 (Zone
  u16 @0x80), **45 EventWork 0x1FF00**, **50 Pension 0x20D00**, **52 Geld/Orden 0x21100** (Orden-Bits @4), 66 Rivale
  0x23B00 (Name @0xA4). Vollständige Liste: PKHeX `SaveBlockAccessor5B2W2.cs`.
- **Flags/Variablen** (Block 45): 431 × u16 Variablen ab Nr. 0x4000, Flags ab `+0x35E` (= `0x2025E`). Nummern aus pokebw2
  `generated/flags.txt`/`vars.txt` (Aufzählung, jede Zeile +1). `EVENT_FLAG_GAME_CLEARED` **0x960**, Liga 0x967 Anissa,
  0x968 Astor, 0x969 Eugen, 0x96A Kattlea (Liga-Eingang löscht sie). `BEAT_*`-Arena-Flags taugen nicht als Marker.
  Normaler Trainer besiegt → Trainer-Flag (z. B. 0x6A0).
- **Story-Marker:** Arenen = Orden, Top Vier = Liga-Flags, Lilia = `GAME_CLEARED`, Rivale 1 = Team; alle anderen über
  die Zustands-Variable des Orts („≥ min“, nur nach dem Sieg gesetzt) – Liste in `gen-data-b2w2.mjs` (STORY), der
  Generator prüft alle Schreibstellen. Reihenfolge: … Lysander → vereiste Twindrake City (Violaceus, Finstertyp) →
  Benson → Fregatte (Achromas) → G-Cis → Siegesstraße → Liga.
- **Decomp-Skripte lesen:** `VMJumpIf CMP_STACK, L` springt, wenn die Bedingung **nicht** gilt (`script_command_vm.c`).
  `CallTrainerLose` = Niederlage → `VM_Halt`, alles danach läuft nur nach einem Sieg. Variablen schreiben
  `WorkSetConst`/`WorkAdd`. Versionsweichen (`GameGetVersion`, 22 W2 / 23 S2) betreffen in Story-Skripten nur Aussehen
  und Positionen.
- **RAM** (an Nicos Dumps bestätigt, Details Archiv E). Anders als Platin:
  - **SaveData** (Heap): u32 0, 0x26000, 0x26000, Magic `0x31053527`, …, +0x28 Spar-Zähler, +0x30 saveSize 0x25FA4,
    **+0x34 `data*`** → der eine Live-Spielstand in Datei-Layout (schon auf dem Titelbild). Live darin: Team (KP erst
    nach dem Kampf), Boxen, Beutel, EventWork. **Nicht** live: Spielzeit, Position, PlayerInfo (GameData hält Kopien).
  - **GameData** (0x318 Byte, erst nach „Weiter“/„Neues Spiel“): +0 SaveControl*, **+0x114 eigener Spieler** (u16
    **Zone**), **+0x190 bag\* = data + 0x18400, +0x194 party\* = data + 0x18E00** (Erkennungsmerkmal), **+0x2F0
    PlayTime\*** → {u16 h, u8 m, u8 s} = laufende Spielzeit. Beim Herauskopieren setzt das Modul Spielzeit und Zone
    dort ein, wo das Spiel sie beim Speichern ablegt. Zone = Zeile − 2 in pokebw2 `generated/zones.txt`, Ortsname über
    `res/field/zones/<zone>.json` `place`.
  - Weitere Spielstand-Reste (nach „Weiter“, Fußzeile ohne Team) sind nie live – über SaveData→data gibt es kein Raten.
  - **Kampf:** `BattleSetup` (Heap, nur während des Kampfs): +0 Art, +0x12 Zone, **+0x24 party\*[4]** (0 Spieler,
    1 Gegner), **+0x70 GameData\*** (Erkennung), +0x9C Flags (Angeln, Legendär, Wanderer, dunkles Gras …), **+0xA8
    Ergebnis** (0 Niederlage, 1 Sieg – steht schon im Kampf auf 1 –, 2 Remis, 3 Flucht, 4 Gegner flieht, 5 Fang),
    +0xAC gefangener Platz. **Live-KP in den `BattleMon`s** (0x1F8 Byte, Abstand 0x224): +0 `PartyPkm*`, +0xC Art,
    +0xE KP max, **+0x10 KP**, +0x18 Level – nur gelten lassen, solange ein BattleSetup da ist. Nach dem Kampf
    übernimmt der Spielstand das Ergebnis → Tod wie bei Platin.
- **ROM** (`core/rom_data`): Archive als Pfad `a/<H>/<Z>/<E>`: 16 Personal, 18 Level-Attacken, 19 Entwicklungen,
  21 Attacken, 127 wilde Pokémon (je ROM die eigene Edition).
- **Editionen:** S2 (`IRE`) und W2 (`IRD`) teilen Modul, Daten, Story und Marker; wilde Pokémon unterscheiden sich in
  74 Tabellen → Daten mit Feld `v`, die App behält nur die geladene Edition. Schwarz 2 ist ungetestet (keine ROM).

### 8.6 Omega Rubin / Alpha Saphir (Gen 6, 3DS)
Quellen: PKHeX (`PK6.cs`, `SAV6AO`, `SaveBlockAccessor6AO`), Hub `oras-save.js`; kein Decomp. RAM an Nicos Dumps
(`azahar/fixtures/oras-*.ram3ds`, Werkzeug `nuzlocke_check <oras.json> scan6 <dump> [hex|blocks|diff16|pt]`).
- **PK6** (gegen PKHeX geprüft): 232/260 Byte, Blöcke à 56, Startwert + Sortierung aus der EC (0x00), Kampfwerte auch
  mit EC; PID 0x18, Wesen 0x1C, 0x1D Schicksal/Geschlecht/Form, EVs 0x1E, Attacken 0x5A, IVs 0x74, Name 0x40, OT 0xB0
  (UTF-16, ♂/♀ = 0xE08E/F, Ende 0), Ei-/Fangdatum 0xD1/0xD4, Ei-/Fangort 0xD8/0xDA, Ball 0xDC, Fanglevel 0xDD, Team:
  Status 0xE8, Level 0xEC, KP 0xF0, Werte 0xF2. Shiny XOR < 16. Starter-Fangort 204 (Route 101).
- **„main“** 0x76000, eine Kopie, 58 Blöcke (je auf 0x200), Verzeichnis ab 0x75E00 (BEEF @+0x10, je Block Länge/Nr./
  CRC16 wie Gen 4). Trainer 0x14000 (TID, SID, Edition @4: 26 AS/27 OR, Name @0x48), Team 0x14200 (Anzahl @+6×260),
  Spielzeit 0x1800, Geld/Orden 0x4208/0x420C, Boxnamen 0x4400, Zone 0x1402, Pension 0x1BC00 (2 × 0x1F0, je 2 Plätze),
  Boxen 0x33000 (31 × 30 × 232). Daten: Namen aus Hub `data-oras.js`, Werte aus PKHeX `personal_ao`, Formen `form_order`.
- **RAM** = Heap 0x08000000–0x08DEFFFF (lückenlos). Adressen bei Nicos OR über Neustarts gleich (Spielstand-Objekt
  0x08C6A9A8), trotzdem per Signatur suchen (AS/andere Version). Heap-Blöcke: 0x30 Byte Kopf (u32 0x5544, Größe,
  vorher*, nachher*, …), C++-Objekte beginnen mit vtable (0x005Exxxx – nie als Erkennung benutzen).
  - **SaveData:** vtable, +4 Footer-Objekt*, ab +8 die 58 Block-Objekte hintereinander. Footer-Objekt = vtable, 0, dann
    die letzten 0x200 Byte der Datei (**„BEEF“ mit Verzeichnis**, Nr. 0–57). **Zeigertabelle der Block-Objekte bei
    BEEF − 0x130.** Daten ab Objekt **+4**, bei Blöcken 3, 7, 11, 17, 35, 38, 54, 55 ab **+8** (per CRC geprüft; Block
    10 = Figuren auf der Karte, passt nie, unwichtig). Schon auf dem Titelbild geladen (= Datei).
  - **Live** in den Blöcken: Boxen (56), EventWork (19), Pokédex (20) … **Nicht live** (nur beim Speichern): **Team (18),
    Spielzeit (6), Ort (4)** → die kommen aus GameData.
  - **GameData** (eigener Heap-Block direkt vor SaveData): +0 SaveData*, **+0x14 PokeParty***, **+0x18 PlayTime-Objekt***
    (vtable, dann {u16 h, u8 m, u8 s}, läuft live, steht auf dem Titelbild), **+0x42 u16 Zone** (live; auch +0x124).
    Zone → Ortsname fehlt noch (zonedata der ROM; Kampf in Granithöhle = Zone 0x4E, Fangort 280). **Titelbild:**
    Live-Spielzeit = gespeicherte (Block 6) → `canTick` false, kein Run (auch nach Neustart).
  - **PokeParty** = 6 × PokemonParam* + u8 Anzahl. **PokemonParam** (Abstand 0x1E4): vtable, **+4 → PK6-Box-Teil**
    (232 B, verschlüsselt), **+8 → Kampfwerte** (28 B = PK6 0xE8–0x103, verschlüsselt mit EC), live (KP nach dem Kampf).
  - **Kampf:** BattleSetup (Heap, 0x2B0 B; an 9 Dumps): +0x10 Zustand (1 läuft, 2 vorbei), **+0x30 1 = Trainer**,
    **+0x4A u16 Ort als Fangort-Nummer** (280 Granithöhle, 210 Route 104, 214 Route 106 → Begegnungen brauchen keine
    Zonen-Daten), **+0x7C eigenes PokeParty*, +0x80 Gegner-PokeParty*, +0x8C MyStatus-Objekt***, +0xA0 Trainer-Daten*
    (+8 = 720, ID? ungeprüft), +0xAC GameData*, +0xB0 MyItem-Objekt* (Erkennung: +0x8C/+0xAC/+0xB0), +0x148 Preisgeld?,
    **+0x14C u8 Ergebnis** wie S2/W2 (0 Niederlage, 1 Sieg – im Kampf schon 1 –, 3 Flucht, 5 Fang; 2/4 ungesehen).
    Nach dem Kampf: ORAS räumt erst die BattleMons ab, kopiert dann die neuen KP ins Live-Team (`Locator::heldBattle`
    überbrückt diese Lücke, solange `BattleSetup` noch steht und das Live-Team unverändert ist), nullt dann die
    Team-Zeiger (Ergebnis steht schon in `+0x14C`, Zustand noch 1 → `findBattleSetups` zählt Zustand 1 **und** 2 bei
    Zeiger = 0 als Rest) und setzt erst ~0,5–1 s später Zustand 2. Rest bleibt bis zum nächsten Kampf liegen. Stelle
    wechselt (Wild 0x08803BA4, Trainer 0x08803C04). Kampf legt 3 eigene PokeParty-Kopien an.
    Wildes Pokémon hat TID/SID des Spielers. Horde = wild mit ≥ 2 Gegnern → vorläufig `DOUBLES` (Regeln Phase 6);
    Statics/Legendäre, Trainer-Doppel: noch kein Merkmal bekannt.
    **Live-KP in BattleMons** (wie S2/W2): +0 PokemonParam* (Kampf-Kopie), +0xC Art, +0xE KP max, +0x10 KP, +0x18
    Level; zwei Sätze, Zeigerliste im Kampfsystem (6 eigene, Anzahl, Gegner). K.O. = KP 0 dort, danach im Live-Team.
- **Kern (`game_oras`, Phase 4 Teil 2):** `findParties` = Live-PokeParty (+ im Kampf die zwei BattleSetup-Teams),
  `SaveCandidate` offset = SaveData, aux = GameData; `cutSave` baut „main“ (58 Blöcke + Footer) und setzt Team,
  Spielzeit, Zone ein → `readSaveORAS`. `GameModule::livePartyOffset`/`ramBase` (neu). **Merkzettel** (gemerktes
  SaveData/GameData, mit Mutex, voll geprüft vor Gebrauch) – sonst 6–7 Heap-Suchen je Lesevorgang (≈ 30 ms statt ≈ 5).

---

## 9. Erkennungslogik (locator, tracker)

**Finden** (Spielstand liegt 1:1 im RAM):
1. Bei jedem Lesen alle Team-Strukturen suchen („Kapazität 6, Anzahl 1–6“, dahinter gültige Team-Pokémon).
2. **Spielstand-Kopie** = Team-Struktur mit passendem Trainer davor und plausibler Spielzeit; Boxen/Pension an festen
   Abständen (S2/W2: über SaveData→data, 8.5).
3. **Live** = Kopie, deren Spielzeit sich zuletzt bewegt hat; kurz ungültig → nicht auf eine ältere wechseln.
4. **Team zusammensetzen:** je Schlüssel die zuletzt geänderte Kopie (im Kampf die Kampf-Kopie); liegengebliebene
   Kopien gewinnen nie.
5. Neuer Stand gilt erst, wenn er **zweimal gleich** gelesen wurde.
6. Der Run zählt nur, wenn die Spielzeit läuft (`Locator::runSave()`, nie `save()`) – nie der Ladepuffer.

**Ereignisse** (alter ↔ neuer Abzug, Schlüssel `PID-TID-SID`; jedes als Zeile in `events.jsonl`):
| Ereignis | Erkennung |
|---|---|
| Fang | neuer Schlüssel (Team, Box, Pension), kein Ei, eigene TID/SID → Fangort, Level, Ball, Datum |
| Geschenk/Tausch | fremde TID/SID oder Geschenk-Ort → nicht als Fang |
| Ei / geschlüpft | Ei-Bit gesetzt / verschwindet beim selben Schlüssel |
| **Tod** | Team-Pokémon KP > 0 → **0**; im Run gespeichert, ab dann immer tot (von Hand zurücknehmbar) |
| Entwicklung | gleicher Schlüssel, andere Spezies (in gesperrte Art → „falsch entwickelt“ = tot, 10.1) |
| Verschwunden | Schlüssel überall weg **≥ 30 s Spielzeit** (PC-Cursor!) |
| Level-Cap | Team-Level > Cap des nächsten Pflichtkampfs → Level orange „▲“ |

Beim ersten Start eines Runs nichts als Fang melden, sondern den Ist-Stand übernehmen (Grundstand). Die App erzwingt
keine Regeln (Gentlemen's Agreement), sie zeichnet auf und zeigt an.

---

## 10. Soul Link & Duo

**Paarbildung** (Port von Hub `SaveViewer/soul-link.js`, Tests dort):
- Gleicher Begegnungsort auf beiden Seiten = Paar. Je ein Fang → „sicher“; mehrere → nach Fangdatum, dann Fanglevel
  → „zu prüfen“. Getauschte nie automatisch. Paare nur, wenn beide **dasselbe Spiel** spielen (S2 + W2 = „b2w2“).
- Pins je Schlüssel: `pins[key] = partnerKey` (beide Richtungen), `null` = bewusst ohne, `'x'` = ignoriert.
  „Fixes“: Regelverstoß festlegen, gilt nur, solange beide Status unverändert sind.
- **Tod = Tod (08.12.2026):** Stirbt einer, ist das Paar sofort tot; jede App trägt den Tod ihres Pokémon selbst ein
  („Soul Link (Partner gestorben)“). Nimmt der Partner seinen Tod zurück, lebt es wieder; ein von Hand
  zurückgenommener Soul-Link-Tod bleibt so. Zurücknehmen/als tot markieren geht in der Paar-Schublade und gilt für
  **beide** (das des Partners per Auftrag an seine App). Zurückstellen gibt auch das gesperrte Gegenstück frei.
- **Hinweis am Pokémon:** Team-Pokémon ohne Partner bzw. mit Partner nicht im Team → oranger Rand + Schildchen.
- **Shiny-Link:** Ein Shiny darf frei mit jedem Pokémon gelinkt werden, danach ist der Link **fest**. Er nimmt dem
  Ziel seinen Partner nicht weg (Ziel hat zwei Partner); **Tod als Kette** (jedes Paar teilt sein Schicksal). Ist das
  Ziel im Team, muss **genau einer** seiner Partner im Team sein (keiner → „Partner nicht im Team“, beide → „nur einer
  darf ins Team“).
- **Verschwunden ≠ Verlust (04.12.2026):** Ein freigelassenes Pokémon heißt fast immer „Link kam nicht zustande“ oder
  „Doppeltes“ → nie als Partner-Tod werten, Paar nicht bilden bzw. auflösen; bei der Paarbildung aussortieren.

**Duo-Sync** – eigenes Format, Duo-Seite in beiden Apps, Hub-Website bleibt unverändert (07.12.2026). App-Sessions nie
mit der Website teilen (Stand mit `app: "pokehub-emu"`, Website-Sessions beim Beitreten ablehnen). KP laufen auch im
Kampf live mit.
- Backend = Supabase-Projekt des Hubs (`supabase/duo-setup.sql`, URL + `anon`-Key öffentlich in Hub `Duo/main.js`):
  Tabellen `duo_sessions` (Code, `state` jsonb ≤ 300 000 Byte, `rev`), `duo_members` (anonym, Platz 1/2), RLS; RPCs
  `duo_create_session`, `duo_join_session` (`p_takeover` nach 2 min), `duo_save_state(p_session, p_state, p_rev)`
  (nur bei passender `rev`, sonst aktueller Stand zum Zusammenführen), `duo_touch`, `duo_leave_session`.
- **`core/duo_client`:** Plattform führt nur `takeRequests()` aus (HTTP, WebSocket) und meldet `httpDone`/`ws…`/
  `tick(Unix-ms)` zurück. Auth `POST /auth/v1/signup`, Auffrischen 5 min vor Ablauf (Refresh-Token rotiert → sofort in
  die Datei); RPCs `POST /rest/v1/rpc/<name>`; Realtime `wss://…/realtime/v1/websocket` (Phoenix), Kanal
  `realtime:pokehub-duo-<id>`, Heartbeat alle 25 s; Broadcast `live` = `{slot, battle, party: [{key, hp, maxHp,
  status, lv}]}`. Speichern: echte Änderung nach 2 s, nur KP/Status spätestens nach 30 s, Pins nach 0,4 s.
- Netz: Desktop Qt WebSockets (`PokeHubDuo`), Android OkHttp (`DuoTransport`). Nie im Emu-Thread.
- Supabase/Cloudflare antwortet zeitweise mit **526** → wie „kein Netz“ behandeln; Erstellen/Beitreten 2× still wiederholen.

### 10.1 Begegnungen & gesperrte Familien (Regeln von Nico und Freund, 07.12.2026)
Die App **zeigt an, erzwingt nichts**.
- **Begegnung = nur die erste pro Ort.** Spätere Wildkämpfe dort sind egal.
- **Verpasst** (geflohen, besiegt, weggelaufen) **oder gefangen** → die **ganze Entwicklungsreihe ist gesperrt**, für
  immer. **Gilt im Soul Link für beide.**
- **Reroll (Dupes-Klausel):** Ist die Erstbegegnung eine gesperrte Familie, zählt sie nicht – die nächste dort zählt.
- **Verzweigte Familien** (Trasla, Schneppke, Burmy, Myrapla, Duflor, Quapsel, Flegmon, Nincada, Rabauz, Perlu):
  Stirbt oder flieht der Stamm, sind Stamm + Zwischenstufen weg; von den Endzweigen darf man danach noch **genau
  einen** fangen, **wer zuerst kommt, mahlt zuerst** (Rabauz: zwei bleiben offen). Entwickelt sich der Stamm und
  stirbt dann → ganze Familie weg. Trasla gefangen und lebt → wildes Galagladi/Guardevoir = Dupe. Verpasste Endstufe
  → ganze Reihe weg (Ausnahme nur für den Stamm).
- **Evoli:** Fang einer Entwicklung sperrt nur diese; entwickeltes Evoli stirbt → nur diese Entwicklung weg. **Stirbt
  oder flieht Evoli, dreht die App ein Glücksrad** unter den noch offenen Entwicklungen (im Duo gleiches Ergebnis).
  Evoli darf man wieder fangen, solange eine Entwicklung offen ist.
- **Falsch entwickelt** (in eine gesperrte Art) → **direkt tot**, Partner auch, von Hand zurücknehmbar
  (`wrongEvolution`; ist die alte Art aus demselben Grund gesperrt, zählt es nicht). `wrongEvoText` erklärt später,
  was los war.
- Familien aus den **Originaldaten** (Entwicklungsziele sind bei beiden Spielern nicht randomisiert, nur die Methoden).
  Zweige aus den Daten erkennen, nicht von Hand auflisten.
- **Ausnahmen beim Erhalten:** Statics, Geschenke, Eier, Honigbäume, **verborgene Lichtungen** (S2/W2, Zone 518) –
  darf man immer annehmen, sie sperren beim Erhalten nichts. **Stirbt so ein Pokémon, ist die Reihe trotzdem weg.**
- **Shinys** darf man immer fangen; Shiny als Erstbegegnung zählt („Pech und Glück zugleich“), Partner steht dann fest.
- **Doppelkämpfe & Horden (ORAS)** (zwei Wilde, auch dunkles Gras; 5 Wilde in ORAS) zählen nicht – die erste Einzel-Begegnung später zählt.
- Großmoor = ein Ort. Rotom/Kryppuk zählen normal. S2/W2-Phänomene (rauschendes Gras, Staub, Blasen, Schatten) zählen
  normal. Pokéradar und ORAS-DexNav benutzen sie nicht. ORAS-Orte, Statics, Geschenke & Eier genau wie Platin/S2/W2 (1 Fangort = 1 Ort; Static-RAM-Flag in ORAS noch ohne Dump).
- Overlay **subtil** (Nico): kein Aufpoppen bei jedem Wildkampf, höchstens bei der Erstbegegnung eines neuen Orts.

---

## 11. Werkzeuge & Vorgehen

1. **Fixtures statt Rätselraten:** Nico legt an markanten Stellen Dumps an (sprechend benannt), liegen in
   `melonDS/fixtures/` (nicht in Git).
2. **Entwickler-Menü (Windows):** „RAM-Dump speichern“ (fragt nur nach dem Namen → `fixtures/<name>.bin`), „Log
   anzeigen“, „Live-Spielstand…“ (Adresse, Kopien, Team mit KP, Boxen, Lesedauer), **„Mitschnitt (Kämpfe, Story)“**
   (`core/recorder`, bisher S2/W2): Nico spielt einfach, Log + Auto-Dumps zeigen Kampf-Struktur, Fang und
   Flag-/Variablen-Änderungen. Jeder Start aus. Noch nicht gebaut: RAM-Snapshot A/B + Diff wie Cheat Engine.
3. **Tests ohne Emulator** in `nuzlocke_check` (eigene `expect`-Prüfungen, Liste in 15 „Werkzeuge“). Netz-Protokolle
   genauso: `duoclient-test` gegen nachgebauten Supabase-Server, echt über `duo-pipe` + `tools/pokehub/duo-partner.mjs`.
4. **Gegenproben:** Hub-Logik lädt in Node (`pt-save.js` UMD, `data-pt.js` per `vm`) → gleiche Datei mit Node und C++
   dekodieren und vergleichen. Gen 5 gegen PKHeX.Core: `tools/pokehub/pkhex-dump` (C#, .NET 10 im Cache) +
   `check-save5.mjs` (auch Zufalls-Spielstände).
5. **Datentabellen nur generieren** (`tools/pokehub/README.md`), nie abtippen. C++ und Kotlin lesen dieselbe Datei.
6. Eingebaute melonDS-Werkzeuge: „RAM search“, GDB-Stub (`ENABLE_GDBSTUB`) – nur falls Dumps nicht reichen.
7. **Bei großen Schritten erst planen** (Plan zeigen, dann umsetzen). Im melonDS-Code gezielt suchen statt ganze Dateien lesen.
8. Nicht kaputtoptimieren: erst messen.
9. Ideen (nicht gebaut, Archiv G): Headless-Runner (Kern ohne Oberfläche, Savestate laden, dumpen), Test-ROM mit mehr Shinys.

---

## 12. Stolperfallen

- Das Spiel hat **mehrere Kopien** des Teams im RAM – nie die erstbeste nehmen. Im Kampf ist das Spielstand-Team veraltet.
- **Ladepuffer auf dem Titelbild** können ältere Boxen haben → nie als Grundstand. Der Run bekommt nur `runSave()`.
- Pokémon-Center heilt → Tod nie aus dem aktuellen RAM ableiten, sondern aus `run_state`.
- Savestates sind an die melonDS-Version gebunden → Dumps (`.bin`) sind robuster.
- **Testspiel und Nicos echter Platin-Run haben denselben Trainer** → dieselbe Run-Datei. Nico testet mit
  `scripts\start-pokehub-test.cmd` (APPDATA = `local/appdata`), ich mit `SHOT_APPDATA=…`. Gilt auch für Duo-Tests
  (sonst landet ein Soul-Link-Tod in Nicos echtem Run).
- **`nuzlocke_check.exe` braucht die MSYS2-DLLs** – aus Git Bash ok, aus PowerShell stumm `0xC0000135` (PATH ergänzen).
- **Mutex in `duo::Host` ist nicht rekursiv:** Methoden, die sie selbst sperren, nie aus einem gesperrten Block
  aufrufen → Duo-Thread hängt, Oberfläche friert ein (ANR auf Android passiert).
- **Kern muss auch mit clang (NDK) bauen** (z. B. kein `int` → `double` in `{…}`). Schnellprüfung ohne Gradle:
  `for f in src/nuzlocke/core/*.cpp; do $NDK/bin/clang++.exe --target=x86_64-none-linux-android24 --sysroot=$NDK/sysroot
  -std=c++17 -fsyntax-only -Isrc -DANDROID $f; done` mit
  `NDK=/c/Users/Cziec/AppData/Local/Android/Sdk/ndk/28.0.13004108/toolchains/llvm/prebuilt/windows-x86_64`.
- **Keine QML-`Shortcut`s im PokéHub-Fenster** (transient zum Spielfenster → Tasten „mehrdeutig“) – Tasten per
  Event-Filter in `PokeHubPanel`.
- **Vor jedem Commit `git status` lesen, nie blind `git add -A`** (einmal `common/bin/` der Java-Erweiterung mitcommittet).
- **GitHub schaltet Workflows in Forks ab:** Push ohne CI-Lauf → Actions-Tab ansehen (Nico schaltet an), nicht weiter pushen.
- `runToJson` speichert das Protokoll **nicht** (steht in `.events.jsonl`) – in Tests nicht `log.back()` nach dem Laden.
- Echte NUL-Bytes im Quelltext nie per `sed` reparieren, sondern per Skript.
- Tasten per Skript (`SendKeys`): vorher kurz Alt drücken, sonst verweigert Windows `SetForegroundWindow`; Nico warnen.
- **C++:** In Kern-Headern, die Qt einbindet, keine Namen `slots`, `signals`, `emit`, `foreach` (Qt-Makros).
- **Azahar-Pre-Commit-Hook** lehnt Leerzeichen am Zeilenende und Tabs in `src/` ab (auch in der Kern-Kopie) → an der
  Quelle im melonDS-Fork korrigieren und neu kopieren, nie `--no-verify`.
- In `views` gleichnamige Kern-Funktionen → Aufrufe mit `views::`/`nuzlocke::` schreiben (ADL, „ambiguous“).

---

## 13. Pokémon Hub als Referenz (`C:\Users\Cziec\Dateien\PokemonHub-PWA`)

Viel ist dort gelöst und getestet (`node --test "tests/*.test.*"`). Zuerst dort nachsehen. **Hub nicht verändern**,
außer Nico will es ausdrücklich.

| Datei | Inhalt |
|---|---|
| `SaveViewer/pt-save.js`, `hub-save.js`, `data-pt.js` | Platin-Save, PK4, Blockwahl, CRC16, `locName()`, Starter; generierte Daten |
| `SaveViewer/oras-save.js`, `data-oras.js` | ORAS-Spielstand lesen, ORAS-Daten (Vorlage für den nächsten Block) |
| `SaveViewer/soul-link.js` | Soul-Link-Paarbildung, Pins, Fixes |
| `Duo/shared-state.js`, `Duo/main.js`, `supabase/duo-setup.sql` | Web-Duo, Supabase-Client und -Backend |
| `Duo/level-caps.js` | Level-Caps je Spiel (Reihenfolge, Typen) |
| `locations.js`, `Rules/`, `Bosse/` | Routenlisten, Regeln, Boss-Daten (Platin) |
| `PokemonInfo/`, `Typrechner/`, `Catchrate/`, `DamageCalc/` | Vorlagen der Seiten (Formeln, Texte) |

`LiveTest/live-mem.js`, `live-diff.js` und Tests sind aus dem Hub gelöscht – lesen mit
`git -C C:/Users/Cziec/Dateien/PokemonHub-PWA show 41aeb58:LiveTest/live-mem.js`. Nicht zurückholen.

---

## 14. Roadmap

- **Platin:** Phasen 0–8 fertig (Emulator, Gerüst, Seiten, RAM, Ereignisse, Run-Seite + Story-Marker, Android,
  Duo, Begegnungen; Release 0.8.0). Details: Archiv C.
- **S2/W2:** Phasen 1–8 fertig (Kern modular, Daten, PK5/Spielstand, RAM, Live, Run-Seite, ROM-Daten, Android 0.9.0),
  dann Begegnungen (0.9.1) und Story-Marker. Details: Archiv C/B.
- **Offen beim Freund:** 6i Abnahme der Android-App, 7f Duo-Abnahme mit echten Spielständen – warten auf ihn.
- **Aktueller Block: ORAS** (Azahar-Fork, Phasen unter 15 „Mehrere Spiele“ → ORAS-Plan). Danach nach Bedarf:
  weitere Spiele, Overlay, weitere Seiten.
- **Prioritäten (Nico, 15.12.2026):** Erst die **Hauptfunktionen** – Team live, Tod/Fang/Verlauf, Begegnungen,
  **Duo** – auf Windows **und** Android, damit Nico und Freund den ORAS-Run starten können (Freund fragt oft).
  **Schaden, Typen, Fangrate ganz nach hinten**, ebenso Pokédex und ROM-Daten. Seiten, die ein Spiel noch nicht kann,
  auf der Startseite ausblenden statt halb anzeigen.

---

## 15. Aktueller Stand (am Ende jeder Session aktualisieren)

### Kurz (Übergabe für die nächste Session)
- **Stand 16.12.2026: ORAS – Phase 8 von 10 (Android-App für ORAS) komplett fertig & gepusht (`d88a21902`) → Meilenstein: ORAS-Run kann starten! Nächster Schritt: Phase 9 von 10 (Run-Seite: Orden, Level-Caps, Bosse).**
  - Phase 8 Teil 4 (`d88a21902`, Feinschliff `a68087429`, Branding & Design `f1a2c5887`): adaptives 3DS-Spielkarten-Icon (`pokehub3ds_launcher_*` + `ic_launcher.xml`, 3DS-Nase + Rubin-Gold-Saphir-Verlauf, optisch zentriert), dunkler PokéHub-Splash-Screen (`pokehub_splash.xml` + `themes.xml`), alle In-App-Logos & Statusleisten-Icon ersetzt (`pokehub3ds_logo.xml`, `pokehub3ds_ic_notification.xml`), gesamtes App-Design standardmäßig im dunklen PokéHub-Navy mit Cyan/Rubin-Akzenten & abgerundeten 16dp-Karten (`ThemeUtil.DEFAULT_THEME_MODE = MODE_NIGHT_YES`, `values-night/citra_colors.xml`, `card_home_option.xml`, `card_game.xml`), feste Version `pokehubVersion = "0.1.1"` + `-PpokehubArm64Only=true` für schnelle/schlanke arm64-Release-APKs, In-App-Updater (`PokeHubUpdater.kt` in `MainActivity`, prüft `NicoCzieczor/azahar` `releases/latest` per OkHttp + DownloadManager + PackageInstaller), eigene Release-CI (`.github/workflows/pokehub-android.yml` mit gleichen Secrets `MELONDS_KEYSTORE` / `MELONDS_KEYSTORE_PASSWORD` wie `melonDS-android`, `.github/pokehub-release.md`; Upstream-Workflows entfernt). Release **PokéHub 3DS 0.1.1** angestoßen.
  - Phase 8 Teil 3 (`d173cd741`): `RoutesPage` + `EncounterBadge` (66 ORAS-Routen, Horden), `DuoTransport` (OkHttp HTTP + Phoenix-WS, Lebenszyklus in `EmulationActivity`), `DuoPage` & `DuoLinks` direkt mit Phase-7-Feinschliff (eigenes Team standardmäßig eingeklappt, Variante-A-Schublade mit HOME-Sprite, Live-KP neben Typen, Fähigkeit/Item/Wesen+Wirkung, 4 Attacken). Live Windows ↔ Android AVD von Nico erfolgreich getestet (doppelter Link im Test nur, weil beide denselben Klon-Spielstand „Stelltgeein“ geladen hatten).
  - Phase 8 Teil 2 (`5bb558c4f`): Jetpack Compose (Material 2) + Coil-Compose + OkHttp in Azahar-Android aktiviert, Vollbild-Overlay (`ComposeView`) in `EmulationFragment` (Spiel läuft weiter, Zurück-Geste schließt erst PokéHub), Pokéball-Taste im `InputOverlay` (`buttonToggle17`, verschiebbar) + Menüeintrag oben im In-Game-Menü, Gen-6-Fee-Farbe/-Icon, `MonSprite` für HOME-Renderbilder mit ORAS-Rückfall, Startseite (blendet unfertige Seiten aus), `TeamPage` & `HistoryPage`. Auf AVD von Nico abgenommen.
  - Phase 8 Teil 1 (`713fc1d22`): `PokeHubAndroid3ds` + `PokeHubJNI` (33 JNI-Symbole, direkt in `citra-android`), `pokehub3ds::install(system)` in `native.cpp` (`RunCitra`), `oras-original.json` als Asset, `PokeHubNative`/`DuoNative`, `-Wno-deprecated-declarations` für `nuzlocke_core` in Azahars `src/CMakeLists.txt`. Auf AVD (Pixel 8, Software-Grafik) getestet: `oras-original.json` in 43–63 ms geladen, 13,9-MB-Heap-Kopie 2,7 ms Schnitt, Spielstand `0x08C6A9A8` (Team 6) live gefunden, Run-Datei angelegt.
  - Phase 7 + Feinschliff: `PokeHubDuo` über `PokeHubHost.h` von melonDS entkoppelt, in `AzaharHost::duo()` angebunden (`UserDir/pokehub/duo.json`, `Qt6::WebSockets` + `Qt6WebSockets.dll`, `duo: true`), `duo_state` auf Gen-6-Grenzen (`MAX_SPECIES=721`, `MAX_BOX=30`, `MAX_MONS=1200`) und optionale Team-Details (`nat`/`ab`/`item`/`mv`/`pp`/`ppUp`) erweitert, `hub_views` liefert `natureEffect` (`+Vert. −Sp.Ang.` / `Neutral`) + Moveset-Kategorie, `DuoPage.qml` klappt eigenes Team standardmäßig ein und zeigt beim Tippen auf eine Team-Kachel oben Details + Live-KP neben den Typen + Wesen-Wirkung + Attacken und darunter Soul-Link-Aktionen (Variante A, von Nico abgenommen). `duo-partner.mjs --demo` erzeugt ein eigenes Hoenn-Team statt Klon.
  - OpenGL-Fixes in Azahar (`bea461bf9`): (1) `gl_shader_manager.cpp` kompiliert Disk-Shader-Cache auf `_WIN32` single-threaded (behebt dauerhaft NVIDIA-Schwarzbild); (2) `pokehub3ds_qt.cpp` setzt `QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL)` (von 7–14 FPS / 417 ms Hängern auf 144 Hz / 0 Hänger).
  - Hinweis für Phase 8 (Android-App): Beim Bau der Compose-`DuoPage.kt` in Azahar-Android direkt das eingeklappte eigene Team und die Moveset-Schublade (Variante A, Live-KP neben Typen, Wesen-Wirkung) übernehmen.
  - Phase 6 (fertig, `a4215390` / `c103a4a06`): ORAS-Regeln (10.1), 66 Routen + 26 Anker, Horden `"horde"`, Angel-Fix (`BattleCandidate::canStart`), `ListView` + `YAnimator`.
- **Nicos ORAS-Dumps** (`azahar/fixtures/`, Test-Spielstand „Stelltgeein“, Turbo 300 %): `oras-titel`, `-spiel`,
  `-spiel-2`, `-kampf-start`/`-schaden` (Glaziola Lv 14 gegen wildes Trasla Lv 10, Granithöhle, KP 20 → 16), `-fang`
  (Trasla → Box 1 Platz 2), `-box` (Glaziola in Box 1, Team 5); zweite Reihe: `-flucht`, `-sieg` (beide danach, Zone
  78), `-trainer` (Schlapor Lv 13, Zone 29) + `-trainer-sieg` (Glaziola Lv 15, 3/47), `-ko` (wildes Thanathora Lv 5,
  Glaziola 0/47, Zone 27) + `-ko-danach`. Keine Horde/kein Doppel.
  **Reihenfolge nach Nicos Prioritäten** (14 + ORAS-Plan): Hauptfunktionen und Duo zuerst, Rechner zuletzt.
  Nico spielt **immer mit Turbo (300 %)** → Auslesen nach Bildern takten, nicht nach Zeit. Actions im Azahar-Fork
  bleiben aus (Upstream-Workflows bauen alles); eigener Android-Workflow kommt mit der Android-Phase.
  S2/W2 komplett (Desktop `033cd14b`, Android `0975f336`, ohne eigenes Release).
- **Offen nebenbei:** Windows-Live-Test der Begegnungen-Seite S2/W2 (Nico: „wird schon passen“). Nicos Test-Run
  (`local/appdata`) hat 7 Begegnungen auf Route 20.
- **Git Android:** `C:\dev\pokehub\melonDS-android` (`origin` = Nicos Fork, `upstream` = rafaelvcaetano), `master` =
  `94992257`. Letztes Release **0.9.1** (`7f8a08bd`). Jeder Push baut die APK; neue `versionName` → Release (7).
- **Git Desktop:** `C:\dev\pokehub\melonDS` (`origin` = Nicos Fork, `upstream` = melonDS-emu), `master` =
  `1ee265ca` (ORAS Phase 7 + Duo-Feinschliff fertig). Azahar `master` = `f1a2c5887` (Phase 8 komplett inkl. In-App-Logos & dunklem PokéHub-Design, Release `0.1.1`). Hub (`PokemonHub-PWA`) nie ändern.
- **Testen:** Auf dem Titelbild legt die App keinen Run an (Spielzeit steht) → Fotos mit `shot.sh` schreiben nie in
  Nicos Runs. Run-Ordner ohne `APPDATA` (Start aus MSYS2) → `%USERPROFILE%\AppData\Roaming`. Live-Daten (Team, Kampf)
  kann nur Nico testen (ich habe keinen Controller); Aussehen prüfe ich per Foto mit Vorschau-Haken
  (`previewRun`/`previewLog`/`previewRunPage`, `SHOT_RUN`, `SHOT_DUO`) und Klicks (`SHOT_CLICKS`).

### Was es gibt (Details je Phase: Archiv C)
- **melonDS-Stellen** (alle mit `// PokéHub`): `CMakeLists.txt` (`add_subdirectory(src/nuzlocke)`),
  `src/frontend/qt_sdl/CMakeLists.txt` (`include(…/desktop.cmake)`), `EmuThread.cpp` (`pokehub::onFrame` nach
  `RunFrame()`, Titel), `Window.cpp` (Titel, `pokehub::addMenu`), `Screen.cpp` (Startbild), `res/melon.rc.in` (.ico).
- **Windows** `src/nuzlocke/desktop/`: `PokeHub` (Menü, Strg+P, Entwickler-Menü), `PokeHubPanel` (QML-Fenster 412 × 860
  rechts neben dem Spiel, Tasten per Event-Filter, Foto-Modus), `PokeHubBridge` (QML-Singleton `Hub`: Kern-JSON →
  QVariant über `PokeHubJson`), `PokeHubData` (`originalData(datei, edition)`, `romData(emu, original)`), `PokeHubNet`
  (Bild-Cache), `PokeHubDuo`. QML-Seiten: Home, Team (+ Boxen, Schublade), Run, Verlauf, Begegnungen, Duo, Pokédex,
  Pokémon, Typen, Fangrate, Schaden. Runs in `%APPDATA%\PokeHubEmu\runs\<Name>-<TID>-<SID>.json` + `.events.jsonl`
  (andere Spiele mit Präfix, z. B. `b2w2-…`).
- **Android** (0.9.1): `app/src/main/cpp/pokehub/PokeHubAndroid.cpp` + `PokeHubJNI.cpp`, Kotlin
  `me.magnum.melonds.pokehub` (`PokeHubNative`, `DuoNative`, `DuoTransport`, `ui/`). PokéHub = Vollbild
  (`PokeHubOverlay`). Seiten 1:1 nach den QML-Seiten, dazu kleines Begegnungs-Schild über dem Spiel.
- **Duo:** Seiten mit Reitern Team | Box | Friedhof | Offen + Paar-Schublade (Windows `DuoPage.qml`, Android
  `DuoPage.kt`/`DuoLinks.kt`).
- **App-Symbol** „Spielkarte“: `tools/pokehub/gen-icon.mjs` (Windows-.ico/PNGs, Android-Symbole; CMake merkt eine neue
  .ico nicht → `build/…/res/melon.rc.obj` löschen).
- **Test-Werkzeuge:** `nuzlocke_check`; Duo-Testpartner `tools/pokehub/duo-partner.mjs` (`--create` | `--join CODE`,
  `--other` = fremder Trainer, `--battle`, `--sav`; Befehle `dead/revive/box/release/shiny <Platz 1–6>`, `leave`,
  `quit`), Duo-Vorschau `nuzlocke_check … duo-preview` + `SHOT_DUO`.

### Bausteine & Regeln für Seiten
- **Neue Spiele brauchen nur Kern + Daten, keine neuen Seiten:** Oberflächen nie spielfest bauen, alles aus dem
  Kern-JSON (`hub_views`); Texte kommen fertig (deutsch) aus dem Kern, nie fest „Platin“/„Originaldaten“ →
  `Hub.gameName`, `Hub.dataLabel`.
- **Android Compose:** Material 2 (kein `material3`). Schubladen nur mit `HubSheet` (Runterziehen, Zurück, Tippen
  daneben); Rückfragen in der Schublade, nie als Dialog. Seitenzustand über `HubEntry.state(key)`, `LocalHubController`.
  Textfelder brauchen `Modifier.hubTextInput`. Sprites mit `PixelSprite` (ganzzahlig, `FilterQuality.None`).
  Nachschlage-JSON per `rememberView(name, args)`. Bausteine: `MenuWindow`/`MenuRow`, `HubCard`, `Segmented`,
  `SearchBox`, `Toggle`, `Stepper`, `Picker`, `MonPicker`, `MonTile`, `TypeChip`.
- **Windows QML:** Bausteine `Theme`, `Card`, `MenuWindow`/`MenuRow`, `Segmented`, `Toggle`, `Stepper`, `Picker`,
  `SearchBox`, `MonPicker`, `MonTile` & Co.

### Gestaltungsregeln (Nico, gelten für alle Seiten)
- Handy-Vorschau zuerst; **Hub-CSS als Vorlage**, nicht frei erfinden. Nicht überladen.
- **Nichts halbtransparent** – Mischungen nur über `Theme.tint(base, farbe, anteil)`, kein `Qt.rgba(…, 0.x)`; kein
  Abdunkel-Schleier hinter Popups (`dim: false`), stattdessen klarer Rand; Tippen daneben schließt.
- Typ-Plaketten in **voller Typfarbe** mit Symbol (`TypeChip`), Auswahl = weißer Ring; Typfarben = Kreisfarbe der
  Symbole in Hub `Types.png` (zur Laufzeit geladen). Gift = [2,3], Psycho = [3,2].
- Sprites ohne Kreis/Schein/Plattform. Formen: ≤ 3 → `Segmented`, mehr → Auswahlliste; ♂/♀ oben rechts.
- `Segmented` **zentriert**. Lange Texte immer umbrechen (`wrapMode`), nie abschneiden.
- Sprite-Adressen mit der App-Logik (`Theme.spriteUrl`) prüfen, nicht nur die Dateien.

### QML-Fallen (alle schon einmal passiert)
- Eigenschaften nie `onXyz` nennen (Signal-Handler) → z. B. `accentText`. Keine eigenen Typen mit Namen aus
  QtQuick.Controls (`SearchField` → unseres heißt `SearchBox`); Material-`TextField` → `SearchBox` benutzen.
- JS-`sort` in QML ist nicht stabil → Gleichstand auflösen. In Layouts `implicitHeight` statt `height`.
- In `onXyzChanged` nichts schreiben, was eine laufende Bindung liest → berechnete Eigenschaft.
- `Theme.tint` mit Textfarben nur über `Qt.color()`. `PathRectangle`: Elternteil ist `ShapePath` → per `id`.
- Hub-Aufrufe in Bindungen als `(Hub.revision, Hub.xyz(…))`, sonst rechnen sie nach dem Datenwechsel nicht neu.
- `console.log` sieht man unter Windows nicht → `Hub.log("…")` (echte QML-Fehler landen ohnehin im Log).
- Popups/`Drawer` nicht an der Overlay-Ebene ausrichten (im Foto-Modus 0 × 0): `width: page.width`,
  `y: page.height - height * slide`. **Popup-`enter`/`exit` nie auf `x`/`y` animieren** (überschreibt die Bindung,
  Schublade bleibt unsichtbar offen und schluckt Klicks) → Hilfswert `slide` animieren.
- **`contentItem` eines Controls nie so breit wie das Control** → endlose Polish-Schleife (FPS weg). Als Inhalt `Item`
  nehmen. Log nach jedem Foto auf „QML“/„polish“ prüfen.
- **Handler in Listen-Zeilen:** Ändert der Klick das Modell, stirbt die Zeile mitten im Handler → Logik in eine
  Funktion der Seite (`page.chooseMove(modelData)`).
- `qmllint` (`/c/msys64/ucrt64/bin/qmllint.exe`): Meldungen `import`/`unqualified`/`comma` ignorieren;
  `HistoryPage.qml` `parent.modelData` (Loader) ist harmlos.
- **`StackView`-Übergänge:** Material-`NumberAnimation` ruckelt unter Azahar (300 % Turbo, 35–70 ms Lücken);
  `OpacityAnimator` im `StackView` bleibt beim Aus-/Einblenden teils auf `0` hängen (leeres Fenster). Reiner
  GPU-`XAnimator` (`clip: true`, + Reset in `onVisibleChanged`) läuft mit vollen 144 FPS sauber durch.

### Werkzeuge & Abläufe
- Starten: `scripts/start-pokehub.cmd`, Tests `scripts/start-pokehub-test.cmd` (APPDATA `local/appdata`). Log:
  `build/pokehub.log` (pro Start neu).
- **Vor Build/Bildschirmfoto prüfen, ob Nico PokeHubEmu offen hat** (`tasklist`), sonst „Permission denied“ beim
  Linken. **Nie `taskkill /IM PokeHubEmu.exe`** (hat einmal Nicos ungespeicherten Fortschritt gekillt).
- **Fotos:** `scripts/shot.sh <png> [seite] [props-json] [scroll]` startet die App kurz und fotografiert PokéHub (z. B.
  `pokemon '{"speciesId":1}' 2400`), bricht ab, wenn PokeHubEmu läuft. `SHOT_ROM=../testspiel/<…>.nds` (Live-Daten:
  schon auf dem Titelbild findet der Locator den Ladepuffer), `SHOT_SOURCE=original|rom`, `SHOT_DELAY=ms`,
  Spielwechsel `SHOT_SWITCH='pt-original.json#platinum@6000'`, `'{"view":"boxes"}'` = Boxen. Run-Seite:
  `SHOT_ROM=… SHOT_DELAY=4500 scripts/shot.sh <png> run '{}'` (8-Orden-Fall
  `'{"previewRunPage":{"next":22,"capLevel":53,"hasRun":true}}'`). Bilder in den Scratchpad; Sprites kommen übers
  Netz (fehlen manchmal noch). `shot.sh` löscht vorher `build/pokehub.log`.
- **Klicks ohne Bildschirm:** `SHOT_CLICKS="x,y@ms;…"` (Fensterkoordinaten 412 × 860, Kopfzeile 56 px; Daten nach
  ≈ 2 s da). Fenster dann echt angezeigt (Deckkraft 0, ohne Fokus, durchklickbar). Log: „Klick … – oben liegt: …“.
  Team-Seite: Groudon 100,200 · Mamutel 300,200 · daneben 300,140 · Boxen 254,92 · Team 160,92.
- Umgebungsvariablen kommen aus Git Bash nicht in MSYS2 an → direkt in den `-lc`-Befehl schreiben. Lange Heredocs
  mit Anführungszeichen scheitern im Bash-Werkzeug → Text per Write in eine Datei.
- **Kern-Prüfungen:** `build/nuzlocke_check.exe src/nuzlocke/data/pt-original.json <test> …` – `locator-test
  fixtures/test-phase1.bin`, `battle-test fixtures`, `tracker-test fixtures`, `run-test fixtures`, `fights-test
  ../testspiel/Platin-Random-2026-10-27-0054.sav fixtures`, `duo-test ../testspiel/…sav`, `duoclient-test`,
  `games-test fixtures/test-phase1.bin`, `encounter-test`, `map-test fixtures`, `kampf-test fixtures`. Mit
  `src/nuzlocke/data/b2w2-original.json`: `b2w2-test`, `save5-test ../testspiel/w2/W2-Run-main.sav`, `live5-test
  fixtures ../testspiel/w2/W2-Run-main.sav`, `kampf5-test fixtures`; mit `…b2w2-original.json#white2`
  `rom5-test ../testspiel/w2/Weiss2-DE.nds ../testspiel/w2/W2-Run.nds`; mit `…oras-original.json` `save6-test
  ../testspiel/oras/OR-nach-arena2-2026-12-11.main`, `live6-test ../azahar/fixtures "<Test-main>"`, `kampf6-test ../azahar/fixtures` (Test-main =
  `../testspiel/oras/user/sdmc/Nintendo 3DS/0…0/0…0/title/00040000/0011c400/data/00000001/main`), `scan6 <dump>
  [live|blocks|hex|diff16|pt]` (einzelne ROM: `… rom <nds>`, mit
  `POKEHUB_DIFF=1` je Pokémon). Seiten-JSON: `nuzlocke_check … view speciesDetail '{"id":479,"form":0}'`.
  Node-Gegenproben: `check-save5.mjs <.sav | main>` / `--random 20 <vorlage>` (S2/W2 und ORAS),
  `check-save.mjs --hub … <.sav> [--ram …]`,
  `check-soullink.mjs --hub …`, `check-types/-catch/-damage.mjs` (Gen 5: `check-catch.mjs --gen5`,
  `check-damage.mjs --hub … --gen5`).
- **Fixtures** (`melonDS/fixtures/`, je 4 MB Main-RAM): Platin `test-phase1.bin`, Kampf-Dumps `IMKAMPF`,
  `kampf-besiegt`, `kampf-start`, `kampf-schaden`, `nach-kampf`, `nach-kampf-spaeter`, `vor-trainer`/`nach-trainer`;
  S2/W2 `w2-titel`, `w2-spiel`, `w2-route`, `w2-kampf-start|schaden|ko`, `w2-nach-kampf`, `w2-box`,
  `w2-fang|sieg|flucht|trainer-start|ergebnis|weg` (Inhalt Archiv E). Ansehen: `nuzlocke_check …b2w2-original.json
  scan5 fixtures/w2-…bin`, einen Stand mit `… sav fixtures/w2-box.bin 0x205544` (Offset = data − 0x02000000).
  Foto-Läufe hinterlassen evtl. harmlose `auto-kein-stand-*.bin`.
- **Testspiele** (nur Kopien in `C:\dev\pokehub\testspiel\`; Originale in `OneDrive\Desktop\Neuer Ordner\Pokemon\…`
  nie anfassen): Platin `Platin-Random-2026-10-27-0054.nds/.sav` (Champ-Stand). Weiß 2 (alter Run Juni 2025, frei zum
  Testen): **Fixture `w2\W2-Run-main.sav`** (nie im Spiel öffnen – Tests erwarten genau diesen Stand: Nico
  52661/49893, 3:56:23, 1 Orden, Cresselia/Pantimos/Dragonir/Galapaflos), zum Spielen `w2\W2-Run.nds` (Random,
  `IRDD`) + `W2-Run.sav`, saubere DE-ROM `w2\Weiss2-DE.nds`. ORAS: `oras\OR-nach-arena2-2026-12-11.main`.
- **Android/AVD:** Probe-Build nur x86_64 `scripts/gradle.sh :app:assembleGitHubProdDebug
  -Pandroid.injected.build.abi=x86_64` (APK unter `app/build/intermediates/apk/…`, „test-only“, `avd.sh install`
  nimmt `-t`). Starten: `scripts/avd.sh adb shell monkey -p de.nicoczieczor.pokehubemu.dev -c
  android.intent.category.LAUNCHER 1`. Bedienen: `input tap` ist fürs Spiel zu kurz → `input swipe x y x y 200`;
  Pixel 8 hochkant: A 1012,2215 · START 597,2345 · ROM in der Liste 540,360; Ziehen mit `input motionevent`. Log:
  `run-as de.nicoczieczor.pokehubemu.dev tail files/pokehub.log`. Run-Datei ersetzen: `am force-stop`, `adb push` nach
  `/data/local/tmp`, `chmod 644`, `run-as … cp … files/runs/…`; Dateien holen nur mit `adb exec-out`. Vorschau
  Run-Seite (Dev-App): `files/preview-run.json` wie `previewRunPage`, danach löschen. Flugmodus: `adb shell cmd
  connectivity airplane-mode enable|disable`. Installierte Version selbst prüfen: `dumpsys package <paket> | grep versionName`.

### Erkenntnisse zur Umgebung
- Nico spielt mit **Controller**; Tastatur komplett unbelegt. Controller-Eingaben gehen ans Spiel, auch wenn PokéHub den Fokus hat.
- Nico nutzt den **Software-Renderer** (`UseGL = false`) → der UI-Thread zeichnet das Spielbild mit, QML-Seiten schlank halten.
- Eigenes Fenster statt eingebettet, weil melonDS' OpenGL-Bild ein natives Fenster ist.

### Mehrere Spiele
- `core/games` erkennt das Spiel am ROM-Code (`CPU` Pt, `IPK`/`IPG` HG/SS, `ADA`/`APA` D/P, `IRB`/`IRA` S/W,
  `IRE`/`IRD` S2/W2). Unterstützt: Platin, S2/W2; andere bekommen auf der Startseite einen Hinweis.
- **Ziel (Nico, 07.12.2026): modular jedes unterstützte Spiel.** Neues Spiel = `GameModule` + Datendatei
  `<spiel>-original.json` (Generator) + Layouts aus PKHeX/Decomp, nie raten. Spielabhängig: Datendatei,
  Spielstand-Layout, Story-Kämpfe/Marker, Level-Caps, Ortsnamen, Locator-Prüfungen. Allgemein: `session`, `tracker`,
  `run_state`, `hub_views`.
- **ORAS / 3DS (nächster Block; Einschätzung 13.12.2026, noch kein Plan):** Azahar ist aufgebaut wie melonDS (C++-Kern,
  Qt am PC, Kotlin + C++ auf Android) → gleiche Andockstellen; Kern und Seiten wiederverwendbar. Neu: zwei Forks +
  Build-Umgebung, Gen-6-Format (PK6, Spielstand – PKHeX; Hub-SaveViewer kann ORAS schon, `oras-save.js`),
  RAM-Forschung. Knackpunkt: 128 MB RAM statt 4 MB → nicht alle 15 Frames alles kopieren, sondern einmal suchen, dann
  nur den Spielstand-Bereich lesen. Grob 12–15 Schritte; kein Decomp → Story-Kämpfe nur über Orden. Nico Windows-Azahar,
  Freund Azahar Android. Nicos OR-Spielstand: Azahar `%APPDATA%\Azahar\sdmc\Nintendo 3DS\0…0\0…0\title\00040000\
  0011c400` ist ein **Link** auf `OneDrive\Desktop\Neuer Ordner\Pokemon\Pokemon Omega Rubin\Spielstand`
  (`data/00000001/main`, 0x76000 Byte; Original nie anfassen). Fixture-Kopie
  `C:\dev\pokehub\testspiel\oras\OR-nach-arena2-2026-12-11.main` (2 Orden, 5:08, mit Hub `oras-save.js` gelesen).
- **ORAS-Fakten (15.12.2026):** Azahar = **ein Repo für Windows (`src/citra_qt`, Qt 6) und Android (`src/android`,
  Kotlin, JNI `jni/native.cpp`, ohne Compose)**, Lizenz GPL-3.0. Metadaten-Klon `cache/azahar` (ohne Checkout,
  `git show HEAD:<pfad>`). Andocken ohne Eingriff in die Schleife: `System::RegisterWork(WorkPoint::FrameEnd, cb)`
  (Emu-Thread, Bildende; aufgerufen in `video_core/renderer_base.cpp`; Liste wird beim Spielende **nicht** geleert →
  einmal beim Programmstart anmelden). Spielprozess: `Kernel().GetProcessList()` + `codeset->program_id` (OR
  `000400000011C400`, AS `…11C500`), Bereiche `process->vm_manager.vma_map` (Basis, Größe, `meminfo_state`).
  RAM: `Memory().ReadBlock(process, vaddr, …)` (virtuelle Adressen), FCRAM 128 MB.
  Windows-Build offiziell nur MSVC/MXE (MinGW) → erst MSYS2 UCRT64 versuchen, sonst VS Build Tools (nicht installiert).
  Nico spielt **`Main.cxi`** (ganzes gewürfeltes Spiel aus dem Hub-Randomizer, kein LayeredFS; `load/mods/…` leer).
  Hub-Vorlagen: `SaveViewer/oras-save.js` (PK6, Blöcke, CRC), `Bosse/oras-rom.js` (GARC aus der .cxi),
  `Bosse/bosses-oras.json`, `SaveViewer/tools/build-oras-data.js`.
- **ORAS-Plan** (umgestellt 15.12.2026 nach Nicos Prioritäten, 14): 1 Fork + Build ✓ · 2 Andocken + RAM-Dump-Menü ✓
  (Windows; Nico macht Dumps) · 3 Gen 6 im Kern ✓ (PK6, .main gegen PKHeX, `GameModule`, Daten nur fürs Nötige: Namen,
  Orte, Familien) · 4 RAM-Forschung/Locator ✓ (einmal suchen, dann nur Spielstand lesen; Live-Team, Spielzeit, Ort,
  Kampf mit Gegner/Ergebnis/KP) · 5 Windows live ✓ (PokéHub-Fenster: Team & Boxen, Verlauf, Fang/Tod) ·
  6 Begegnungen ✓ (ORAS-Ortsliste, Horden, Angel-Fix) · 7 Duo ✓ (Windows, `duo-partner.mjs` + OpenGL-Fixes) · 8 Android-App ✓ (Kern + Compose-Seiten Team/Verlauf/Begegnungen/Duo inkl. Phase-7-Feinschliff, 3DS-Icon, PokéHub-App-Design, In-App-Update, Release-CI `0.1.1`) → **Meilenstein: Run kann starten** · 9 Run-Seite (Orden, Level-Caps, Bosse) ·
  10 Nachschlagen (Pokédex, Typen, Fangrate, Schaden, ROM-Daten aus der .cxi). Geteilter Code per Kopier-Skript.
- **Azahar-Fork:** `C:\dev\pokehub\azahar` (`origin` = `NicoCzieczor/azahar`, `upstream` = azahar-emu, Klon mit
  `--filter=blob:none`, Submodule flach), Branch `master`. Eigene Skripte in `scripts/` (`msys.sh`, **`build.sh`**
  mit allen MSYS2-Abweichungen: FFmpeg aus, LTO aus, `-lcrypt32`; `deploy-dlls.sh`; `gradle.sh` mit JDK 23, weil
  Gradle 8.14 kein Java 25 kann; Android-`local.properties` mit `cmake.dir=C:\msys64\ucrt64` – SDK hat nur CMake
  3.22). Geändert (mit `// PokéHub`): `src/citra_meta/CMakeLists.txt` (.exe `PokeHub3DS`), `citra_qt.cpp`
  `UpdateWindowTitle` („PokéHub 3DS (Azahar …)“), Phase 2: `src/CMakeLists.txt` (`add_subdirectory(nuzlocke)` +
  `pokehub3ds`), `citra_qt/CMakeLists.txt` (linkt `pokehub3ds_qt`), `citra_qt.cpp` (`pokehub3ds::installQt` im
  Konstruktor nach `ConnectWidgetEvents`), `gl_shader_manager.cpp` (Disk-Cache-Kompilierung auf `_WIN32` single-threaded
  gegen NVIDIA-Schwarzbild). `pokehub3ds_qt.cpp` setzt `QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL)`
  (D3D11 neben Azahar-OpenGL hing 400+ ms). Build voll ≈ 25 min, nach Änderungen an `pokehub3ds` < 1 min. Log
  `build/bin/Release/pokehub.log`. Kern läuft dort als C++20 (nur Warnungen „u8path veraltet“).
- **3DS-RAM-Dumps** (`core/ram3ds.h`, Format dort): Bereichsliste mit virtuellen Adressen + Inhalte, direkt aus
  `vma.backing_memory` (nicht `ReadBlock` – das ließe Grafikpuffer zurückschreiben). ORAS-Speicher (Intro): Code
  0x00100000 (4,5 MB), Heap `Private` 0x08000000–0x08DEFFFF (≈ 14 MB, Spielstand vermutlich hier), Linear-Heap
  `Continuous` 0x14000000 (43 MB), VRAM 0x1F000000. Ansehen/suchen: `nuzlocke_check dump3ds <datei> [Text | 0xWert]`
  (Text als UTF-16, Wert = u32, z. B. Zeiger). **Selbsttest ohne Klicks:** `POKEHUB_TEST_DUMP=<name>@<sek>
  ./PokeHub3DS.exe "C:\dev\pokehub\testspiel\oras\OR-Run.cxi"` (aus Git Bash) – Qt-Popup-Menüs sind per
  UI-Automation nicht erreichbar, Tasten schicken ist zu riskant.
- **Azahar Android:** `scripts/gradle.sh assembleVanillaRelWithDebInfo -Pandroid.injected.build.abi=x86_64` (≈ 16 min
  voll, danach < 1 min; NDK 27.3 hat AGP selbst geladen) → `src/android/app/build/intermediates/apk/vanilla/
  relWithDebInfo/app-vanilla-relWithDebInfo.apk`. Geändert: `app/build.gradle.kts` (`compileSdkVersion =
  "android-37.0"` – „android-37“ gibt es als SDK-Paket nicht; `applicationId = de.nicoczieczor.pokehub3ds`, Test-Builds
  `.debug`), `res/values/strings.xml` `app_name` „PokéHub 3DS“. Kotlin-Paket bleibt `org.citra.citra_emu`.
- **Testumgebung 3DS:** `build/bin/Release/user` = Verknüpfung (Junction) auf `testspiel\oras\user` (Kopie von Nicos
  `%APPDATA%\Azahar`: config, nand, sysdata, Spielstand `0011c400` + Extdata `000011C5`, Pfade auf `testspiel\oras`).
  Ordner `user` neben der .exe = portabler Modus → nie Nicos echter Spielstand. Spiel-Kopie `testspiel\oras\OR-Run.cxi`.
  Aus Git Bash gestartet öffnet sich das Fenster minimiert; Foto: `scripts/winshot.ps1` (PowerShell, `PrintWindow`).
  **Azahar nie hart beenden** (`taskkill /F`): halb geschriebener Shader-Cache → beim nächsten Start nur schwarzes
  Bild (passiert 15.12.). Sauber zu: `WM_CLOSE` per `PostMessage` an das Hauptfenster (Test-Config hat
  `confirmClose=false`; sonst fragt Azahar „exit now?“ → Taste Y). Kaputter Cache: `user/shaders/opengl` löschen.
- **Gen 6 / ORAS:** Format, Spielstand und RAM in 8.6.
- HG/SS, D/P = Gen 4 (gleiches PK4, anderes Layout), S/W = Gen 5 wie S2/W2 – nach Bedarf.
- Startet ein Run mitten im Spiel: Grundstand übernehmen, Tote von Hand markieren.

### Offen / Kleinkram
- Fork evtl. umbenennen (z. B. `PokeHub-Emu`) – dann `git remote set-url origin …` (Nico fragen, wenn relevant).
- Datenquelle-Wahl speichern. Gegner-Level der Kämpfe aus der ROM nicht nötig (Trainer-Level im Randomizer nie
  geändert; falls doch: Hub `Bosse/rando.js` liest `trpoke.narc`).

### Geklärt
- ROM-Sprache **Deutsch**, **randomisiert** (2). Seiten QML + Material, eigenes Fenster, mobil zuerst; Daten Original +
  ROM mit Schalter. **K.O. = sofort tot, von Hand zurücknehmbar** (03.12.2026). **Regeln nur als Gentlemen's
  Agreement** – die App erzwingt keine Klauseln, zeichnet nur auf und zeigt an (10.1).
- **Level-Caps = Höchstlevel im Spiel** (Nico 14.12.2026): Generator ersetzt Hub-Werte durch das Ass-Level aus dem
  Decomp und meldet es (Top Vier S2/W2 56 → 58). Hub bleibt unverändert.
- Android: ROM-Wechsel geht über „Exit“ = neue Activity = neuer `PokeHubController` → offene Seiten sind danach weg.
  AVD-Duo-Session K9THKC (Partner „Nico“). Startbild: `gen-icon.mjs` (wie das Symbol).

### Bekannte Probleme / Grenzen
- S2/W2: Spitzname-Feld kann Zeichensalat enthalten (Cresselia in Nicos W2-Run, Spiel zeigt „퉤?????????“). Die App
  zeigt es wie das Spiel (Nico: „irgendwie ist es ja doch akkurat“); im Run heißt es nach der Art. Fester Testfall
  in `save5-test`/`live5-test`. Android/Duo damit nicht eigens geprüft.
- Story-Kämpfe ohne Live-Stand nur über die Orden des Runs; Rivale 1 zählt, sobald das Team da ist. S2/W2-Marker außer
  Dausing-Hof nur über die Skripte abgesichert (kein Stand weiter hinten).
- Kein Platin-Stand **vor** der Liga als Fixture – Szenarien entstehen durch Zurücksetzen von Flags/Variablen.
- Tod mit Ort erst seit 8a (10.12.2026): ältere, von Hand markierte und Soul-Link-Tode haben keinen Ort.
- Box-Level aus den Original-Wachstumskurven (nur Anzeige; bei geänderter Kurve evtl. falsch).
- Azahar MSYS2-Build: Vulkan stürzt beim ersten Frame ab (OpenGL läuft stabil inkl. Shader-Cache-Fix).
