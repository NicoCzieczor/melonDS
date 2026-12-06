# CLAUDE.md – PokéHub Emu

> Projektgedächtnis für Claude Code. **Am Anfang jeder Session komplett lesen.**
> **Am Ende jeder Session Abschnitt 15 („Aktueller Stand“) aktualisieren** – das ist die Übergabe an die nächste Session.
>
> Erstellt am 02.12.2026 nach Analyse von: `melonDS-emu/melonDS` (master), `rafaelvcaetano/melonDS-android` (master, v2.0.1),
> `rafaelvcaetano/melonDS-android-lib` und Nicos Repo `NicoCzieczor/Pokemon-Hub`. Pfade und Zeilennummern unten stammen von dort –
> bei Abweichungen gilt der echte Code, und diese Datei wird korrigiert.
>
> Ergänzt am 02.12.2026: Hub im Emulator (4.1), Workspace (5), neue Roadmap (14), Hinweise zu gelöschten Hub-Dateien (13),
> Messwerte aus dem Hub-LiveTest (14, Forschungsnotizen). Hub-Pfade und PK4-Offsets gegen Nicos lokalen Hub geprüft.
>
> **Richtungswechsel am 02.12.2026 (Nico):** keine WebView/Website im Emulator. Die wichtigsten Hub-Seiten werden **nativ neu gebaut**
> (erst Windows/Qt, später Android/Compose). Spiel läuft beim Öffnen der Seiten **immer weiter**. Details 4.1, Roadmap 14.
>
> Ergänzt am 03.12.2026: Phase 3 (Team & Boxen live aus dem RAM, KP auch im Kampf) und Phase 4 (Ereignisse, Run-Zustand,
> Verlauf) – RAM-Befunde in 8.3/14, Umsetzung in 9 und 15.
>
> Ergänzt am 04.12.2026: Phase 5 (Run-Seite „Dein Weg“: Story-Kämpfe, Level-Cap, Orden, Friedhof) – Umsetzung und offene
> Trainer-Flags in 15; Soul-Link-Hinweis „Verschwunden ≠ Verlust“ in 10.
>
> Ergänzt am 06.12.2026: Flags/Variablen im Spielstand gefunden, Story-Kämpfe haben **eigene Marker** (8.4); neue
> Arbeitsregel „nach jedem Aufgabenteil .md anpassen, neuen Chat erst nach einem ganzen Aufgabenblock vorschlagen“ (2).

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
  → Run-Seite ✓ + Story-Marker ✓ (Nachspiel als Nächstes) → Android (Compose) → Duo-Live-Session. Stand und nächster Schritt: Abschnitt 15.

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
  - **Vorher fragen** bei: **`commit`** und `push` (am Ende jedes Schritts: „Soll ich committen und pushen?“ – erst nach seinem
    Test), `reset --hard`, `rebase`, allem mit `--force`, Branches löschen, Submodule ändern.
  - Kleine Commits mit klaren deutschen Commit-Messages („Team-Panel: KP-Balken ergänzt“).
- **Testen macht Nico auf seinem PC** (Windows 11, RTX 3070, 1440p/144 Hz). **Am Ende jedes Schritts** eine nummerierte
  Testanleitung geben – auch wenn sich in der App kaum etwas ändert (dann prüfen, dass nichts kaputt ist): „1. Starte … 2. Fang ein Pokémon auf Route 202 … 3. Erwartet: …“. Danach auf sein Ergebnis warten, nicht raten.
- **Ein Punkt nach dem anderen:** einen Schritt umsetzen, berichten, auf Nicos OK warten, dann erst der nächste.
- **Nach jedem fertigen Aufgabenteil (Nico, 06.12.2026, sehr wichtig):** diese .md **selbst und ungefragt** aktualisieren
  (Abschnitt 15 + betroffene Fachabschnitte) – z. B. Recherche fertig, Schritt gebaut + Testanleitung gegeben, Test
  ausgewertet, Commit gemacht. Die .md muss jederzeit für einen neuen Chat reichen.
- **Neuen Chat vorschlagen** (wörtlich **„jo öffne hier nen neuen chat“**) nur, wenn ein **ganzer Aufgabenblock** fertig ist
  (z. B. Story-Marker gebaut, getestet, committet) **oder** der Chat schon lang ist – **nicht** nach jedem kleinen Teil in
  einem frischen Chat (Nico, 06.12.2026: „der Chat hier ist ja noch frisch“). Grund: lange Chats werden teuer.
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
- Erstbegegnung pro Route – zuerst **manuell** markierbar
- Level-Cap-Warnung (Caps aus Hub `Duo/level-caps.js`)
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
| `locator` ✓ | Spielstand-Kopien im RAM finden, Live-Kopie wählen, Kampf-Kopien des Teams einmischen, „zweimal gleich“ |
| `session` ✓ | eine pro Emulator-Instanz: RAM-Kopie alle 15 Frames → Hintergrund-Thread (Locator + Run) → Schnappschüsse |
| `tracker` ✓ | zwei Abzüge vergleichen → Ereignisse (Port von Hub `live-diff.js`) |
| `run_state` ✓ | dauerhafter Run: Fänge, Tote (bleiben tot), Verschwundene, Protokoll; JSON + events.jsonl |
| `soul_link` | Paarbildung (Port von Hub `SaveViewer/soul-link.js`) – Phase 7 |
| Daten (`data/pt-original.json`) ✓ | Namen, Orte, Typen, Zeichentabelle, Level-Caps – **generiert** (`tools/pokehub/gen-data-pt.mjs`), nie von Hand |
| `type_calc`, `catch_calc`, `damage_calc`, `pokedex` ✓ | Rechner-/Seiten-Logik einmal in C++ → Windows direkt, Android per JNI. Nur die Oberfläche doppelt |
| `game_data`, `games`, `nds_rom`, `rom_data` ✓ | Spieldaten (eingebaut oder aus der ROM), Spielerkennung am ROM-Code |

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
- **Erst Windows (Qt), dann Android (Compose).** Nico muss es selbst sehen und testen können. Doppelte Oberflächen-Arbeit ist bewusst
  akzeptiert → Logik (Rechner, Daten) möglichst einmal in C++ (`calc`, `data`) und auf Android per JNI wiederverwenden.
- **Oberste Anforderung: Das Spiel wird beim Öffnen einer Seite nie pausiert oder unterbrochen.** Wechsel Spiel ↔ Seite fließend.
  - **Entschieden (Phase 2a):** eigenes handygroßes Fenster rechts neben dem Spiel (`PokeHubPanel`), nicht eingebettet – siehe 15.
  - melonDS hat die Option `PauseLostFocus` (`Window.cpp` ~Z. 1043, Standard aus). Darf beim Wechsel in eine PokéHub-Seite **nicht**
    greifen, auch wenn sie an ist (Seitenfenster zählt nicht als „Fokus verloren“).
  - Seiten-Code läuft im UI-Thread, nie im Emu-Thread; nichts Blockierendes im UI-Thread (Netzwerk asynchron, große Daten vorab laden).
    Ton und Bildrate dürfen beim Öffnen/Tippen nicht stocken.
  - Tastatur: Tippt man in einer Seite (Suchfeld), darf das Spiel die Tasten nicht bekommen. Zurück zum Spiel = ein Klick/Hotkey.
    Controller (SDL) soll weiter ans Spiel gehen.
  - Android: Seiten als Overlay/Schublade über dem Spiel, Emulation läuft im Hintergrund weiter (melonDS Android pausiert sonst beim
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
in den Fork committen (`docs/CLAUDE.md`).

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

**ROM/BIOS:** melonDS bringt eine freie BIOS-Ersatzimplementierung mit (`freebios/`, `src/FreeBIOS.*`). Pfade zu ROM, Spielstand und
Savestates nie hart in den Code schreiben.

**Neben dem normalen melonDS:** Nico hat sein bisheriges melonDS (1.0 RC) installiert. Eigene Version darf dessen Einstellungen und
Spielstände nicht überschreiben → **geprüft 02.12.2026:** Der Windows-Build ist standardmäßig portabel (`PORTABLE=ON`), `melonDS.toml`
liegt neben der eigenen `.exe` – getrennt von Nicos Installation. Die `.sav` schreibt melonDS neben die ROM →
zum Testen Kopien in `C:\dev\pokehub\testspiel\` benutzen, nie die Originale.

---

## 7. Setup & Build – Android (ab Phase 6)

- Voraussetzungen: Android Studio (bringt SDK), **NDK 28.0.13004108** und CMake über den SDK-Manager, **JDK 21** (wie in der CI).
- Klonen **mit Submodulen**: `git clone --recurse-submodules <fork-url>` (Submodule: `melonDS-android-lib`, `oboe`, `faad2`, `enet`).
- Debug-Build: `gradlew.bat :app:assembleGitHubProdDebug` → APK unter `app/gitHubProd/debug`.
- Testen ohne das Handy des Freundes: Android-Emulator aus Android Studio (x86_64-Image; die App baut auch für x86_64).
- **Eigene App-Identität**, damit sie neben dem echten melonDS installiert werden kann:
  - In `app/build.gradle.kts` nur `applicationId` ändern (z. B. `de.nicoczieczor.pokehubemu`), **`namespace` bleibt** `me.magnum.melonds`
    (sonst müssten alle Kotlin-Packages umziehen). App-Name in den String-Ressourcen ändern.
- Versionen: `buildSrc/src/main/kotlin/AppConfig.kt` (`versionCode`, `versionName`). Für jedes Update `versionCode` erhöhen.
- UI-Stack: Kotlin + **Jetpack Compose** (Compose BOM in `gradle/libs.versions.toml`); Seiten nativ in Compose, siehe 4.1.
- Hook: `app/src/main/cpp/MelonInstance.cpp`, Funktion `MelonInstance::runFrame()`, direkt nach `u32 nLines = nds->RunFrame();`.
  → `melonDS-android-lib` (der Kern) muss dafür **nicht** geforkt werden. Modul über `app/src/main/cpp/CMakeLists.txt` einbinden.
- **CI** (`.github/workflows/main.yaml`) baut bei jedem Push `assembleGitHubNightlyRelease` und veröffentlicht ein Release
  `nightly-release`. Braucht die Secrets `MELONDS_KEYSTORE` (Keystore als Base64) und `MELONDS_KEYSTORE_PASSWORD`, Key-Alias `melonds`.
  `release-playstore.yaml` im Fork deaktivieren.
- **Eigenen Keystore erzeugen** (`keytool -genkeypair -alias melonds …`) und **sicher sichern** (nicht im Repo!). Geht er verloren,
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
- **Bestätigt 03.12.2026** (Dump `test-phase1.bin`, Forschungsnotiz in 14): Der General-Block liegt im RAM 1:1 wie im Save, der
  Storage-Block (Boxen) direkt dahinter. `blockBase = teamAdresse − 0xA0`; `+0x68` Trainername, `+0x9C` Team-Anzahl,
  `+0xCF2C + 4` Box 1 Platz 1, Footer (Größe, Magic, Zähler) wie in der Datei. Alle Save-Offsets gelten also auch im RAM.
- **Geklärt 03.12.2026 (Details Forschungsnotizen 14):**
  - Das Spielstand-Team ändert sich **im Kampf nie**. Der Kampf legt eigene Team-Strukturen an (gleicher Aufbau: Kapazität 6,
    Anzahl, 6 × 236 verschlüsselt, aber ohne Trainer davor), eine davon läuft live mit → KP/K.O. im Kampf von dort.
  - Auf dem Titelbild liegen nur **Ladepuffer** (beide Hälften der Speicherdatei, stehen still, werden teils überschrieben).
    Live = die Kopie, deren Spielzeit läuft.
  - **Zwischenstände:** Das Spiel entschlüsselt Box-Teil und Kampfwerte eines Pokémon nacheinander im RAM und setzt dabei
    Flags @0x04 – jeder Teil kann verschlüsselt oder offen gelesen werden; Flags gehören nicht zum Inhalt.
- **Noch offen:** aktuelle Map-ID (für automatische Erstbegegnung, Phase 8). Die Team-Struktur des **Gegners** im Kampf ist
  gefunden (gleicher Aufbau, fremde Schlüssel) → Grundlage für „Begegnung erkennen“.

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
- Stirbt einer, ist der Partner laut Soul-Link-Regel auch dran → anzeigen („muss in die Box/zum Friedhof“).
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
- Format: **offen** – kompatibel zu `Duo/shared-state.js` halten (dann sieht auch der Web-Hub/Nicos iPhone die Session) oder eigenes
  Format? Nico in Phase 7 fragen. Kompatibel ist der Standard, solange nichts dagegen spricht.
- Clients: Desktop über `QNetworkAccessManager` (REST/RPC von Supabase), Android über OkHttp/Ktor oder `supabase-kt`. Anonyme Anmeldung.
  Live-Updates über Supabase Realtime (prüfen, ob der Hub das schon nutzt – `Duo/main.js`). Netzwerk nie im Emu-Thread.

---

## 11. Zaubertricks (Werkzeuge & Vorgehen)

1. **Fixtures statt Rätselraten.** Nico legt an markanten Stellen Savestates an und benennt sie sprechend:
   `vor-fang-route202`, `nach-fang-route202`, `team-voll-fang-in-box`, `pokemon-0kp-im-kampf`, `nach-kampf-0kp`, `nach-pokecenter`,
   `entwicklung`, `pension`, `ei-schluepft`. Die liegen in `fixtures/` (in `.gitignore`!).
2. **Dev-Menü im Desktop-Fork** (Menü „PokéHub → Entwickler“; ✓ = gebaut):
   - ✓ „RAM-Dump speichern“ → fragt nur nach einem Namen → `fixtures/<name>.bin` (4 MB Main-RAM). ✓ „Log anzeigen“.
   - ✓ „Live-Spielstand…“ (`PokeHubLiveDialog`): Adresse, Kopien, Trainer, Team mit KP/„(Kampf)“, Pension, Boxen, Lesedauer.
   - Noch nicht gebaut: „RAM-Snapshot A/B + Diff“ wie Cheat Engine (geänderte u8/u16/u32, Filter gleich/geändert/gestiegen/
     gefallen/= Wert) – für die Map-ID (Phase 8): Snapshot auf Route 201 → nach Route 202 laufen → „geändert“ → zurück → „gleich wie A“.
3. **Unit-Tests ohne Emulator:** ✓ in `nuzlocke_check` (eigene kleine `expect`-Prüfungen, kein Framework): `locator-test`,
   `battle-test`, `tracker-test`, `run-test` (mit `fixtures/` zusätzlich Nicos Dumps). Tests laufen auf Nicos PC; Dumps nie committen.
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
- **Keine QML-`Shortcut`s im PokéHub-Fenster:** Es ist transient zum Spielfenster → `QWindow::isActive()` ist true, sobald das
  Spielfenster aktiv ist → gleiche Taste wie im Spielfenster-Menü wird „mehrdeutig“ und löst nie aus (so passiert mit Strg+P).
  Tasten im PokéHub-Fenster per Event-Filter in `PokeHubPanel` abfangen.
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
| **5 Live-Seiten (Windows)** (Run-Seite ✓ 06.12.; Story-Marker ✓ 06.12.; offen: Nachspiel) | Run-Seite: nächster Kampf + Cap, Orden, Bilanz, 28 Story-Kämpfe als „Weg“, Friedhof (Nico 03./04.12.2026: **keine Routenliste** – ans Ende, Phase 8); Team/Boxen/Verlauf gibt es schon | Nico spielt eine Session nur mit der App, alles erscheint live |
| **6 Android** | Fork, `applicationId`, Keystore + Secrets, Modul per JNI, gleiche Seiten in Compose (Spiel läuft weiter), CI | APK aus GitHub Actions läuft beim Freund, Seiten + sein Team live |
| **7 Duo live** | Live-Session zwischen beiden Apps über Supabase (10); Soul-Link-Paare, Partner-Tod | Beide fangen auf Route 203 → Paar erscheint auf beiden Geräten |
| **8 Komfort** | Erstbegegnung automatisch (Map-ID, Kampf), **Routenliste mit Begegnungen + „Verpasst“** (Recherche fertig, s. 15 Phase 5), weitere Seiten (Boss-Planer, Karte, Regelwerk …), In-App-Update, Overlay | nach Bedarf |

**Forschungsnotizen** (hier eintragen, was im RAM gefunden wurde – mit Spielversion/Sprache und Methode):
- 17.11.2026, Hub-LiveTest, melonDS 1.0 RC, Platin (Prozess-RAM von außen per ReadProcessMemory gelesen): Team-Einträge im Abstand 236;
  **5 Team-Kopien** im RAM, darunter die ältere Hälfte der Save-Datei (Team vom vorletzten Speichern) → darf nie als live zählen.
  Vollscan des ganzen Prozess-Speichers (≈ 270 MB) ≈ 0,3 s – im Emulator (nur 4 MB Main-RAM) entsprechend schneller.
- Damals **nicht** geklärt: ob KP während eines Kampfes sofort oder erst nach dem Kampf ins Team geschrieben werden (8.3).
- 03.12.2026, `fixtures/test-phase1.bin` (4-MB-Main-RAM aus PokeHubEmu, DE-Random-ROM, Testspiel 8 Orden, kurz nach dem Laden),
  Node-Skript mit Hub `pt-save.js`: Vollscan 4 MB / 4-Byte-Schritte → 95 gültige PK4, **2 Team-Reihen**, beide mit kompletter
  Save-Struktur drumherum:
  - **A @ `0x0227E390`** (General-Anfang): Storage byte-gleich mit der aktuellen Save-Hälfte, General weicht in 402 Byte ab,
    **Spielzeit tickt** (56:45:19 statt gespeichert 56:44:01) → **das ist der Live-Spielstand.** 43 Box-Pokémon wie in der .sav.
  - **B @ `0x0238C934`**: General bis `0x29AC` = Save-Stand, danach überschrieben; Storage ab `0x20E0` überschrieben (nur 39
    Box-Pokémon gültig), Spielzeit steht → **übrig gebliebener Ladepuffer, nie live.**
  - 1 Einzeltreffer `0x022A1E98` = Datenmüll (Lv 100, 3517 KP) – fällt durch die Team-Plausibilität.
  - Die alte Save-Hälfte (vorletzter Stand) liegt **nicht** im Main-RAM (die steckte im Hub-LiveTest im Prozess-Speicher von melonDS).
  - Folgerung: Live-Kopie = die mit der **höchsten Spielzeit** (Trainer `+0x22` u16 Std., `+0x24` Min., `+0x25` Sek.);
    Ladepuffer bleiben auf dem Stand beim Laden stehen. Noch offen: Kampf-KP (8.3), Verhalten nach Savestate-Laden/Reset.
- 03.12.2026, PokeHubEmu mit Testspiel gestartet, nur bis zum Titelbild: Locator findet schon **1 Kopie** (`0x0238C870`,
  Spielzeit = gespeicherte 56:44:01) – der Puffer, in den das Spiel beim Start den Spielstand liest. Adresse anders als im
  Dump (`0x0238C934`) → Heap, nie feste Adressen. Locator-Regel „zuletzt weitergelaufene Spielzeit gewinnt“ wechselt nach
  „Weiter“ auf die Live-Kopie (auch bei neuem Spiel mit kleinerer Spielzeit). Vollsuche 4 MB ≈ 1,1–1,5 ms.
- 03.12.2026, Nicos Test 3b (eigener Run): **KP im Team ändern sich erst nach dem Kampf**, nie währenddessen (Kampf hat
  eigene Kopien) → Frage 8.3 geklärt: Tod erst nach Kampfende erkennbar. Raus-/Einlagern und Heilen erscheinen nach 1–2 s.
  **Fehler:** nach dem Kampf dauerte es 3–60 s bis zum neuen Stand. Gefundene Logikfehler (per Szenario-Test belegt):
  (1) war A kurz ungültig, wechselte der Locator auf den alten Ladepuffer B und zurück – jedes Mal „zweimal gleich“ von vorn;
  (2) ein ungültiger Lesevorgang setzte „zweimal gleich“ zurück. Beides behoben, Ursache der Ungültigkeit noch unbestätigt
  → Diagnose im Log (Grund ab 2 s Hängen, Minuten-Statistik, Flags des Team-Platzes) + Auto-Dumps `fixtures/auto-kein-stand-*.bin`.
- 03.12.2026, Nicos 2. Test (mit Vorspulen, ~284 fps): nach dem Fix **kein Hängen ≥ 2 s mehr** im Log. Ursache der
  ungültigen Lesevorgänge: `RunFrame()` endet manchmal mitten in der Spiellogik → Team-Platz 2 erwischt mit
  „Flags 0x0000, liegt UNVERSCHLÜSSELT“ (Spiel löscht beim Verlassen der Entschlüsselung erst die Flags, dann verschlüsselt
  es) bzw. „auch unverschlüsselt ungültig“ (halb verschlüsselt). Selten (3–8× pro Spielminute direkt nach dem Laden),
  wird jetzt überbrückt. Titelbild: Box 13–17 des Ladepuffers werden in den ersten Sekunden überschrieben (Puffer wird
  wiederverwendet). „Letzte Minute“ im Log = 240 Lesevorgänge = 1 Minute **Spielzeit** (beim Vorspulen schneller).
  Nico spielt mit **Vorspulen** → Lesevorgänge sind an Frames gebunden, nicht an Echtzeit (ok, Worker kommt mit).
- 03.12.2026, Probelauf 4b (Testspiel, Titelbild): **2 Kopien** mit verschiedener Spielzeit (56:44:58 / 56:45:30) – das
  Spiel liest beim Start offenbar **beide Hälften** der Speicherdatei. Locator nimmt die neuere (höhere Spielzeit) ✓.
- 03.12.2026, **Kampf-Dumps** von Nico (`fixtures/IMKAMPF`, `kampf-besiegt`, `kampf-start`, `kampf-schaden` [Rossana
  118/158], `nach-kampf`, `nach-kampf-spaeter`; Spielstand A @`0x0227E39C`): Im Kampf legt das Spiel **eigene Team-Strukturen**
  an – gleicher Aufbau wie im Spielstand (Kapazität 6, Anzahl, 6 × 236 verschlüsselt), aber ohne Trainer davor. Je Seite zwei:
  eine vom Kampfbeginn (`0x022A68B4`, bekommt am Ende das Ergebnis) und eine, die **live mitläuft** (`0x022C9C2C`: Vulnona
  0/158 nach K.O., Rossana 118/158). Gegner (Knakrack) ebenso (`0x022A6E64`, `0x022CA1DC`). Spielstand-Team ändert sich im
  Kampf nie. Nach dem Kampf: live-Kopie weg, Spielstand übernimmt das Ergebnis; Reihenfolge im Kampf-Menü ≠ Reihenfolge der
  Struktur (Schlüssel benutzen).
  **Zwischenstände:** Nach dem Kampf bearbeitet das Spiel die Team-Pokémon im RAM und entschlüsselt **Box-Teil und Kampfwerte
  nacheinander** – gesehen: Mamutel Box verschlüsselt + Kampfwerte offen, Groudon Box offen + Kampfwerte verschlüsselt, Flags
  @0x04 dabei 0. Beide Teile einzeln verschlüsselt/offen versuchen (`decodePk4`) → lesbar. Das war die Ursache der 3–60 s.
- 03.12.2026, Nicos Test KP im Kampf: **funktioniert**, Werte ändern sich bei jeder Aktion (Angriff/Schaden). Aber „(Kampf)“
  stand auch bei Pokémon, die nie draußen waren: Das Spiel fasst bei jeder Aktion alle Pokémon der Kampf-Kopie an (Flags
  @0x04 gesetzt, Inhalt gleich – Dumps zeigen Rossana nur @0x8E anders, Rest byte-gleich). Behoben: `decodePk4` setzt die
  Flags im Ergebnis auf 0; „(Kampf)“ nur, wenn der Inhalt sich vom Spielstand unterscheidet.
- 03.12.2026, Testspiel-.sav (Nicos 4c-Test, „Gefangen: Elevoltek“ bei jedem neuen Run): Das Spiel schreibt den **Box-Block nur,
  wenn sich die Boxen geändert haben**. Neuester General-Block in Hälfte 2 (Zähler 71, 56:45:30), neuester Box-Block in Hälfte 1
  (46/62, mit Elevoltek; Hälfte 2: 45/61, 48 statt 49 Pokémon). Die Ladepuffer im RAM sind je eine Hälfte → der neuere Puffer
  hat alte Boxen; die Live-Kopie nach „Weiter“ setzt beide richtig zusammen. Der Run griff im einen Lesevorgang zwischen
  Kopie-Wechsel und „zweimal gleich“ noch den Puffer (Fix: `Locator::runSave`).
- 06.12.2026, Dumps `vor-trainer`/`nach-trainer` (Testspiel, Route-219-Trainer): Diff im General-Block → Geld, Spielzeit,
  Team (EP), `0xE46` (`VAR_TOTAL_TURNS_LAST_BATTLE`), **`0x10C3` Bit 0 = Flag 1720 = Trainer 360**, Pokédex (gesehen),
  `0x5738`/`0x61B4` (unbekannt, vermutlich Rekorde/Kampfbericht). → Flag-Feld `0xFEC`, Variablen `0xDAC` (Details 8.4).
  Speichern zwischen den Dumps ist egal (RAM = Live-Stand).

---

## 15. Aktueller Stand (am Ende jeder Session aktualisieren)

### Kurz (Übergabe für die nächste Session)
- **Stand 06.12.2026, später Abend (letzte Session):**
  - **Story-Marker (5b) fertig:** gebaut, von Nico getestet (A + B: neues Spiel, Rivale 203 → Veit; dazu selbst
    probiert: Pokémon überlevelt, dann Arenaleiter besiegt – alles richtig), committet `b2f9dab9` + „Projektgedächtnis:
    Stand nach 5b“, **gepusht**. Details „Was gebaut ist (Phase 5)“ → „5b Story-Marker“.
  - Nicos Spielstände (OneDrive-Run 56:41 und Testspiel) haben beide den **Champ-Titel**. Für Live-Tests vor der Liga:
    neues Spiel im Testspiel; Sicherung `C:\dev\pokehub\testspiel\sicherung-56h-champ.sav` (= aktuelle Testspiel-.sav,
    Nico hat im neuen Spiel nicht gespeichert). Test-Run-Dateien gelöscht → `%APPDATA%\PokeHubEmu\runs\` **leer**.
- **Stand 06.12.2026, abends:**
  - **Phase 5 (Run-Seite) von Nico im Spiel getestet – alles ok** (Testanleitung unten, Champ-Fall, Friedhof per K.O.).
    Committet als `862f0cb5` („PokéHub 5: Run-Seite …“) + „Projektgedächtnis: Stand nach 5“, **beides gepusht**.
  - Run-Datei vom Testspiel (06.12., 18:57, Test-Tod Vulnona) gelöscht → `%APPDATA%\PokeHubEmu\runs\` wieder **leer**.
- **Stand 06.12.2026, nachmittags:**
  - **Trainer-/Story-Flags erforscht (fertig, noch nicht eingebaut):** Flag-Feld und Variablen im General-Block gefunden,
    Story-Kämpfe haben eigene Marker – komplette Tabelle in **8.4**. Nicos Dumps `vor-trainer`/`nach-trainer` liegen in `fixtures/`.
- **Stand 04.12.2026:**
  - Phasen **0–4 fertig, getestet, gepusht** (4 = Ereignisse, Run-Zustand, Tot-Markierung, Level-Cap, Verlauf; inkl.
    Fix „Gefangen: Elevoltek“ → `Locator::runSave()`). Pläne: Phase 4 `C:\Users\Cziec\.claude\plans\fizzy-imagining-beacon.md`,
    Phase 5 `C:\Users\Cziec\.claude\plans\ethereal-seeking-glade.md`.
  - **Phase 5 (Run-Seite):** Nico wollte **keine Routenliste** (→ Phase 8), dafür **Kämpfe** (Arenen, Rivale, Galaktik,
    Top Vier) und **Friedhof**. Testbilder A/B/C → Nico wählte **C „Dein Weg“**. Danach auf Nicos Wunsch: nächster Kampf
    **immer ganz oben**, Geschafftes eingeklappt (aufgeklappt ebenfalls als Weg), **Champ-Titel** erkannt (`gameClear`).
    Gebaut, von Nico getestet, committet (06.12.). Details „Was gebaut ist (Phase 5)“.
  - Neu in Abschnitt 10: **Verschwunden ≠ Verlust** im Duo (Link kam nicht zustande / doppelte Fossilien) – für Phase 7.
- **Als Erstes in der neuen Session:**
  1. ~~Run-Seite testen + committen~~ ✓ erledigt (06.12.).
  2. ~~Story-Marker einbauen~~ ✓ gebaut, getestet, committet, gepusht (06.12.).
  3. **JETZT dran: Nachspiel** (Nicos Wunsch; erst recherchieren, dann Plan zeigen): nach dem Champ-Titel anklicken, ob es weitergeht → 11 Nachspiel-Kämpfe als Weg
     (Details „Was gebaut ist (Phase 5)“). Marker dafür vorher genauso in pret suchen (Kampfareal, Kahlberg, Revanchen).
     **Achtung:** Die pret-Skripte (`res/field/…`) liegen **nicht** mehr im Cache (Teil-Klon hat nur `res/pokemon|moves|items`,
     `generated/`) → Sparse-Checkout um `/res/field/` erweitern oder Dateien von GitHub lesen. Normale Trainer (Kampfareal,
     Revanchen?) gehen evtl. über `trainerDefeated` – prüfen, ob die Revanchen eigene Trainer-IDs haben.
- **Git:** Fork `C:\dev\pokehub\melonDS` (`origin` = `NicoCzieczor/melonDS`, `upstream` = melonDS-emu), Branch `master`.
  Auf GitHub bis „Projektgedächtnis: Stand nach 5b“ (direkt nach `b2f9dab9`). **Vor jedem Commit und Push Nico fragen** (Abschnitt 2).
  Hub (`PokemonHub-PWA`): diese Session nichts geändert. Git-Anmeldung über den Credential Manager. Fork-Config `core.safecrlf=false`.
- **Wichtig zum Testen:**
  - Testspiel und Nicos echter Run haben **denselben Trainer** (Nico, ID 13706/52857) → dieselbe Run-Datei.
  - Eigene Probeläufe mit umgeleitetem `APPDATA` starten (Scratchpad). Auf dem Titelbild legt die App keinen Run an
    (Spielzeit steht) → Fotos mit `shot.sh` schreiben nie in Nicos Runs.
  - Run-Ordner: `APPDATA` fehlt, wenn aus MSYS2 gestartet → Fallback `%USERPROFILE%\AppData\Roaming` (sonst zwei Orte).
  - Live-Daten (Team, Verlauf, Kampf) kann nur Nico im Spiel testen – ich habe keinen Controller. Aussehen prüfe ich per
    `previewRun`/`previewLog`/`previewRunPage` und simulierten Klicks (`SHOT_CLICKS`). Run-Seite mit Testspiel:
    `SHOT_ROM=../testspiel/…nds SHOT_DELAY=4500 scripts/shot.sh <png> run '{}' [scroll]` (Champ-Titel → alles geschafft;
    8-Orden-Fall per `'{"previewRunPage":{"next":22,"capLevel":53,"hasRun":true}}'`; „geschafft“ aufklappen = Klick
    auf die Zeile, Champ-Fall `SHOT_CLICKS="200,306@3000"`).

### Was gebaut ist (Phase 1–2)
- **melonDS-Code** – nur diese Stellen, alle mit `// PokéHub` markiert: `CMakeLists.txt` (`add_subdirectory(src/nuzlocke)`),
  `src/frontend/qt_sdl/CMakeLists.txt` (`include(…/desktop.cmake)` am Ende – Qt-Ziele aus `find_package` gelten nur in dem Ordner),
  `EmuThread.cpp` (`pokehub::onFrame(emuInstance)` direkt nach `RunFrame()`, Titel), `Window.cpp` (Titel, `pokehub::addMenu`).
- **`src/nuzlocke/core/`** (C++17, ohne Qt/melonDS): `log`, `session` (`onFrame`, `requestRamCopy`), `game_data` (lädt die JSON),
  `games` (Spiel am ROM-Code erkennen), `type_calc`, `pokedex` (Suche, Entwicklungen, Fundorte, Ei-Attacken), `catch_calc`
  (= Hub `Catchrate` `probGen34`), `damage_calc` (= Hub `DamageCalc` Gen 4), `nds_rom` (NitroFS + NARC), `rom_data`
  (`gameDataFromRom`, `romDataFingerprint`). JSON über `third_party/nlohmann` (v3.11.3).
- **`src/nuzlocke/desktop/`**: `PokeHub` (Menü „PokéHub“: öffnen Strg+P, Entwickler → RAM-Dump/Log), `PokeHubPanel` (eigenes
  QML-Fenster 412×860, transient zum Spielfenster, rechts daneben, 1,5 s nach Start vorgeladen; Tasten Strg+P/Esc per Event-Filter;
  Bildschirmfoto-Modus), `PokeHubBridge` (QML-Singleton `Hub`, `import PokeHub` – ruft nur den Kern auf), `PokeHubData`
  (`originalData()` aus qrc, `romData(emu)` aus der geladenen ROM), `PokeHubNet` (Disk-Cache `build/pokehub-cache` für Sprites/
  Symbole), `PokeHubLogDialog`, `pokehub.qrc`, `icons/`, `qml/`.
- **QML** (`desktop/qml/`): `Main` (StackView, `openPage(key, props)`), Seiten `HomePage`, `TypesPage`, `PokedexPage`, `PokemonPage`,
  `CatchPage`, `DamagePage`; Bausteine `Theme` (Singleton: Farben, `tint`, `typeColors`, `spriteUrl`, …), `Card`, `MenuWindow`/
  `MenuRow`, `TypeChip`, `TypeIcon`, `EffectRow`, `Segmented`, `Toggle`, `Stepper`, `Picker`, `SearchBox`, `MonPicker`.
- **Daten:** `tools/pokehub/gen-data-pt.mjs` → `src/nuzlocke/data/pt-original.json` (≈ 750 KB, im Repo; Anleitung
  `tools/pokehub/README.md`). Quellen: pret/pokeplatinum (Teil-Klon `C:\dev\pokehub\cache\pokeplatinum`), PokeAPI-CSV
  (`cache\pokeapi`), Hub `data-pt.js` (Namen), `DamageCalc/mechanics.js` (`chartFor(4)`), `Karte/platin.json` (Fundorte).
  18 Typen, Nr. 17 = „???“. Formen: pret nur mit eigenen Werten (Deoxys, Burmadame, Giratina, Shaymin, Rotom), restliche Gen-4-Formen
  aus PokeAPI (`look: true` = Werte der Grundform). Rotom-Formen sind in Platin alle Elektro/Geist (richtig so).
  `key` an Attacken/Fähigkeiten = PokeAPI-Bezeichner (pret schreibt manche anders). Fundorte: Hub `Karte/platin.json`, Feld `t` =
  Begegnungstabelle (ein Ort kann mehrere haben, z. B. Route 204) – darüber ordnet 2g die ROM-Tabellen den Orten zu.
- **Bilder (online + Cache, nie im Repo):** Sprites `PokeAPI sprites/pokemon/versions/generation-iv/platinum/[female/]<name>.png`,
  `<name>` = Nr., Form mit eigenem PokeAPI-Eintrag = dessen Nr. (z. B. 10013), sonst `<Art>-<Form>` (201-b); Weibchen-Sprites für
  93 Arten (Hub `femaleSprites`). Bälle `sprites/items/<key>.png`. Typ-Symbole aus Hub `Typrechner/Types.png` (eigentlich WebP).
- **ROM-Daten (2g):** beim Öffnen/Aktivieren von PokéHub (`refreshLoadedGame`) aus der Cart-ROM (`NDSCartSlot.GetCart()->GetROM()`)
  gelesen, ≈ 4 ms, zwischengespeichert per Fingerabdruck. Dateien: `pl_personal.narc`, `wotbl.narc`, `evo.narc`, `pl_waza_tbl.narc`,
  `pl_enc_data.narc`. Namen/Texte/Ei-/Tutor-Attacken bleiben Original. Nur Platin. Bridge: `dataSource` (Standard „rom“, wird
  **nicht gespeichert**), `romAvailable`, `romSummary`, `dataLabel`, `revision`. Startseite: Karte „Daten“ mit Schalter
  Original | Aus dem Spiel. Nicos Random-ROM: 490 Fundorte, 33 Entwicklungen, 342 getragene Items anders; Werte/Learnsets/Attacken gleich.
- **Prüfungen gegen den Hub (Muster für jeden Rechner):** Kern-Funktion → `build/nuzlocke_check.exe <daten.json> <modus>` (JSON) →
  `tools/pokehub/check-*.mjs` schneidet den echten Hub-Code aus und vergleicht. Ergebnisse: Typen 5202 Kombinationen, Fangrate
  4 493 Lagen, Schaden 6000 Fälle, ROM (`rom <nds>`, Original-ROM) – jeweils **0 Abweichungen**. Random-ROM liefert bei `rom`
  zusätzlich `forms: 5` (kommt von der ROM selbst, mit alter Formen-Reihenfolge gegengeprüft).

### Was gebaut ist (Phase 3)
- **3a (03.12.2026):** `core/pk4` (`decryptPk4`, `partyStatsPlausible`, `readPokemon` → `Pokemon` mit allen Feldern aus 8.1,
  `key()`, `levelFromExp`, Box-Werte berechnet) und `core/save_block` (Platin-Offsets in `nuzlocke::pt`, `readSaveBlocks` →
  Trainer/Team/Boxen/Pension/`badSlots`, `readTrainer`, `readPlayTime`, `crc16Gen4`, `findSaveFileBlocks` für .sav/.dsv/AR).
  Gleicher Code für .sav und RAM (Blockanfang übergeben). Daten: `chars`, `metLocations`, Formen in Spiel-Reihenfolge (8.1).
  `GameData::formIndex/battleData/metLocation`. Kaputte Pensions-Plätze landen (anders als im Hub) auch in `badSlots`.
- Prüfung: `nuzlocke_check <daten> sav <datei.sav | ram.bin offset>` + `tools/pokehub/check-save.mjs` (Hub `PtSave.parse`,
  `SoulLink.monKey`, `HubSave.locName`): Testspiel-.sav, RAM-Dump `test-phase1.bin @0x27E390` und `--random 40`
  (≈ 10 000 Zufalls-Pokémon, verschlüsselt mit Hub `encryptPK4`) – **0 Abweichungen**.
- **3b (03.12.2026):** `core/locator` (`findSaveBlocks`: Team-Kopf 6/1–6 → Team gültig → Trainer-ID passt → Spielzeit
  plausibel; `Locator::update`: Auswahl zuletzt weitergelaufene Spielzeit > höhere > bisherige, „zweimal gleich“ per
  FNV-Fingerabdruck ohne Spielzeit, `LOST_AFTER` 8; liefert `shared_ptr<const LiveSave>` mit Rohbytes). `Session`: Emu-Thread
  kopiert alle 15 Frames den RAM, wenn der Worker frei ist (`workPending`), `std::thread` sucht; `live()`/`liveRevision()`.
  Entschlüsselt wird beim Empfänger im UI-Thread (Spieldaten sind nur dort). Entwickler-Fenster `PokeHubLiveDialog`.
  `pokehub::sessionFor` öffentlich. Tests: `nuzlocke_check … ram <dump>` und `… locator-test <dump>` (23 Szenarien ok).
  Nach Nicos 1. Test: kein Wechsel auf eine ältere Kopie, solange die frischere nur kurz ungültig ist; ungültige
  Lesevorgänge unterbrechen „zweimal gleich“ nicht. Diagnose: `explainSaveBlock` (Grund + Flags @0x04, erkennt
  „liegt unverschlüsselt“), `SaveRegions`/`describeChanges` (welcher Bereich), Log ab 2 s Hängen (Minuten-Statistik
  wieder entfernt – Spam),
  `Session::setDiagnosticsDir` → Auto-Dumps nach 5/15 s Hängen (max. 4 pro Start, Desktop: `fixtures/`).
- **3b+ Kampf-KP (03.12.2026):** `pk4`: `decodePk4` (Zwischenstände, von `readPokemon` benutzt) und `encryptPk4`.
  `locator`: `findParties` (alle Team-Strukturen, Vorfilter: Platz 1 oder 2 gültig) → `saveBlocksFrom` (Spielstände) und
  `mergeParty`: je Team-Pokémon (Schlüssel) die **zuletzt geänderte** Kopie; neu gesehen zählt nur der Spielstand sofort,
  Kopien erst bei Änderung (liegengebliebene gewinnen nie); Gleichstand → Spielstand; Wechsel der Spielstand-Kopie löscht
  die Beobachtungen. Das Team wird sauber verschlüsselt in `LiveSave::general` eingesetzt (Fingerabdruck stabil bei
  Zwischenständen), `LiveSave::partyFromBattle` je Platz. Live-Fenster zeigt „(Kampf)“.
  Test: `nuzlocke_check … battle-test fixtures` (Nicos Kampf-Dumps in Reihenfolge, alles ok); `locator-test` 24 ok;
  check-save weiter 0 Abweichungen (auch `--random 40`).
- **3c Team-Seite (03.12.2026):** Bridge: `Hub.live` (QTimer 250 ms fragt `Session::live()`; entschlüsselt nur bei neuem
  Stand oder Datenwechsel, `readSaveBlocks` mit der gewählten Datenquelle) → `{ state: none|other|search|live|lost,
  inBattle, trainer, party, daycare, boxed, currentBox, boxNames }`, Pokémon als `monMap` (Name, Form, Sprite/Icon, KP,
  Status-Kürzel, Typen, Item, Wesen, Fähigkeit, Attacken mit AP, Fangort/-level/-datum, Ball + PokeAPI-Key aus der
  Ball-Liste von `catch_calc`, OT). `Hub.liveBox(i)`, `Hub.liveRevision`, `Hub.log(text)` (QML → pokehub.log).
  QML `TeamPage`: Umschalter Team | Boxen, 2 × 3 Kacheln wie im Spiel (`MonTile`: Icon 2× auf Kreis, Name, ♂/♀, Lv,
  Status-/K.O.-Plakette, KP-Balken grün/gelb/rot, K.O. rötlich + Icon grau, Kampf-Werte = Rand in Akzentfarbe, oben
  „Live“/„Kampf läuft“/„Letzter Stand“), Boxen 6 × 5 mit ‹ Boxname ›, Details als Popup von unten (Sprite, Typen, KP,
  Item/Wesen/Fähigkeit/EP, Attacken, Fang, Trainer, „Im Pokédex ansehen“). Hinweise „Kein Spiel läuft“, „Suche …“,
  „Nur Platin“. Startseite: Abschnitt „Mein Spiel → Team“ (zeigt die Namen), Symbol `icons/team.svg`.
  `Theme.iconUrl` (PokeAPI `generation-vii/icons`, 40 × 30, nur ganze Vielfache), `Theme.statusColor`, `Theme.faintRed`.

### Was gebaut ist (Phase 4)
- **4a (03.12.2026):** `core/tracker` = Port von Hub `LiveTest/live-diff.js`: `makeSnapshot(SaveContents)` → `RunSnapshot`
  (Trainer, Spielzeit, Orden, `MonSnap` je Schlüssel in Reihenfolge Team/Boxen/Pension, Doppelgänger „#2“),
  `diffSnapshots(a, b)` → `RunEvent` (switch, rewind, badge, catch, gift, egg, faint, heal, hatch, evolve, level, move,
  gone – Reihenfolge wie Hub), `sameRun`, `counts`, `eventName`. Test `nuzlocke_check … tracker-test [fixtures]`: alle
  14 Fälle aus Hub `tests/live-diff.test.cjs` + Nicos Kampf-Dumps (genau ein `faint` Vulnona, sonst nichts) – grün.
- **4b (03.12.2026):** `core/run_state`: `RunTracker::update(snapshot)` (Grundstand bei neuem Run, sonst
  `diffSnapshots` gegen den letzten Abzug – auch über Neustarts, der wird mitgespeichert), `tick(playTime)` (fehlende
  Pokémon nach `GONE_AFTER` = 30 s Spielzeit „weg“; bekannte Schlüssel nie neuer Fang → PC-Cursor ok), `revive(id)`,
  `flush()` (JSON über .tmp ersetzen + `.events.jsonl` anhängen). `RunMon` (Herkunft baseline/starter/catch/gift/egg,
  Fangdaten, Schicksal alive/dead/gone, Tod mit Zeit/Level/Art), `RunLogEntry`, `describeEntry` (deutsche Log-Zeile).
  Starter-Regel wie Hub (Fangort 16, Lv 5, kein Ei-Ort). Session: `setGameData`, `setRunDir`, `run()`/`runRevision()`,
  `reviveMon(id)`; `trackRun` im Worker nach dem Freigeben des RAM-Puffers, speichert sofort bei Ereignissen, sonst
  ≤ alle 30 s, und im Destruktor. `LocatorStatus::playTime`. Desktop: `%APPDATA%\PokeHubEmu\runs\` (Log zeigt den Pfad),
  Original-Spieldaten an alle Sessions. Test `nuzlocke_check … run-test [fixtures]` (16 Fälle + Dumps) grün.
- **4c (03.12.2026):** Daten: `levelCaps` (Hub `Duo/level-caps.js` 'platin' per vm mit document-Platzhaltern + deutsche
  Namen per Regex aus Hub `RunDashboard/app.js` `platin.de`, Reihenfolge über die englischen Namen geprüft) →
  `GameData::levelCaps` (`LevelCap`: cap, de, en, type, final). `RunLogEntry::badges` (Orden zu dem Zeitpunkt), hatch mit
  Ort. Bridge: `Hub.run` = `{ dead: {Schlüssel: {level, time}}, cap: {level, name, final, over} }` (Cap = Eintrag
  „Anzahl Orden“, drüber nur lebende Team-Pokémon), `Hub.runLog` (fertige Texte: type, name, sub, species, time, chapter,
  badge), `Hub.reviveMon(key)`; `pollLive` → `refreshLive` + Run per `Session::runRevision`. Orden-Bild:
  `Theme.badgeUrl(bit)` = PokeAPI `sprites/badges/(25 + bit).png` (Bit = Orden-Nr. laut pret `generated/badges.txt`:
  0 Kohle … 7 Leucht; Bilder 25/26/27/29/32 angesehen). Orden-Karte: „Orden Nr. N“ + Arenaleiter = `levelCaps[N − 1]`.
  QML: `TeamPage` (tote Kachel, Cap-Leiste, Lv ▲, Tot-Hinweis + Rückfrage → `Hub.reviveMon`), `HistoryPage` (Karten,
  „Wichtig | Alles“), Startseite „Verlauf“. Foto-Hooks: `previewRun` (Team), `previewLog` (Verlauf).
  Foto-Modus liest `POKEHUB_SHOT_PROPS` jetzt als Unicode (vorher gingen „·“, „→“ kaputt → leere Seite).
  Nach Nicos 1. Test: (1) Run zählt nur, wenn die Spielzeit der gewählten Kopie läuft (`LocatorStatus::ticking`,
  Session `trackedSave`) – der Ladepuffer auf dem Titelbild ist teils überschrieben und lieferte einen falschen Grundstand
  („Gefangen: Elevoltek“ direkt nach dem Laden). (2) Totes Pokémon freigelassen → Eintrag „gone“ mit `from = 1`
  („… – war tot“), bleibt tot. (3) Minuten-Statistik im Log entfernt (war Spam); Hänger ≥ 2 s werden weiter gemeldet.
  Nach Nicos 2. Test (Tod, Zurücknehmen, Freilassen ok): (4) „Gefangen: Elevoltek“ kam trotzdem bei jedem neuen Run – nach
  dem Wechsel auf die laufende Kopie lag in `Locator::save()` bis „zweimal gleich“ noch der Ladepuffer-Stand (alte Boxen,
  Forschungsnotiz 14). Neu `Locator::runSave()` (nur Stand der gewählten, laufenden Kopie), Session benutzt nur den.
  Szenario „Titelbild → Weiter“ in `locator-test` (jetzt 28 ok).

### Was gebaut ist (Phase 5)
- **Daten:** `fights` in `pt-original.json` (28 Story-Kämpfe aus Hub `Bosse/bosses.json` `story`, pret-Trainer-IDs je Starter,
  höchstes Gegner-Level – in allen Starter-Varianten gleich, deutsche Klasse/Name aus Hub `Karte/trainer-classes.js`,
  Cap-Index = Arenen + Top Vier + Champ der Reihe nach = `levelCaps`, Orden-Bit aus Hub `SaveViewer/hub-save.js` `badges`
  mit Stadt gegen den Kampfort geprüft). `GameData::fights` (`Fight`), `nextFight(d, badges, champion)` (alles bis zur
  letzten geschafften Arena; **Champ-Titel** `TrainerInfo::gameClear` → alle geschafft – Nicos Testspiel hat ihn, erst
  übersehen), `capFrom(d, from)` (nach dem Champ: kein Cap, Team-Seite blendet die Leiste aus). Test `fights-test` (8 ok).
  (Seit 5b: Fortschritt über die Story-Marker, siehe unten.)
- Nach Nicos 1. Blick (04.12.2026): **der nächste Kampf steht immer ganz oben** – „Dein Weg“ beginnt bei „DU BIST HIER“,
  darunter die offenen; geschaffte Kämpfe eingeklappt („✓ 22 Kämpfe geschafft · anzeigen“, aufgeklappt als schmale Liste
  in Spielreihenfolge mit Orden). Team-Leiste: „(Top Vier)“ nicht mehr beim Champ.
- Nach Nicos 2. Blick: aufgeklappte geschaffte Kämpfe **auch als Weg** (Baustein `PathStep`: blaue Linie, Orden farbig,
  Trainer grau) statt Häkchen-Liste – gebaut und fotografiert (Champ-Fall und 8-Orden-Fall).
- **Nachspiel (Nico):** Nach der Liga (Champ-Titel) soll man **anklicken können, ob es weitergeht** → dann die 11
  Nachspiel-Kämpfe aus Hub `bosses.json` `post` als Weg (Kampfareal, Kahlberg, Top-Vier-/Champ-Revanche, Rivale
  Überlebensareal). Wahl im Run speichern (`RunState`, Warteschlange wie `reviveMon`). Erst zusammen mit den
  Trainer-Flags bauen – ohne sie kann die App im Nachspiel nichts abhaken (keine Orden mehr).
- **Bridge:** `Hub.runPage` (`buildRunPage`: Kämpfe mit Rivalenname aus dem Spielstand, `next`, `capLevel`, Orden in
  Arenen-Reihenfolge, Bilanz Pokémon/Tot/Verschwunden, Friedhof neueste zuerst, Verschwundene). `Hub.run.cap` jetzt über
  `capFrom(nextFight)` – gleiche Logik wie die Run-Seite, Ergebnis wie bisher (Test „Cap nach 0 … 8 Orden“).
- **QML:** `RunPage` (Variante C: Kopf mit Trainer-Bild + großem Cap, Orden, Bilanz; „Dein Weg“ = senkrechte Linie, Orden
  als Knoten, „DU BIST HIER“, geschaffte Trainer grau, Trainer-Bild als 48-px-Ausschnitt in Originalgröße; Friedhof als
  Gräberfeld, 4 Spalten). Trainer-Bilder online aus dem Hub: `https://nicoczieczor.github.io/Pokemon-Hub/Bosse/sprites/
  <klasse klein>.png` (80 × 80). Startseite „Mein Spiel → Run“ (zeigt den nächsten Kampf + Cap), `icons/run.svg`.
  Foto-Hook `previewRunPage` (überschreibt einzelne Felder von `Hub.runPage`).
- Foto-Modus: Scrollen (`POKEHUB_SHOT_SCROLL`) jetzt 400 ms **vor** dem Foto und nach einmal Zeichnen – vorher bei 500 ms,
  da standen spät kommende Daten (Hub.runPage) noch nicht in der Seite.
- **Trainer-Flags → gelöst 06.12.2026 (8.4):** Das Flag-Feld liegt doch bei PKHeX' `0xFEC`; die frühere Suche fand nichts,
  weil **Story-Kämpfe kein Trainer-Flag setzen** (dort alles 0), sondern eigene Marker.
- **5b Story-Marker (06.12.2026, gebaut + von Nico getestet):**
  - Daten: `gen-data-pt.mjs` liest pret `generated/vars_flags.txt` (`enumList`: C-enum-Regeln) und gibt jedem Kampf
    `done: {kind: party|badge|var|flag, id, min}` (Tabelle `STORY_DONE`, Namen statt Nummern; prüft `VARS_START` 0x4000,
    `VARS_END` 0x4120, `TRAINER_DEFEATED_FLAGS_START` 0x550; warnt bei fehlendem Marker). Rivale Route 201 = **Team
    vorhanden** (zählt damit schon während des ersten Kampfs). `GameData`: `StoryMarker`, `Fight::done`.
  - Kern: `save_block` `pt::VARS/VAR_FIRST/VAR_COUNT/FLAGS/FLAG_COUNT (0xB60)/TRAINER_FLAGS`, `readVar`, `readFlag`,
    `trainerDefeated`, `readFightsDone` (Champ-Titel → alle), `SaveContents::fightsDone`, `storyMarkerBytes`.
    `game_data`: `fightsDoneByBadges` (alte Orden-Regel, nur ohne Live-Stand) + `nextFight(done)` = erster nicht geschaffter.
  - **Locator beobachtet die Marker-Bytes** (`watchGeneralBytes`, `SaveRegions::watched`, Session setzt sie aus den
    Spieldaten): Variablen/Flags gehören sonst nicht zum Fingerabdruck (manche Variablen zählen bei jedem Schritt, z. B.
    `VAR_FRIENDSHIP_INCREMENT_STEP_COUNTER`, `VAR_VS_SEEKER_STEP_COUNT` → nie den ganzen Bereich nehmen!). Ohne das käme
    ein Sieg, dessen Marker erst nach dem Dialog gesetzt wird, erst bei der nächsten anderen Änderung an.
  - Bridge: `currentFightsDone` (Live-Stand, sonst Orden aus dem Run); `runPage.fights[i].done`, `runPage.doneCount`;
    Cap über dieselbe Liste. QML: „X von 28 geschafft“ = `doneCount`; außer der Reihe Geschafftes unter „Du bist hier“ grau.
  - Test `fights-test <test.sav> fixtures` (25 ok): Marker-Nummern = 8.4, Testspiel ohne Titel alle erfüllt, Szenarien
    (Top-Vier-Flags gelöscht → Herbaro 53, + Rivale offen, Flint, nur Cynthia, Speersäule, Jupiter außer der Reihe, kein
    Team), RAM: Trainer 360 vorher/nachher, Locator meldet reine Marker-Änderung nur mit Beobachtung.
- **Routenliste (für Phase 8, Recherche fertig):** Hub `locations.js` `encounterList('platin')` (67 Orte, Reihenfolge
  `LOCATION_ORDER`), Zuordnung Fangort → Route wie Hub `SaveViewer/main.js` `duoRoute()` (Starter → „Starter-Pokémon“,
  Ei-Ort vor Fangort, Aliasse `DUO_ROUTE_ALIAS.pt`). Ohne passenden Fangort-Namen: Starter, Turm der Ruhenden (im Spiel
  „Route 209“), Sendeturm / Geschenk, Wandernde → Umhängen von Hand nötig.

### Werkzeuge & Abläufe
- Bauen: `scripts/msys.sh "cmake --build build -j\$(nproc)"` (dauert → ggf. im Hintergrund, nach `error` filtern). Nur Kern:
  `--target nuzlocke_check`. Starten: `scripts/start-pokehub.cmd`. Log: `build/pokehub.log` (pro Start neu).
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
  Optional `SHOT_ROM=../testspiel/<…>.nds` (mit Spiel starten) und `SHOT_SOURCE=original|rom`. Bricht ab, wenn PokeHubEmu läuft.
  Bilder in den Scratchpad, nicht ins Repo. Sprites/Symbole kommen übers Netz – im Bild fehlen manchmal noch welche (Ladezeit).
- `qmllint` (`/c/msys64/ucrt64/bin/qmllint.exe`): Meldungen `import`/`unqualified` (Hub kommt aus C++) und `comma` (bewusst, s. u.) ignorieren.
- **Umgebungsvariablen kommen aus Git Bash nicht in MSYS2 an** (nur `MSYSTEM`) → direkt in den `-lc`-Befehl schreiben.
- Lange Heredocs mit Anführungszeichen scheitern im Bash-Tool → Text per Write in eine Datei schreiben.
- Testspiel: nur Kopien in `C:\dev\pokehub\testspiel\` (`Platin-Random-2026-10-27-0054.nds/.sav`). Originale in
  `C:\Users\Cziec\OneDrive\Desktop\Neuer Ordner\Pokemon\Pokemon Platin\` (DE-ROM + Random-ROM + aktueller Run, 8 Orden **und Champ-Titel**, 56:41 – geprüft 06.12.) nie anfassen.
- `.sav` schnell prüfen: Node lädt Hub `data-pt.js` per `vm` (`window.PT_DATA`) und `pt-save.js` per `require` → `PtSave.parse(buf, D)`.
- Fixtures (`melonDS/fixtures/`, nicht in Git, je 4 MB Main-RAM): `test-phase1.bin` (Testspiel kurz nach dem Laden, 2 Kopien
  A/B), Kampf-Dumps vom 03.12.2026 `IMKAMPF`, `kampf-besiegt`, `kampf-start`, `kampf-schaden` (Rossana 118/158),
  `nach-kampf`, `nach-kampf-spaeter` – benutzt von `locator-test`, `battle-test`, `tracker-test`, `run-test`;
  `vor-trainer`/`nach-trainer` (06.12., Trainer-Flag, 8.4). Diff-Skript für Dumps war nur im Scratchpad – bei Bedarf neu
  (General-Block der Live-Kopie byteweise vergleichen, Adresse per `nuzlocke_check … ram <dump>`).
- Alle Kern-Prüfungen auf einmal: `build/nuzlocke_check.exe src/nuzlocke/data/pt-original.json <test> …` mit
  `locator-test fixtures/test-phase1.bin`, `battle-test fixtures`, `tracker-test fixtures`, `run-test fixtures`,
  `fights-test ../testspiel/Platin-Random-2026-10-27-0054.sav fixtures`;
  Hub-Gegenproben `node tools/pokehub/check-save.mjs --hub … <.sav> [--ram …] [--random 40 <vorlage.sav>]` und die alten
  `check-types/-catch/-damage.mjs`.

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

### Nächster Schritt: Nachspiel (Plan in „Kurz“, Schritt 3)
**Testanleitung 5b (von Nico am 06.12. bestanden, als Vorlage)** (A Pflicht = nichts kaputt; B = echter Live-Test, ≈ 20–30 min):
- A1. App starten, PokéHub → „Mein Spiel → Run“ ohne Spiel: „0 von 28 geschafft“, oben Rivale Route 201.
- A2. Testspiel laden, „Weiter“, ein paar Sekunden → „Alle Story-Kämpfe gewonnen“, „28 von 28 geschafft“; Team-Seite ohne Cap-Leiste.
- A3. Kurz spielen: Team/Boxen/Verlauf laufen wie vorher (z. B. Pokémon in die Box → nach 1–2 s sichtbar).
- B1. Testspiel, auf dem Titelbild **„Neues Spiel“** (Sicherung `testspiel\sicherung-56h-champ.sav` liegt bereit).
  Bis zur Starter-Wahl kann die Run-Seite noch den alten Stand zeigen (Ladepuffer im RAM).
- B2. Starter gewählt → Run-Seite: „1 von 28“, Du bist hier = Rivale Route 203, Cap 14 (Veit).
- B3. Rivale auf Route 203 besiegen → innerhalb von 1–2 s: Du bist hier = Arenaleiter Veit, „2 von 28“.
- Danach: Sicherung zurück auf die Testspiel-.sav kopieren, neue Run-Datei (anderer Trainer) in `%APPDATA%\PokeHubEmu\runs\`
  löschen, und die vom Testspiel-Trainer (Nico-13706-52857), falls beim Test entstanden.

**Testanleitung Run-Seite (Phase 5, von Nico am 06.12. bestanden)** (Testspiel; danach dessen Run-Datei wegräumen):
1. App starten, PokéHub öffnen (noch ohne Spiel) → „Mein Spiel → Run“: Kopf „Rivale Barry, Route 201“, Hinweis
   „Starte dein Spiel …“, darunter der Weg mit allen 28 Kämpfen, nichts abgehakt.
2. Testspiel laden (hat den **Champ-Titel**), „Weiter“, ein paar Sekunden laufen → Run-Seite: Kopf „Geschafft – Alle
   Story-Kämpfe gewonnen“, kein Cap, alle 8 Orden farbig, Bilanz mit Zahlen; „✓ 28 Kämpfe geschafft · anzeigen“ klappt die
   Liste auf. (Ohne Titel, z. B. echter Run mit 8 Orden: „DU BIST HIER“ ganz oben beim Rivalen an der Liga, Cap 53.)
3. Team-Seite: keine Cap-Leiste, keine ▲ mehr (nach dem Champ gibt es keinen Cap).
4. Ein Pokémon K.O. gehen lassen → Friedhof auf der Run-Seite zeigt es (rötlich, ☠ Lv, Fangort); Tot-Zahl im Kopf +1.
5. Trainer-Bilder/Orden laden beim ersten Mal kurz aus dem Netz.

**Kleinkram, falls Zeit:** Datenquelle-Wahl speichern; Fangrate-Seite auf `MonPicker` umstellen; Gegner-Level der Kämpfe
aus der ROM (Randomizer kann Trainer-Level ändern – Hub `Bosse/rando.js` liest sie aus der ROM).

### Offene Entscheidungen (Nico fragen, wenn sie relevant werden)
- Fork evtl. umbenennen (z. B. `PokeHub-Emu`) – dann `git remote set-url origin …`.
- Duo-Format kompatibel zum Web-Hub (iPhone liest mit) oder eigenes? (Phase 7)
- App-Name und `applicationId` für Android; `nuzlocke-core` als Submodul oder Kopier-Skript?

### Geklärt
- ROM-Sprache **Deutsch**; sie spielen **randomisiert** (→ Basiswerte/Learnsets nie zur Plausibilität, siehe 2).
- Seiten: QML + Material, eigenes Fenster, mobil zuerst; Daten Original + ROM mit Schalter (2g).
- **K.O. = sofort tot** (Nico, 03.12.2026), aber **von Hand zurücknehmbar** (z. B. wenn ein K.O. nicht zählen soll).
- **Regeln:** nur Gentlemen's Agreement zwischen Nico und Freund → die App **erzwingt keine Klauseln** (Dupes, Shiny,
  Geschenke …), sie zeichnet nur auf und zeigt an. Entscheidungen treffen die Spieler.

### Bekannte Probleme / Grenzen
- Story-Kämpfe einzeln erkannt seit 5b. Grenzen: ohne Live-Stand (kein Spiel) nur über die Orden des Runs; Rivale
  Route 201 zählt schon, sobald das Team da ist. Gegner-Level der Kämpfe sind Originalwerte (Randomizer kann sie ändern).
- Kein Spielstand **vor** der Liga als Fixture (OneDrive-Run und Testspiel haben beide den Champ-Titel) – Szenarien im
  Test entstehen durch gezieltes Zurücksetzen von Flags/Variablen.
- Foto-Läufe mit `SHOT_ROM` hinterlassen evtl. Diagnose-Dumps `fixtures/auto-kein-stand-*.bin` (Titelbild: Ladepuffer
  ändert sich, Locator „hängt“ ≥ 5 s) – vermutlich so entstanden `auto-kein-stand-20339.bin` (04.12., 12:41); harmlos.
- Tod ohne Ort (Map-ID noch unbekannt, 8.3) – nur Level und Spielzeit.
- Box-Level kommt aus den Original-Wachstumskurven (der Run-Worker bekommt die Originaldaten); bei Randomizern mit
  geänderter Wachstumskurve wäre das Level in Boxen evtl. falsch (nur Anzeige).
- `qmllint` meldet in `HistoryPage.qml` zweimal `parent.modelData` (Loader) – harmlos, läuft.
