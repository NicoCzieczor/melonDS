# PokéHub Emu – Archiv (Projektgeschichte)

> Ausgelagert aus `C:\dev\pokehub\CLAUDE.md` am 14.12.2026 (Nico: die .md war zu lang – sie geht bei jeder Anfrage
> komplett mit). **Wird nicht automatisch geladen.** Nur gezielt lesen (Grep nach Phase/Stichwort), wenn CLAUDE.md
> hierher verweist oder man Details zu einem alten Schritt braucht. Inhalt wörtlich wie damals in CLAUDE.md –
> Verweise wie „siehe 15“ oder „unten“ meinen die alte Fassung. Neues Erledigtes jeweils oben im passenden Abschnitt
> einfügen.

- **A** Kopf-Notizen der alten CLAUDE.md
- **B** Übergabe-Einträge („Stand …“), neueste oben
- **C** Was gebaut ist – Details je Phase (Platin 1–5, S2/W2, 8, 7, 6, App-Symbol)
- **D** Testanleitungen (alle bestanden, als Vorlage)
- **E** Forschungsnotizen (RAM, mit Methode)
- **F** Erledigte Pläne und überholte Notizen
- **G** CLAUDE.md vor dem großen Aufräumen am 15.12.2026 – ganze Datei wörtlich (Geschichte, Begründungen, Recherche, alte Tabellen wie Platin-Story-Marker)

---

## A. Kopf-Notizen der alten CLAUDE.md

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
>
> Ergänzt am 06.12.2026 (spät): **Phase 6 Android geplant** (Schritte 6a–6h in 14, Entscheidungen in 7), melonDS Android
> geklont, Andockstellen in 7.

---

## B. Übergabe-Einträge (alter Abschnitt 15 „Kurz“, neueste oben)

**Begegnungen S2/W2, Phasen 1–5 (15.12.2026, Release 0.9.1 `7f8a08bd`):** Plan
`C:\Users\Cziec\.claude\plans\distributed-swimming-lecun.md`. Nicos Regeln: 10.1 „S2/W2“.
- **Phase 1** (`8113a70e`): Entwickler → „Mitschnitt (Kämpfe, Story)“ (`core/recorder`, `GameModule::battleTrace`/
  `storyLayout`, `Session::setRecording`; offline `nuzlocke_check …b2w2-original.json record <dumps…>`). Nicos
  Sitzung → Befund 8.5 „Kampfausgang“, Fixtures `w2-fang|sieg|flucht|trainer-start|ergebnis|weg`, Log
  `fixtures/mitschnitt-2026-12-15.log`.
- **Phase 2** (`651be961`, von Nico live getestet: gewonnen/geflohen/gefangen/Trainer): `findBattles` (S2/W2)
  meldet das Ergebnis im laufenden Kampf (`battleResult`: 5 gefangen, 3 geflohen, 4 Gegner geflohen, 0 verloren,
  1 nur mit allen Gegner-KP 0 = gewonnen), `BattleWatch::activeResult` merkt sich das letzte eindeutige (Ende erst
  nach 4 Fehl-Lesungen); Legendär/N/Traum/getarnt/Zone 518 → `STATUS_LEGENDARY` („static“), Angeln/Phänomen/
  dunkles Gras einzeln normal, Doppel „double“; `knowsBattleResult` true. Test `kampf5-test fixtures`.
- **Phase 3** (`f4be4c59`): `gen-data-b2w2.mjs` `ROUTE_ORDER` (Hauptweg nach thonky.com – Bulbapedia/StrategyWiki
  blocken Abrufe –, Abstecher inline, Nebengebiete + Nachliga dahinter) → 63 `routes` + 17 `placeAnchors`.
  Kern-Fix `encounters.cpp` `selfId`: eigener Fang ist nie Dupe seiner Erstbegegnung (S2/W2: Fang ≈ 1 s vor
  Kampfende im Spielstand). `kampf5-test` prüft Run, Route 20, Sperre, Urteil, Seite.
- **Phase 4** (Windows): keine Änderung nötig (Seiten ohne Spiel-Sperre); Nico konnte nicht live testen
  (Pokéwood-Filmszene, wollte nicht speichern) – „wird schon passen“. Foto: „Du bist hier: Vapydro City“.
- **Phase 5:** Android-Kopie + Probe-Build x86_64, Seite im AVD geprüft, Version 0.9.1, Release-Text.

**S2/W2 Phase 8 von 8 – Android (15.12.2026, Teile 1–3 von Nico getestet, Release 0.9.0 `f509e7f6`):**
**Teil 1** (Android `55cb6164`): Kotlin gibt alle `*-original.json` an den Kern (`addDataFile`), `PokeHubAndroid.cpp`
lädt je Datei + Edition bei Bedarf (`originalData`, Platin immer „platinum“), S2/W2-Modul frei, ROM-Daten für jedes
Spiel mit `romDataSummary`, `data.spriteBase/generation/speciesCount` im Live-JSON, Bilder aus dem Kern (`spriteUrl`
`@Composable`). **Teil 2** (`d06c1395`): Fangrate-Schalter aus `conditions` (Map `flags`) + `dexSteps`, Schaden nach
`atkStat`/`defStat` (Schmarotzer `stageFoeAtk`), `moveNote`, Anpassen bei Datenwechsel, Begegnungen ohne Ortsliste →
Hinweis. **Teil 3** (Desktop `2e75b563`, Android `9d426fd0`): `duo_state` Arten bis 649/Box 23, `duo::sameGame` →
verschiedene Spiele = keine Paare/kein Soul-Link-Tod/keine Partner-Sperren + `duoPage.mismatch`-Hinweis (QML + Kotlin),
`duoStarter` je Spiel, Duo-Tick mit den Daten des geladenen Spiels (Windows + Android), `duo_pipe` liest S2/W2-.sav
(`duo-partner.mjs --data`), Startbild Android (`gen-icon.mjs` → `pokehub_splash.png`, Hintergrund `#161b3f`).
Geprüft: `save5-test` +3, alle Kern-Tests, NDK-clang, echt gegen Supabase (2 W2-Testpartner → 4 Paare), AVD, Fotos.

**S2/W2 Phase 7 von 8 – ROM-Daten (15.12.2026, getestet, committet `41fcfe1f` + gepusht, Kern-Kopie Android
`c369007c`, kein Release):** `rom_data` liest S2/W2 (`a/0/1/6` Personal 76 Byte + Formen ab `formFile`,
`a/0/1/8` Level-Attacken, `a/0/1/9` Entwicklungen – Gen-5-Nummern = PKHeX `EvolutionType` 0–27, `a/0/2/1` Attacken
36 Byte, `a/1/2/7` wilde Pokémon mit Jahreszeiten). TM-Bits laufen TM01–TM95, dann VM01–VM06 (pokebw2
`PML_ItemGetTMBitMask`, nicht die Item-Reihenfolge). Saubere `Weiss2-DE.nds` ergibt **exakt** `b2w2-original.json`;
`W2-Run.nds`: 21 Entwicklungen, 610 Fundorte, Items anders. Edition muss zu den Originaldaten passen, sonst Fehler.
Windows: `romData(emu, original)` für jedes Spiel, Text aus `romDataSummary` (Kern). Dazu: Entwicklungen zum selben
Ziel = ein Weg, Tag+Nacht gleiche Bedingung = ohne Tageszeit, sonst „oder“ (`describeEvolutionsTo`, gilt auch
Platin); Fundort-Methode bricht um („Superangel (Blasen)“ überlappte).

**S2/W2 Phase 6 von 8 – Run-Seite (14.12.2026, getestet, committet `708b2bcc` + gepusht, Kern-Kopie Android
`d3463b74`, kein Release):** 23 Story-Kämpfe in `b2w2-original.json` (Liste `STORY` in `gen-data-b2w2.mjs`, Rest aus
pokebw2-Skripten/ROM: Rivale ×4, Achromas ×2, Violaceus ×2 (Tessera mit Rivale als Partner), Finstertyp, G-Cis,
8 Arenen, Top Vier, Lilia). „Geschafft“: Arenen = Orden, Top Vier = Liga-Flags, Lilia = durchgespielt-Flag, erster
Rivale = Team, alle anderen über die Orden (`fightsDoneFrom` in `save_block`). Rivale heißt wie im Spielstand (Nico:
„Melvin“, Vorschlag „Matisse“). Trainer-Bilder S2/W2 von Pokémon Showdown, Orden PokeAPI 34–42; Adressen kommen aus
dem Kern (`trainerSprites`/`badgeImages` in beiden Datendateien, QML ohne feste URLs). Tests `save5-test`/`live5-test`
erweitert.

**Git-Stand beim Aufräumen (14.12.2026, mit Hash-Verlauf):**
- **Git Android:** Fork `C:\dev\pokehub\melonDS-android` (`origin` = `NicoCzieczor/melonDS-android`, `upstream` =
  rafaelvcaetano). `master` auf GitHub = `1f0bd101` S2/W2 Phase 5 (Kern-Kopie, Android bleibt bei Platin, kein Release, 14.12.; davor `1f0410f7` S2/W2 Phase 3 (Kern-Kopie PK5 + Spielstand, kein Release, 14.12.; davor `03c76bdf` S2/W2 Phase 2 Teil 2 (Kern-Kopie Rechner Gen 5, kein Release, 15.12.; davor `a3560573` Teil 1 (Kern-Kopie mit b2w2-Daten, kein Release, 14.12.; davor `a0d7d22b` S2/W2 Phase 1; `674a284a` Release 0.8.4 Erklärung falsch entwickelt; `54f61267` 0.8.3; `9d26afe4` 0.8.2 Symbol „Spielkarte“; davor 0.8.1 `b2cfda7b`, 0.8.0 `f179d876`), lokal ausgecheckt: `master`. Fork-Config `core.safecrlf=false`.
  Jeder Push auf `master` baut die APK neu (≈ 13 min); neue `versionName` → neues Release (7).
- **Git:** Fork `C:\dev\pokehub\melonDS` (`origin` = `NicoCzieczor/melonDS`, `upstream` = melonDS-emu), Branch `master`.
  Auf GitHub bis `b16d4dd5` S2/W2 Phase 5 Live (14.12.2026; davor `222175b9` S2/W2 Phase 4 RAM-Forschung + scan5; davor `b1eba94c` save5-test Cresselia; davor `8c090e8d` S2/W2 Phase 3 PK5 + Spielstand; davor `a80e8cdc` Phase 2 Teil 2 Rechner Gen 5; davor `32484ca9` Teil 1 Daten + Nachschlagen, 14.12.; davor `1edb57a6` S2/W2 Phase 1; `eccf8fae` Erklärung falsch entwickelt; `a7aabe9b` falsch entwickelt; `7c9af8f7` Symbol „Spielkarte“; davor `28808f69` DLL-Skript, 11.12.2026; davor `6fdd915e` App-Symbol, `48e9103b` 8h). **Commit + Push ohne Rückfrage**
  (Abschnitt 2, außer Zerstörerischem).
  Hub (`PokemonHub-PWA`): diese Session nichts geändert. Git-Anmeldung über den Credential Manager. Fork-Config `core.safecrlf=false`.

- **Stand 14.12.2026, später – S2/W2 Phase 5 von 8 (Live) FERTIG.** Nicos Test bestanden („die Tests haben
  gepasst“, Log mit Weiß 2: Run begonnen mit 4 Pokémon, Trainer-/Wildkämpfe auf Route 20 erkannt, „Tod: Dragonir
  (Lv 14) auf Route 20“, „Gefangen: Azumarill (Lv 3) auf Route 20 im Superball“, Team-Seite mit Ort, Cap, KP, TOT).
  Cresselias Zeichensalat bleibt wie im Spiel (Nico: „irgendwie ist es ja doch akkurat“). Committet + gepusht
  (Desktop `b16d4dd5`, Android `1f0bd101` – Kern-Kopie + `androidModule`, kein Release). **Als Nächstes: Phase 6 von 8 – Run-Seite** (neuer Chat): Orden,
  Level-Caps über Orden (geht auf der Team-Seite schon), Story-Kämpfe für Einall (`fights` in `b2w2-original.json`
  fehlen – heute „0 von 0“; Hub `Bosse/` hat kein Einall → aus pokebw2-Trainern + Hub-Level-Caps, Marker vorerst über
  Orden, genaue Marker später mit den Trainer-Dumps aus Phase 4 Punkt 9).
- **Stand 14.12.2026, nachts – S2/W2 Phase 4 von 8 (RAM-Forschung) FERTIG** (bis auf Trainer-Dumps, die Nico später
  macht – Auswertung dann mit `scan5` + Byte-Vergleich des EventWork-Blocks, Anleitung „Testanleitung S2/W2 Phase 4 –
  Dumps“ Punkt 9). Alle Befunde in **8.5 „RAM“** und Forschungsnotiz 14. Neues Werkzeug `nuzlocke_check
  …/b2w2-original.json scan5 <dump>`. Committet + gepusht (Desktop `222175b9`, nur Werkzeug + `docs/CLAUDE.md`; Android
  unverändert, Kern nicht angefasst). **Als Nächstes: Phase 5 von 8 – Live** (neuer Chat, vorher Plan zeigen –
  größerer Umbau): S2/W2-`GameModule` (`game_b2w2`), Spielstand über SaveData→data statt Kopien-Suche; **Spielzeit und
  Zone kommen aus GameData**, nicht aus dem Spielstand → `GameModule`/Locator braucht dafür einen Weg (heute liest der
  Locator die Spielzeit aus dem Trainer-Block der Kopie; „läuft“ = Spielzeit bewegt sich; auf dem Titelbild gibt es
  keine GameData → nichts läuft → Run startet nicht – gewollt); Kampf: BattleSetup = „Kampf läuft“, Live-KP aus den
  BattleMons je Schlüssel; Team/Boxen/Fänge/Tode/Verlauf wie Platin; Run-Datei `b2w2-…`; QML „Nur Platin“ weg.
  Fixtures für Tests: `fixtures/w2-*.bin`. Cresselias kaputter Name (Bekannte Probleme) dabei mitprüfen.
- **(Vorher) Stand 14.12.2026, abends – S2/W2 Phase 4 von 8 (RAM-Forschung), Teil 1 von 2: Dump-Anleitung gegeben, wartet
  auf Nicos Dumps** („Testanleitung S2/W2 Phase 4 – Dumps“ unten). Vorher Decomp gelesen (Ergebnis in 8.5: Spielstand
  liegt als ein Puffer im Datei-Layout im Heap, geladen schon vor dem Titelbild). Dump-Funktion braucht kein
  Spielmodul (geprüft im Code), melonDS läuft im DS-Modus (`ConsoleType = 0` → 4 MB). Dumps landen als
  `fixtures/w2-*.bin` (kein Test liest den Ordner als Ganzes → stören Platin nicht). **Teil 2 von 2, wenn sie da
  sind:** Suche nach PK5-Team-Strukturen (Kapazität 6, Anzahl, 6 × 220), Bereichsanfang = Team − 0x18E00 prüfen
  (Trainer, Block-CRCs, Fußzeile), mit `nuzlocke_check …/b2w2-original.json sav <dump> <offset>` gegenlesen
  (Gen 5 mit Offset geht schon), Live-Kopie über die Spielzeit (`w2-spiel` → `w2-route`), Karte (Position-Block
  0x19500 +0x80 live?), Kampf-Kopien und K.O. (`w2-kampf-*`), Box-Änderung (`w2-box`). Ergebnisse als
  Forschungsnotiz in 14 und in 8.5. Danach Phase 5 (S2/W2-Modul im Locator).
- **Stand 14.12.2026 – S2/W2 Phase 3 von 8 (PK5 + Spielstand) FERTIG.** Nicos Test bestanden („Sieht gut aus“): Platin
  wie vorher, Team/Trainerpass im Spiel = unser Leser (Cresselia 15 64/64, Pantimos 13, Dragonir 14, Galapaflos 11,
  Nico, 5876 ₽, Spielerin). Cresselia heißt **auch im Spiel** „퉤?????????“ – das Namensfeld ist wirklich kaputt,
  Nico weiß nicht woher (nicht umbenannt). Committet + gepusht (Desktop `8c090e8d`, Android `1f0410f7` Kern-Kopie, kein Release). **Als Nächstes: Phase 4 von 8 –
  RAM-Forschung** (in einem neuen Chat): Nico macht Dumps mit `testspiel\w2\W2-Run.nds` (PokéHub → Entwickler →
  RAM-Dump; vorher Anleitung geben: welche Stellen – Titelbild, nach „Weiter“, im Kampf, nach dem Kampf, PC), dann wie
  bei Platin (8.3) den Spielstand-Bereich im RAM suchen (vermutlich am Stück, Decomp `SaveData::data`), Kampf-Kopien.
- **Stand 14.12.2026, nachts – S2/W2 Phase 3 von 8 (PK5 + Spielstand) GEBAUT, wartet auf Nicos Test** (Testanleitung
  „S2/W2 Phase 3“, Details „Was gebaut ist (S2/W2)“ → Phase 3, Fachwissen 8.5). Nico: „.md lesen und abfahrt“ → ohne
  Plan gebaut. (Datum laut System 14.12. – die „15.12.“-Einträge darunter waren dieselbe Nacht.) Kurz: `pk4` liest
  PK5, wenn `GameData::generation` 5 ist; neu `core/save_b2w2` (Bereich lesen, .sav aus Haupt-/Sicherungskopie wie
  das Spiel); geprüft gegen **PKHeX.Core selbst** (neues Werkzeug `tools/pokehub/pkhex-dump` + `check-save5.mjs`, .NET
  10 als Ordner im Cache): Nicos Weiß-2-Run 0 Abweichungen, 20 Zufalls-Spielstände (9 715 Pokémon, 370 599 Felder)
  0 Abweichungen; neuer Unit-Test `save5-test` (19 ok). Platin unverändert (alle Kern-Tests + Hub-Gegenproben 0),
  NDK-clang ok, Windows baut, Kern gesynct, Android-x86_64-Probe-Build ok. App sichtbar unverändert (kein S2/W2-Modul
  registriert – kommt in Phase 5, sonst zeigte das Team „Suche …“ statt „Nur Platin“). **Nichts committet.**
  Nach Nicos OK: Desktop committen (Kern, Test, Werkzeuge, README, `docs/CLAUDE.md`), Kern nochmal syncen, Android
  committen (kein Release), pushen. **Danach Phase 4 von 8 – RAM-Forschung** (Dumps von Nico mit `W2-Run.nds`; vorher
  kurz Anleitung, welche Dumps). Offene Frage an Nico aus dem Test: Name von Cresselia im Spiel (siehe Testanleitung).
- **Stand 15.12.2026 – S2/W2 Phase 2 von 8 FERTIG** (Teil 2 Rechner Gen 5: Nachtest bestanden, „passt“, Log ohne
  QML-/polish-Meldungen). Committet + gepusht (Desktop `a80e8cdc`, Android `03c76bdf` Kern-Kopie, kein Release).
  **Als Nächstes: Phase 3 von 8 – PK5 + S2/W2-Spielstand** (Gen-5-Pokémon-Format und .sav lesen nach PKHeX `PK5`,
  `SAV5B2W2`; Fixture = Kopie von Nicos Weiß-2-`main.sav` vom Juni 2025 nach `testspiel\w2\`, frei zum Testen),
  in einem neuen Chat. Vorher kurz Plan zeigen.
- **(Vorher) Stand 15.12.2026, später – Nicos 1. Test Phase 2 Teil 2: Fangrate kaputt + FPS weg, behoben, wartet auf
  Nachtest** (Testanleitung „S2/W2 Phase 2 Teil 2 – Nachtest“). Nico: „Ja die Fangrate sieht so aus und die FPS
  sagen balla ciao aber ansonsten gehts“ (Bild: alle Teile der Seite oben übereinander). Ursache: Polish-Schleife im
  `Picker` (QML-Fallen) – kam durch die neue Auswahl „Gefangene Arten“, sobald man ein Pokémon über die Suche wählt.
  Dazu die ganze Fehlerklasse „Seite hält ein Pokémon/eine Attacke/ein Item aus dem anderen Spiel“ (Log beim
  Wechsel Weiß 2 → Platin: MonPicker-Fehler) und ein alter Fehler beim Wählen einer Attacke (Schaden Z. 258) behoben,
  Details unter „Was gebaut ist (S2/W2)“ → Phase 2 Teil 2 → „Nach Nicos 1. Test“. Nur QML + Foto-Haken, Kern
  unverändert. Nach Nicos OK weiter wie im Eintrag darunter (committen, syncen, pushen, Phase 2 fertig).
- **Stand 15.12.2026, nachts – S2/W2 Phase 2 von 8, Teil 2 von 2 (Rechner Gen 5) GEBAUT, wartet auf Nicos Test**
  (Testanleitung „S2/W2 Phase 2 Teil 2“, Details „Was gebaut ist (S2/W2)“ → Phase 2 Teil 2). Nico: „.md lesen und
  weitermachen, kein Plan erstellen“ → ohne Plan gebaut. Kurz: Fangrate Gen 5 **exakt nach dem Decomp** (pokebw2
  `CheckBallCapture`: Festkomma wie die DS-Hardware, dunkles Gras, 3 Wackler, Kritischer Fang nach gefangenen Arten –
  der Hub rechnet Gen 5 nur vereinfacht P = a/255 und **unterschätzt** die Chancen, Hub nicht geändert), Schaden Gen 5
  wie Hub (`state.gen = 5`, Smogon-Aufbau, im Decomp bestätigt) plus Juwelen, Evolith nur bei Entwicklungsfähigen,
  Muskelband/Schlauglas 4505, Psychoschock/Schmarotzer. Prüfungen: `check-catch.mjs --gen5` (79 086 Chancen gegen eigene
  Decomp-Übertragung + Monte Carlo) und `check-damage.mjs --gen5` (12 000 Fälle gegen den Hub) – 0 Abweichungen, Gen 4
  unverändert 0. Nichts committet. **Nach Nicos OK:** Desktop committen (Kern, QML, Tests, Skripte, `docs/CLAUDE.md`),
  Kern nochmal syncen (Android-Kopie ist schon gesynct, Hinweisdatei nennt dann den Commit), Android committen (kein
  Release), pushen → **Phase 2 fertig**, neuen Chat vorschlagen. **Danach Phase 3 von 8** (PK5 + S2/W2-Spielstand,
  braucht eine Kopie von Nicos .sav – Weiß-2-`main.sav` vom Juni 2025 ist frei zum Testen).
- **Stand 14.12.2026 – S2/W2 Phase 2 von 8, Teil 1 von 2 (Daten + Nachschlagen) FERTIG.** Nicos Test bestanden
  („passt“), committet + gepusht (Desktop `32484ca9`, Android `a3560573` Kern-Kopie, kein Release; Android-CI
  baut nur). **Als Nächstes: Teil 2 von 2 –
  Rechner Gen 5** (siehe unten), in einem neuen Chat.
- (Vorher) S2/W2 Phase 2 Teil 1 gebaut, wartete auf Nicos Test (Testanleitung „S2/W2 Phase 2 Teil 1“, Details
  „Was gebaut ist (S2/W2)“ → Phase 2).
  Nico: „.md lesen und weitermachen, kein Plan erstellen“ → ohne Plan gebaut. **Quelle geändert:** Es GIBT einen
  Decomp – `fuddlesworth/pokebw2` (Teil-Klon `C:\dev\pokehub\cache\pokebw2`) – plus deutsche Texte aus der DE-ROM;
  Fundorte von dort (alle Methoden, Jahreszeiten, beide Editionen) statt aus Hub `unova-b2w2.json` (nur Gras/Surfen).
  Nach Nicos OK: Desktop committen (Generator, Daten, Kern, QML, Tests, `docs/CLAUDE.md`), Kern syncen, Android
  committen (kein Release – Android zeigt weiter Platin-Daten, kommt in Phase 8), pushen. **Danach Teil 2 von 2:
  Rechner Gen 5** (Fangrate: Gen-5-Formel mit 3 Wacklern + Kritischer Fang, Bälle Gen 5 inkl. Traumball; Schaden:
  Gen-5-Formel, Juwelen, neue Fähigkeiten/Items – Vorlage Hub `Catchrate/`, `DamageCalc/mechanics.js`, gegen den
  Hub prüfen wie `check-catch/-damage.mjs`). Bis dahin zeigen beide Rechner bei S2/W2 einen Hinweis.
- **Stand 13.12.2026, spätabends – S2/W2 Phase 1 von 8 FERTIG.** Nicos Nachtest bestanden („Jo hat genauso
  geklappt“): ROM-Wechsel bei offenem PokéHub ohne Klick, Pokétch-Team + Box live, zurück zu Weiß 2. Committet (Desktop `1edb57a6`, Android `a0d7d22b`) +
  gepusht (Desktop + Android, kein Release – nichts Sichtbares). **Als Nächstes: Phase 2 von 8 (Daten)** – Generator
  für `b2w2-original.json` (649 Pokémon, Gen-5-Typen/Attacken, Fundorte Hub `Karte/unova-b2w2.json`, Level-Caps
  `schwarz2-weiss2`), Sprite-Adresse aus dem Kern → Nachschlage-Seiten mit S2/W2. Vorher Quellen prüfen (kein Decomp
  wie pokeplatinum → PokeAPI-CSV + Hub) und kurz Plan zeigen. Weiß-2-Testspiel: `testspiel\w2\Weiss2-DE.nds`; alter
  Run (Juni 2025, frei zum Testen) im OneDrive-Ordner, nur als Kopie benutzen.
- **(Vorher) S2/W2 Phase 1: Nicos 1. Test fand 2 Fehler (Team blieb nach ROM-Wechsel
  bis zum Klick auf „Nur Platin“; „Inhalt geändert: Team-Platz 2“ im Log) – beide behoben.** Details „Was gebaut ist (S2/W2)“ → „Nach Nicos 1. Test“.
- **(Vorher) S2/W2 Phase 1 von 8 (Kern modular) GEBAUT, wartet auf Nicos Test** (Testanleitung
  „S2/W2 Phase 1“, Details „Was gebaut ist (S2/W2)“). Nichts committet. Nach OK: Desktop committen (inkl.
  `docs/CLAUDE.md`), Kern nochmal syncen, Android committen (kein Release – nichts sichtbar), pushen; dann Phase 2
  (Daten). Phasen-Liste unter „Mehrere Spiele“. Plan-Datei
  `C:\Users\Cziec\.claude\plans\compressed-popping-goblet.md`. Kurz: abstrakte Klasse `GameModule` + Verzeichnis
  (`moduleForCode`), Platin-Modul ruft nur Vorhandenes auf; Locator/BattleWatch generisch (Modul im Konstruktor,
  `SaveRegions` als Liste); Session `setGameCode` + `setDataProvider` (kein Modul → keine Suche); `LiveSave::game` +
  `readLive`; Run-Dateiname anderer Spiele mit Präfix (Platin unverändert); Frontends/duo_host ohne `"platinum"`.
  PK5, Sprites, Duo-Grenze 493 bewusst später. Noch nichts gebaut. Nach OK: bauen, Tests, Sync, Testanleitung.
- **ÜBERGABE 13.12.2026, spät – neuer Chat.** Block „App-Symbol + falsch entwickelt“ fertig (committet, gepusht:
  Desktop `eccf8fae`, Android `674a284a` = 0.8.4; 0.8.3-CI grün, 0.8.4-CI lief an). **Als Nächstes: S2/W2** (Nico wollte es nach „falsch entwickelt“; Plan unter „Mehrere Spiele“).
  Erster Schritt: **Kern modular machen** (Platin-Feste trennen: Datendatei, Spielstand-Layout `pt::`, Story-Kämpfe/
  Marker, Level-Caps, Locator-Prüfungen – Platin muss danach genau so laufen, alle Kern-Tests grün). Braucht noch
  nichts von Nico → vorher kurz Plan zeigen (Plan-Modus), dann bauen. Später von Nico: Kopie des S2/W2-Spielstands
  (früh, als Fixture) und RAM-Dumps – Anleitung dann geben. 7f (Duo-Abnahme) wartet weiter auf den Freund.
- **Stand 13.12.2026, spät – Erklärung zu „falsch entwickelt“ FERTIG** (Nico: „gestorben mit
  Lv 34 ist schön und gut, aber welches Pokémon war es genau? 20 Stunden später weiß ich doch nicht mehr, was los
  war“). Beim Tod wird ein Satz festgehalten: „Rabauz hat sich zu Kapoera entwickelt – Kapoera war schon gesperrt.
  Endstufe schon genommen: Kapoera „KICKY“ (gefangen auf Route 207).“ (Dupe: „Dupe – du hast schon …“, Tod:
  „Gesperrt, weil … gestorben ist.“, verpasst/Glücksrad: „Erstbegegnung Evoli auf Route 208 verpasst“). Kern:
  `EncounterEval::blockedBy` (Art → Schlüssel des auslösenden Pokémon; FamState merkt sich `…By`), `wrongEvolution`
  gibt `WrongEvolution{why, text}`, `RunMon::wrongEvoText`, `RunLogEntry::note` (jsonl `note`), Log-Zeile mit Satz,
  `runSummary.dead[].wrongEvoText`, `runLog[].detail`. Team-Schublade + Verlauf (neue Zeile `detail`) auf Windows und
  Android. Tests (encounter-test Texte, run-test Protokoll/Neustart) grün, NDK-clang ok, gesynct, beide bauen,
  Windows-Fotos geprüft. Committet + gepusht, Android = Release **0.8.4** („Neu in 0.8.4 – Erklärung“).
- **Stand 13.12.2026, abends – „falsch entwickelt“ FERTIG** (Nico: „Direkt als Tot markieren“, danach „Ok“). Kern: `wrongEvolution(d, run, id, from, to)` in `encounters` (Auswertung ohne das Pokémon; gleiche
  Sperre wie die alte Art → kein Tod), `RunTracker::update(snap, now, const GameData*)` prüft nach jeder Entwicklung
  (Session gibt die Original-Daten mit) → sofort tot, Eintrag „death“ `from` 3 („– falsch entwickelt (gesperrte
  Art)“), `RunMon::wrongEvo` (JSON `wrongEvo`, beim Zurücknehmen weg), `runSummary.dead[].wrongEvo`, Verlauf
  „· falsch entwickelt“. Soul-Link-Partner stirbt über den normalen Weg mit (Tod = Tod). Team-Schublade Windows +
  Android: „☠ Tot · falsch entwickelt … Neue Art gesperrt – <Grund>“, Rückfrage „Nur machen, wenn die Entwicklung
  nicht zählen soll.“ Tests: `encounter-test` +6 (Evoli → Flamara/Glücksrad/offen, Ei-Staralili, Ei-Rabauz →
  Kapoera/Kicklee, Bidiza), `run-test` +7 (Tracker, Log, JSON, Zurücknehmen, ohne Daten) – alle Kern-Tests grün,
  NDK-clang ok, Kern gesynct, Windows + Android (x86_64) bauen, Windows-Foto der Schublade per `previewRun` geprüft.
  Committet + gepusht (Desktop `a7aabe9b`, Android `54f61267`), Android = Release **0.8.3** (CI lief an; 0.8.2 grün) („Neu in 0.8.3 – falsch entwickelt“). 7f (Duo-Abnahme) wartet
  auf den Freund (gerade nicht verfügbar). **Als Nächstes:** Nico gefragt, ob S2/W2 oder ORAS zuerst (Vorschlag:
  S2/W2, erster Schritt „Kern modular“ – braucht noch keine Dumps).
- **Stand 13.12.2026 – neues App-Symbol „7 Spielkarte“ FERTIG** (Nico: altes „sieht aus wie Instagram“, neues „Ja
  passt“; Details „App-Symbol“ unter „Kleinkram“). Windows gebaut + geprüft (.exe, Titelleiste, Startbild), Android
  in der APK geprüft (im AVD nicht gesehen, AVD lief nicht). Desktop `7c9af8f7` + Android `9d26afe4` committet + gepusht, Android =
  **Release 0.8.2** (Notiz „Neu in 0.8.2 – neues Symbol“) → CI-Lauf prüfen (`curl -s https://api.github.com/repos/
  NicoCzieczor/melonDS-android/actions/runs?per_page=3`), danach `releases/latest` = 0.8.2.
  **Als Nächstes:** das, was Nico eigentlich anfangen wollte („Bevor wir anfangen …“) – vermutlich „falsch entwickelt“
  (10.1; Frage offen: automatisch tot + zurücknehmbar wie K.O. oder nur Warnung?) oder S2/W2 – Nico fragen.
- **Stand 11.12.2026, nachts – eigenes App-Symbol FERTIG** (Nico OK, Details: „App-Symbol“ unter „Kleinkram“ weiter
  unten): Windows `.exe`, Fenster, Taskleiste, Startbild (Symbol + Zeile „PokeHub Emu - auf Basis von melonDS“),
  Android adaptives Symbol. Desktop + Android committet und gepusht. Nico sah es in der Dev-App im AVD, wollte es
  aber auch beim Freund → **Release 0.8.1** (`b2cfda7b`, nur Version + Notiz „Neu in 0.8.1 – eigenes Symbol“), **CI grün, `releases/latest` = 0.8.1** (APK 25 MB). Chat war vorher ein Q&A-Chat (Shiny-ROM-Idee in 11,
  S2/W2-Plan unter „Mehrere Spiele“). Danach `scripts/deploy-dlls.sh` (6, Schritt 4) gebaut, damit die .exe ohne
  `.cmd` startet – Nico hat sie an die Taskleiste geheftet („Ja super“), committet + gepusht. Zweig `phase8` (Android)
  auf GitHub und lokal gelöscht (Nico OK, steckte komplett in `master`).
  **Als Nächstes (Nico: nach dem Wochen-Reset seines Limits):** „falsch entwickelt“ (10.1) bauen – Frage an Nico
  noch offen: automatisch tot + zurücknehmbar wie K.O. oder nur Warnung? Danach 7f wenn der Freund Zeit hat, S2/W2
  (Plan unter „Mehrere Spiele“). Gegner-Level aus der ROM **gestrichen** (Nico, 11.12.2026: Trainer-Level im
  Randomizer nie verändert → Originalwerte stimmen).
- **Stand 10.12.2026, abends – Block 8 (Begegnungen) FERTIG.** Nicos Test 8h bestanden („Jo hat alles geklappt“).
  Android: `phase8` per Fast-Forward in `master`, Version **0.8.0** + Notiz „Neu in 0.8.0 – Begegnungen“
  (`f179d876`, gepusht). **CI grün, Release „PokéHub Emu 0.8.0“ = latest** (APK 25 MB). Zweig `phase8` liegt noch auf GitHub
  (= Stand vor 0.8.0, kann weg – Löschen nur nach Nicos OK). Desktop unverändert seit `48e9103b`.
  **Als Nächstes: 7f** – Abnahme Duo mit dem Freund (beide Apps in einer Session, echte Spielstände; der Freund hat
  per In-App-Update 0.8.0). Nico fragen, wann der Freund Zeit hat; Anleitung für den Freund als Text zum
  Reinkopieren (Messenger, `*fett*`). Danach Ideen aus Phase 8 „weitere Seiten“ (Boss-Planer, Karte, Regelwerk) oder
  Kleinkram – Nico fragen.
- **(Vorher) Stand 10.12.2026 – Nico ist länger weg, ich arbeite allein weiter** („mach einfach die nächsten Schritte, nichts
  fragen, du hast meine Bestätigung für alles“). Bisher in dieser Session:
  - **Release 0.7.0** (Duo) committet + gepusht (Android `4ffb8cf9`, Notiz `.github/pokehub-release.md` „Neu in 0.7.0
    – Soul Link Duo“) – damit der Freund für 7f überhaupt eine Version mit Duo hat. **GitHub hat für den Push keinen
    CI-Lauf angelegt** (≥ 40 min nichts, auch kein Check-Run) → später prüfen; kommt keiner, mit dem nächsten
    Android-Push anstoßen (der baut dann 0.7.0 inkl. allem danach).
  - **8a Karte + Tod mit Ort** (Desktop `f16163a2` gepusht, Android `12786fb3` **nur lokal**, wartet auf den
    Release-Lauf): Forschung 8.3, Daten `maps[]`, `readPlayerLocation`, Locator beobachtet die Karte
    (`watchedGeneralBytes`), `RunMon::deathMap`, `RunLogEntry::map`, Log „Tod: X (Lv 12) auf Route 203“, Team-Seite
    „Nico · 8 Orden · Route 201“ (Android + Windows), Team-Details „gestorben mit Lv X auf …“. Test `map-test`.
    Windows-Foto geprüft. Noch nicht im AVD gesehen (AVD lief nicht).
  - **8b Kampf erkennen** (Desktop `cbaa19a6`): `core/battle` (FieldBattleDTO finden, „läuft“ = Ergebnis 0 + Gegner-
    Team doppelt, Ende mit Ergebnis aus dem Rest, 4 Lesevorgänge Nachlauf), `core/encounters` (`encounterFromBattle`,
    `describeBattle`), Session `battle()`/`battleRevision()`, Run speichert jeden Wildkampf (`RunState::encounters`,
    JSON `encounters`). Log „Wildkampf: Knakrack (Lv 3) auf Route 201 – geflohen“. Test `kampf-test` (Dumps).
  - **8c Erstbegegnung + gesperrte Familien** (Desktop `ac146ffd` Kern, `761a4ecc` Windows-Seite; Android `ad574909`
    **nur lokal**): Daten `routes[]` (73 Orte), `evaluateEncounters` nach 10.1 „GILT“, `judgeBattle`,
    `views::routes`. Seite „Begegnungen“ (Mein Spiel) auf Android + Windows, Android zusätzlich dezentes Schild oben
    über dem Spiel (5 s, nur „zählt“/„gesperrt“). Test `encounter-test` (25 Prüfungen).
  - **Im AVD geprüft (15:00–15:10):** Seite mit Testspiel (39 Orte „vor der App gefangen“ aus den Fangorten),
    Wildkampf im Gras auf Route 201 live erkannt, Flucht → „– geflohen“ in Log + Run-Datei, Seite im Kampf zeigt
    „Route 201 schon erledigt“. Dabei Fehler gefunden + behoben: Grundstand-Fänge müssen VOR den erfassten
    Begegnungen gelten (sonst wurde Route 201 „verpasst“). Windows-Fotos mit `SHOT_RUN` (AVD-Run) geprüft.
  - AVD-Bedienung, die geht: ROM antippen (540,360) → 10 s → A (1012,2215, swipe 200 ms) ×10 → Tagebuch mit
    **START** (597,2345) zu → links ins Gras (83,2218 900 ms) → hoch/runter (182,2115 / 182,2320) bis „Wildkampf“
    im Log (`run-as … tail files/pokehub.log`) → Flucht = swipe 540,1690 250 ms (input tap ist zu kurz), dann A.
    `adb exec-out screencap` lieferte direkt nach dem AVD-Schnellstart nur Rot (App hing beim 1. Start) –
    `am force-stop` + neu starten half.
  - **CI wieder an (Nico, 10.12. nachmittags):** GitHub hatte die Workflows des Forks automatisch deaktiviert
    („Workflows on this fork have been disabled … to reduce wasted compute“), Nico hat sie wieder aktiviert. Danach
    per `workflow_dispatch` (API, GCM-Token) den Release-Lauf auf `master` = `0704e98e` (0.7.0) gestartet.
    **Merke:** Bei „keine Läufe, keine Check-Suite“ → Actions-Tab des Forks ansehen, nicht weiter pushen.
  - **(Alt) CI gesperrt:** Weder `4ffb8cf9` (0.7.0) noch ein leerer Anstoß-Commit `0704e98e`
    (`commit-tree` direkt auf 0.7.0) bekamen einen Lauf. Mit Nicos gespeicherter Git-Anmeldung (GCM-Token, nur lokal
    benutzt, nirgends gespeichert) per API geprüft: `actions/permissions` = enabled, aber `workflow_dispatch` →
    **422 „Actions has been disabled for this repository.“** → Sperre von GitHub-Seite. **Nico: Actions-Tab im
    Android-Fork ansehen, GitHub-Mails prüfen, ggf. Support.** Bis dahin kein Release 0.7.0, die App beim Freund
    bleibt auf 0.6.3. Lokal signieren geht nicht (Keystore-Passwort nur bei Nico / in den Secrets).
  - **Android-Zweige (erledigt):** Phase 8 lag zum Testen auf `phase8`, seit dem Abend in `master` (0.8.0). Muster
    für künftige ungetestete Blöcke: eigener Zweig, nach Nicos OK Fast-Forward + Version hochzählen.
  - **8d Soul Link** (Desktop `19fefa2d`, Android `ae5db391`): `duo::Side::blocked` (Art → Grund, JSON `blocked`,
    geprüft wie die übrigen Felder, fehlt bei alten Apps = leer), `duo::Host` füllt es aus `evaluateEncounters`,
    `Host::partnerBlocks()`, `views::routes(…, partnerBlocked, partnerName)` → Liste „bei Kai: …“ (`partner: true`)
    und Kampf-Urteil zählen sie mit, nicht rückwirkend. Testpartner: Sperren wie die App + Befehl `block <nr>`.
    **Echt gegen Supabase geprüft:** Windows (SHOT_APPDATA) erstellt Session 7TZI39, Testpartner `--other` tritt
    bei, `block 129` → Windows-Seite „Karpador: bei Testpartner: Test-Sperre“ (118 statt 117 gesperrt).
  - **8e Verlauf** (Desktop `c17769e6`, Android `475930d4` auf `phase8`): verpasste Erstbegegnungen als Karte
    „Verpasst“ (orange) an ihrer Zeit, gefangene mit „Erstbegegnung“ am Fang (`views::runLog`).
  - **Release 0.7.0 ist draußen** (Lauf von `0704e98e` per `workflow_dispatch`, grün, `releases/latest` = 0.7.0).
    Der Freund bekommt Duo über das In-App-Update. **Als Nächstes: 7f** – Abnahme Duo mit dem Freund (Nico fragen, wann).
  - **8g nach Nicos Test (10.12.):** Nico: „wirklich gute Arbeit“, zwei Wünsche, beide gebaut (Desktop `47115c04`,
    Android `92e11d76` auf `phase8`): (1) gesperrte Arten nach Grund gefärbt + sortiert (verpasst orange, tot rot,
    Glücksrad lila, Dupe neutral) mit Legende, `blockKind(why)` im Kern, `blockedCounts`; (2) Liste kompakt –
    `views::routes.near` = Ort, an dem man steht (bzw. der letzte erledigte davor), + die nächsten 3 offenen,
    „▾ Alle 73 Orte anzeigen“, Umschalter Alle/Erledigt/Offen entfernt, Starter nur in „Alle“. Windows-Foto und
    AVD geprüft. Wartet auf Nicos Blick.
  - **8h nach Nicos 2. Blick (10.12., abends)** (Desktop `48e9103b`, Android `ea9d5220` auf `phase8`):
    (1) Liste = Ort davor · **Ort, an dem man steht (mittig)** · die nächsten 2, in Spielreihenfolge, egal ob
    erledigt; in einer Stadt ohne wilde Pokémon statt der Zeile eine Markierung „● Du bist hier: Sandgemme“ zwischen
    den Orten (Daten `placeAnchors[]` {name, locs, after} aus Hub `LOCATION_ORDER`, `GameData::anchorOfLoc`,
    `views::routes.hereMarker`). Ohne Spiel: um den ersten offenen Ort. (2) Gesperrte Arten als **eine Kachel je
    Sperre** (`BlockGroup` {rep, why, covers} in `EncounterEval::groups`): Dupe = Art, die das eigene Pokémon gerade hat
    (entwickelt sich mit), verpasst = verpasste Art, Tod = Art beim Tod, Glücksrad = gesperrte Entwicklung, genommene
    Endstufe + dadurch gesperrte = eine Kachel („Endstufe genommen: Gardevoir“). Antippen: Grund + „sperrt auch …“.
    Titel ohne Zahl, Legende zählt Kacheln. Duo `Side.blocked` = Gruppen (JSON `[{rep, why, covers}]`, ≤ 400, ≤ 20
    Arten je Gruppe; das alte Objekt-Format aus 8d war nie veröffentlicht). Testspiel: 117 Arten → 48 Kacheln.
    Geprüft: Tests (`encounter-test` + Gruppen, Entwicklung, Jubelstadt), Windows-Fotos (Vorschau `previewMarker`),
    AVD echt in Sandgemme (Markierung zwischen Route 201 und 202). Wartet auf Nicos Blick.
  - **Nico ist zurück (10.12., nachmittags)**, hat Phase 8 getestet (8g/8h nach seinen Wünschen), Regeln geklärt
    (10.1). Erledigt: `phase8` → `master` + 0.8.0 (siehe oben).
- **Stand 08.12.2026, ≈ 17:30 – Block 7e FERTIG.** Nicos Test 7e2 bestanden („Jo hat gepasst“), Desktop `f7616d8c`
  committet + gepusht, Android unverändert (bis `cd6c8e51`). **Als Nächstes: 7f** – Abnahme mit dem Freund (beide Apps in einer
  Session, echte Spielstände), danach Release 0.7.0 (Android: Version + `.github/pokehub-release.md`). Vorher Nico
  fragen, wann der Freund Zeit hat; evtl. Anleitung für den Freund als Text zum Reinkopieren (wie 6i).
- **(Vorher) 7e2 gebaut, per Vorschau von mir geprüft, wartet auf Nicos Test** (Testanleitung
  7e2 unten, Details „Was gebaut ist (Phase 7)“ → 7e2). Nur Desktop (QML, Bridge, Prüfwerkzeug), Kern unverändert →
  Android nicht betroffen. Nichts committet. Nach Nicos OK: Desktop committen + pushen → **7e fertig**, dann 7f
  (Abnahme mit dem Freund, Release 0.7.0) – Nico fragen, wann der Freund Zeit hat.
- **(Vorher) Stand 08.12.2026, ≈ 16:30 – 7e1 FERTIG, Nicos Test bestanden („Der Test ging gut“), committet + gepusht**
  (Desktop `fb4472ba`, Android `cd6c8e51`, kein Release). **Als Nächstes: 7e2** (direkt bauen, Plan steht). Bisheriger Eintrag:
- **(Vorher) 7e1 gebaut, von mir geprüft, wartet auf Nicos Test** (Testanleitung 7e1 unten,
  Details „Was gebaut ist (Phase 7)“ → 7e1). Nico hat den Plan abgesegnet („Ok“). Kurz: Kern `duo_host` (Duo-
  Verdrahtung aus Android in den Kern), Android darauf umgestellt (im AVD gegen den Testpartner geprüft: Live-KP,
  Mamutel stirbt/lebt per Soul Link mit), Windows `PokeHubDuo` + Bridge + QML (Duo-Seite ohne Session, Code-Zeile,
  Reiter, Team-Reiter; Schildchen auf der Team-Seite). Windows gegen den Testpartner geprüft: erstellen, Neustart
  setzt die Session fort, Partner-Team mit Live-KP/„Kampf läuft“, Beenden → Partner sieht sofort offline. Eigenes Team
  im Duo braucht ein laufendes Spiel → Nicos Test. Kern-Tests grün, NDK-clang ok, Kern gesynct, x86_64-APK im AVD.
  **Nichts committet.** Nach Nicos OK: Desktop + Android committen/pushen (kein Release), dann **7e2** (Box,
  Friedhof, Offen, Paar-Schublade, Partner wählen – Vorlage `DuoLinks.kt`).
  AVD-Dev-App steht in Nicos Session UYDN4V (vom 7d3-Test), Testpartner ist dort nicht mehr drin.
- **Stand 08.12.2026 – Block 7d FERTIG.** Nicos Test 7d3 bestanden („Der Test von letztem Mal hat auch geklappt“).
  Committet + gepusht: Desktop `eca9360c`, Android `a58b59cf` (kein Release, Version bleibt 0.6.3; CI von
  `a58b59cf` bei Gelegenheit prüfen). `docs/CLAUDE.md` im Desktop-Commit ist der Stand kurz davor (ohne Hashes). **Als Nächstes: 7e** (Windows-Duo: Qt WebSockets nachinstallieren,
  Transport in Qt, `DuoPage.qml` mit den 4 Reitern Team | Box | Friedhof | Offen – Logik kommt komplett aus
  `views::duoLinks`/`duoPage`) **oder 7f** (Abnahme mit dem Freund, Release 0.7.0) – Nico fragen.
  Hinweis zu 7e: Fokus Handy (4.1) – Nico fragen, ob Windows-Duo überhaupt nötig ist (er spielt selbst am PC, also
  vermutlich ja: sonst kann er nicht mit dem Freund verbunden sein).
  **Plan 7e gezeigt (gleicher Chat), wartet auf Nicos OK:** (1) Kern `core/duo_host` = die ≈ 300 Zeilen
  Duo-Verdrahtung aus `PokeHubAndroid.cpp` (eigene Seite nur aus laufender Spielzeit, `soulLinkTick`, Seiten-/
  Paar-JSON mit Zwischenspeicher, Paar-/Tod-Aktionen, Auswahl, Anfragen) als Klasse, Android stellt darauf um (keine
  sichtbare Änderung, AVD-Gegenprobe). (2) Windows: `qt6-websockets` installieren, `PokeHubDuo` (Host + Transport
  `QNetworkAccessManager`/`QWebSocket`, Takt 250 ms im UI-Thread, läuft ab App-Start, `%APPDATA%\PokeHubEmu\duo.json`),
  Bridge `Hub.duo`/`Hub.duoLinks` + Aktionen. (3) QML in zwei Teilen: **7e1** Startseite-Eintrag, Duo-Seite
  ohne/mit Session, Reiter-Gerüst, Team-Reiter (Partner klein, Schildchen) + Schildchen auf der Team-Seite;
  **7e2** Box, Friedhof, Offen, Paar-Schublade, Partner wählen. Test gegen `duo-partner.mjs --other` (Windows und AVD
  haben denselben Trainer → nicht gegeneinander mit derselben .sav).
- **(Erledigt) 08.12.2026, neuer Chat – Nicos Anmerkungen nach Test 7d2 (Runde 3, Tests liefen):**
  (1) **Shiny-Link nimmt dem Ziel nicht mehr den Partner:** Turtok✦ an Bisaflor linken → Bisaflor behält Groudon und
  hat dann **zwei Partner** (heute wird Groudon „ohne Partner“). (2) „2 Sachen zu klären“ für eigenes + Partner-
  Pokémon ohne Partner im Team ist eigentlich **eine** Sache; Darstellung wirkt schwach. (3) Seite braucht einen
  Stil-Rework, Box-Abschnitt (41 Paare als große Karten) sehr unübersichtlich. (4) Umschalter Teams | Paare oben nervt
  (ständig hochscrollen, um Team- und Box-Paare zum Tauschen zu vergleichen). Rückfragen dazu gestellt (Shiny-Tod-Kette,
  wer bei zwei Partnern ins Team muss, Seiten-Aufbau) – Antworten und Umsetzung folgen hier.
  **Entschieden:** Shiny-Regeln in 10 (Tod als Kette, im Team reicht einer). Seiten-Aufbau nach zwei Skizzen
  (Scratchpad dieser Session `duo-skizze.png` A/B, `duo-mix.png`, HTML daneben, gerendert mit Edge headless):
  **Mix** – schmale Session-Zeile (Code + Punkte + ⋯), schlichter Umschalter mit 4 Reitern **Team | Box | Friedhof |
  Offen (Zahl)**, klebt oben, jeder Reiter eigene Seite. Team = Kacheln wie heute + klein unten links der Partner.
  Box = Raster aus Paar-Kacheln (oben du, unten Partner) je Box. Friedhof = Gräber der toten Paare. Offen = „Zu
  klären“-Kästen (ein Kasten pro Problem, z. B. eigenes + Partner-Pokémon ohne Partner im Team = **eine** Sache mit
  „Verknüpfen“) + darunter „Zu prüfen“ mit „✓ Passt“. **Nico OK** („richtig gut“), mit der Team-Regel oben (genau
  einer der beiden Shiny-Partner im Team). Team-Kachel antippen → Paar-Schublade (mit „Im Pokédex ansehen“).
  Bau: erst Kern (Shiny-Zusatzlink, Tod als Kette, Team-Regel, Ansichten für die 4 Reiter), dann Android-Seite.
  **Gebaut + im AVD geprüft (08.12., ≈ 05:15, nicht committet), wartet auf Nicos Test (Testanleitung 7d3 unten):**
  Details „Was gebaut ist (Phase 7)“ → 7d3. Kern-Tests grün (`duo-test` 96 ok), `check-soullink` 0 Abweichungen,
  NDK-clang ok, Kern gesynct, Windows baut, APK (x86_64) im AVD. Im AVD gegen den Testpartner geprüft: 4 Reiter,
  Partner klein an den Kacheln, Offen fasst zwei Partnerlose zu einer Sache zusammen, Shiny-Bisaflor an ein schon
  verknüpftes Bisaflor (behält Groudon, „Nur einer darf ins Team“, „Nur einer erlaubt“ an den Kacheln), Tod als
  Kette über beide Apps, Grab → „Tod zurücknehmen“ für alle drei, Box-Raster, ⋯ → Verlassen. AVD-Dev-App steht
  danach **ohne Session** im Spiel. Session YNSMRK hat einen festen Shiny-Link aus meinem Test → nicht mehr benutzen.
  Nach Nicos OK: Desktop committen (Kern + Tests + `docs/CLAUDE.md`), Kern nochmal syncen, Android committen (kein
  Release), pushen → Block 7d fertig, neuen Chat vorschlagen; danach 7e (Windows-Duo) oder 7f – Nico fragen.
- **(Erledigt) ÜBERGABE 08.12.2026, ≈ 03:45 – neuer Chat, 7d2 ist NOCH NICHT FERTIG.** Nico: „wir sind hier noch nicht fertig …
  ich habe nämlich ein paar Anmerkungen“. **Als Erstes im neuen Chat: Nico nach seinen Anmerkungen fragen** (falls er
  sie nicht gleich mitschickt) und sie einzeln umsetzen – nicht vorher committen, nichts Neues anfangen.
  - Stand des Codes: 7d2 mit allen Änderungen aus Nicos 1. und 2. Test gebaut (siehe Eintrag darunter und
    „Was gebaut ist (Phase 7)“ → 7d2), im AVD geprüft, Kern-Tests grün, Windows baut, APK (x86_64) ist im AVD.
    Ob Nico die „Testanleitung 7d2“ (3. Runde) schon durchgespielt hat, ist offen – seine Anmerkungen kommen
    vermutlich daher.
  - **Alles ungecommittet** (Stand auf GitHub: Desktop `8bd244fd`, Android `020b8927` = 7d1):
    Desktop `src/nuzlocke/core/` duo_client, duo_state, hub_views, run_state, session (je .h/.cpp),
    `src/nuzlocke/tools/duo_pipe.cpp`, `nuzlocke_check.cpp`, `tools/pokehub/README.md`, `duo-partner.mjs`.
    Android: Kern-Kopie `app/src/main/cpp/nuzlocke/` (gesynct), `pokehub/PokeHubAndroid.{h,cpp}`, `PokeHubJNI.cpp`,
    `DuoNative.kt`, `DuoTransport.kt`, `ui/DuoLinks.kt`, `ui/DuoPage.kt`, `ui/TeamPage.kt`, neu `ui/HubSheet.kt`.
  - Nach jeder Kern-Änderung: `nuzlocke_check`-Tests (Liste unter „Werkzeuge & Abläufe“), `check-soullink`,
    NDK-clang, `scripts/sync-core-android.sh`, x86_64-Probe-Build, `scripts/avd.sh install`. **Vorher laufende
    Testpartner beenden** (halten `build/nuzlocke_check.exe` offen → Linker-Fehler, Tests laufen dann mit der
    alten Datei). Testpartner im Hintergrund: `tail -f <datei> | node tools/pokehub/duo-partner.mjs … &`, Befehle
    an die Datei anhängen (`dead/revive/box/release/shiny <platz 1–6>`, `leave`, `quit`).
  - Erst wenn Nico zufrieden ist: Commit + Push wie unten im Eintrag „Stand … 03:40“ beschrieben; dann ist Block 7d
    fertig.
- **Stand 08.12.2026, ≈ 03:40 – 7d2 nach Nicos 2. Test erweitert, im AVD von mir geprüft, wartet auf Nicos 3. Test**
  (Testanleitung 7d2 unten, Details „Was gebaut ist (Phase 7)“ → 7d2 + „Nach Nicos 1./2. Test“). Nicos 2. Rückmeldung:
  (1) **Tod im Duo** – zurücknehmen (für beide!) und als tot markieren direkt in der Paar-Schublade, (2) **Hinweis
  direkt am Pokémon**, wenn der Partner fehlt / nicht im Team ist. Beides gebaut. Kern-Tests grün, `check-soullink`
  0 Abweichungen, NDK-clang ok, Windows baut, Kern gesynct. Nichts committet. Nach Nicos OK: Desktop committen (Kern +
  Tests + Testpartner + `docs/CLAUDE.md`), Kern **nochmal syncen** (Hinweisdatei nennt dann den Commit), Android
  committen (kein Release), pushen. **Danach: 7e** (Windows-Duo) oder erst 7f-Abnahme mit dem Freund – Nico fragen.
  Block 7d fertig → neuen Chat vorschlagen.
  AVD: Dev-App **ohne Session**, AVD-Run = Nicos Stand nach seinem 2. Test (Sicherung `runs-backup-7d2c` im
  Scratchpad): Vulnona lebt, ist aber für das Partner-Vulnona **verschont** (`linkSpared`) → stirbt im Test mit
  `dead 1` nicht mit (gewollt) – deshalb testet die Anleitung mit Milotic/Groudon. Walraisa tot (eigener Tod).
- **(Vorher) Stand 08.12.2026 – 7d1 FERTIG, Nicos Test bestanden** („Jo ging alles … konnte noch nichts ändern“ – gewollt,
  Ändern ist 7d2). Committet + gepusht: Desktop `8bd244fd` (inkl. `docs/CLAUDE.md`), Android `020b8927` (kein
  Release, Version bleibt 0.6.3; CI bei Gelegenheit prüfen).
  **Als Nächstes: 7d2** (Android-Bedienung der Paare, Plan unten im Eintrag „Plan 7d“ und „Noch offen (7d2)“ in
  „Was gebaut ist (Phase 7)“) – Plan ist schon abgesegnet, direkt bauen.
- **(Vorher) 7d1 gebaut, im AVD von mir geprüft** (Testanleitung 7d1
  unten, Details „Was gebaut ist (Phase 7)“ → 7d1). Kern-Tests grün (`duo-test` jetzt mit
  Paar-Ansicht/Aktionen/Locks + Testspiel gegen sich selbst: 48 Paare, alle mit dem Doppelgänger), Hub-Gegenprobe
  `check-soullink` 0 Abweichungen, NDK-clang ok, Kern gesynct. AVD-Dev-App steht in Session **B9CO23** (O = Buchstabe)
  als Spieler 1, Testpartner ist ausgetreten. Nach Nicos OK: Desktop + Android committen/pushen (kein Release), dann 7d2.
- **(Vorher) Plan 7d gezeigt, Nico OK („Ok“).** CI von Android `a9319336` grün. Plan (zwei Teile wie 6f):
  **7d1** Kern + Anzeige: `views::duoPage` + `links` (Abschnitte wie Hub-SaveViewer `linkRows`: Zu klären
  death/team/solo · Team · Box · Friedhof · Ohne Partner · Nicht im Run; Zeile = Ort, Herkunft auto/prüfen/manuell/fest,
  **eigenes Pokémon immer links**), neu `duo::linkAction(shared, {act, a, b})` → Pins/Locks (confirm, link, unlink,
  none, ignore, restore) + Kandidaten für „Partner wählen“ (gleicher Ort · ohne Partner · schon verknüpft), Shiny-Link
  → `locks` (danach kein Ändern mehr, auch nicht vom Partner; `computeLinks` setzt Locks über Pins), Tests in
  `duo-test`; `duo-partner.mjs --other` (fremder Trainer – AVD und Testpartner nutzen sonst denselben Trainer = gleiche
  Schlüssel) + Befehle `dead/box/release <platz>`. Android: Umschalter **Teams | Paare**, über den Teams Hinweis
  „N Sachen zu klären →“. **7d2** Bedienen: Zeile → Schublade (✓ Passt, Partner ändern/wählen, Trennen, Nicht im
  Run, Automatisch), Partner tot → „Als tot markieren“ (nur eigenes, sonst „wartet auf …“), Shiny mit Rückfrage.
  Beide Spieler dürfen alle Paare ändern (wie Hub).
- **Stand 07.12.2026, ≈ 23:00 – 7c FERTIG, Nicos Test bestanden („Super geht auch“), committet + gepusht**
  (Desktop `398a78eb`, Android `a9319336`, kein Release – Version bleibt 0.6.3; CI von `a9319336` bei
  Gelegenheit prüfen). **Als Nächstes: 7d** (Android: Paare Team/Box/Friedhof/ohne Partner, Warnungen –
  Partner tot → „Als tot markieren“, Partner nicht im Team, ohne Partner im Team –, Partner wählen/trennen/„nicht
  im Run“, Shiny frei + fest über `locks`; Kern-Ansicht dafür in `views::duoPage` erweitern) – vorher kurz Plan zeigen.
- **(Vorher) 7c gebaut und im AVD von mir geprüft** (Testanleitung 7c unten, Details „Was gebaut ist (Phase 7)“
  → 7c). Geprüft gegen `duo-partner.mjs`: AVD
  erstellt (F1F5BF) → Partner tritt bei, KP sinken alle 2 s live im AVD, „Kampf läuft“; Partner sieht das AVD-Team;
  PokéHub zu/auf; Partner verlässt → „Partner offline“ + „Letzter Stand“; Verlassen mit Rückfrage; Partner erstellt
  (3URXG9) → AVD tritt per Code bei (Spieler 2); Flugmodus an → nach 3 s getrennt, aus → nach 3 s wieder verbunden;
  `force-stop` → Partner sieht sofort offline, Neustart setzt die Session von selbst fort; falscher Code →
  „Diesen Code gibt es nicht“. Kern-Tests + Windows-Build grün, NDK-clang ok, Kern gesynct.
  Danach geändert: Partner-Kacheln ohne Kampf-Rand (flackerte, s. 7c), Code-Feld Großschrift nur in der Anzeige
  (schnelles Tippen verlor Zeichen), ohne eigene Verbindung „Keine Verbindung – verbinde neu …“ statt „Partner
  offline“. AVD-Dev-App steht danach **ohne Session** im Spiel (letzter Code AB12CD vorbelegt – Fehlversuch).
- **(Vorher) Plan 7c gezeigt, Nico OK („Ok“).** Plan (Android, Duo Teil 1):
  (1) Kern `views::duoPage` (hub_views): Status + beide Seiten, Team-Pokémon mit denselben Feldern wie `views::mon`
  (damit `MonTile`/`MonIcon` passen), Partner-KP aus dem Broadcast nur solange er online ist; Prüfung in `duo-test`.
  (2) `PokeHubAndroid`: ein `duo::Client` (`files/duo.json`) unter eigenem Mutex; im Tick neue eigene Seite per
  `buildSide` (Original-Daten, nur wenn die Spielzeit läuft, bei neuem Live- oder Run-Stand) → `setMySide`; JNI tick/
  Anfragen holen/httpDone/ws…/create/join/leave/clearError/duoRevision/duoPageJson. (3) Kotlin `DuoTransport`
  (OkHttp, `implementation(libs.okhttp)` explizit): **ein eigener Thread** für alle Duo-Aufrufe (Reihenfolge der
  WebSocket-Nachrichten), Takt 250 ms solange die EmulatorActivity lebt (auch PokéHub zu / kurz im Hintergrund),
  `onDestroy` schließt Sockets sauber. (4) Compose `DuoPage` (ohne Session: Erstellen, Code + Beitreten,
  Fehler deutsch; mit Session: Code groß – antippen kopiert, „Teilen“ –, Punkte Du/Partner online, zwei Teams mit
  `MonTile`, unten „Session verlassen“ mit Rückfrage) + Startseite Abschnitt „Soul Link → Duo“ + Symbol
  `pokehub_ic_duo`. (5) Test im AVD gegen `duo-partner.mjs` (beide Richtungen, KP alle 2 s, Flugmodus → offline → online).
  CI von Android `c4b9ae6e` lief um diese Zeit noch.
- **Stand 07.12.2026, ≈ 21:45 – 7b fertig** (Kern `duo_client` + Fake-Server-Test + Pipe-Modus + `duo-partner.mjs`,
  Details „Was gebaut ist (Phase 7)“ → 7b). **Nicos Test bestanden** (zwei `duo-partner`-Terminals in PowerShell,
  Session `IVXSXK`: beide online, KP live beim Partner – erst nach dem PATH-Fix, siehe 12). Alle Kern-Tests grün
  (`duoclient-test` 56 ok), Soul-Link-Hub-Vergleich 0 Abweichungen, NDK-clang ok, Desktop baut komplett, echt gegen
  Supabase geprüft, Android-x86_64-Probe-Build ok (2 min). Committet + gepusht: Desktop `f1246722` (Kern, Tests,
  Skript, `docs/CLAUDE.md`) und Android `c4b9ae6e` (Kern-Kopie, kein Release). CI von `c4b9ae6e` bei Gelegenheit prüfen
  (startet manchmal verzögert).
  **Als Nächstes: 7c** (Android: `DuoTransport` mit OkHttp – HTTP + WebSocket, Pumpe alle 250 ms, solange der
  Emulator läuft –, JNI, Duo-Seite Teil 1: erstellen/beitreten, Code teilen, beide Teams mit KP live, online-Punkt;
  Live-KP des Partners nur zeigen, solange er online ist; Test im AVD gegen `duo-partner.mjs`). Vorher kurz Plan zeigen.
  CI von Android `021ec47f` (7a) grün (lief verzögert an).
- **Stand 07.12.2026, abends – 7a fertig** (Kern `soul_link` + `duo_state`, Details „Was gebaut ist (Phase 7)“).
  Nicos Test bestanden („Jo“). Alle Kern-Tests grün, Hub-Vergleich 20 000 Fälle 0 Abweichungen, NDK-clang ok.
  Committet + gepusht: Desktop `63af4a6c` (Kern + Tests + `docs/CLAUDE.md`), Android `021ec47f` (Kern-Kopie, kein
  Release; x86_64-Probe-Build vorher ok, 5½ min). CI-Lauf von `021ec47f` bei Gelegenheit prüfen.
  **Als Nächstes: 7b** (Kern `duo_client`: Protokoll als Zustandsautomat ohne Netz + Node-Testpartner, Plan-Datei).
  6i wartet weiter auf den Freund. Plan Phase 7 (Nico OK 07.12.): `C:\Users\Cziec\.claude\plans\glittery-sauteeing-candle.md`
  (Schritte 7a–7f auch in 14), Entscheidungen in **10**.
- **Stand 07.12.2026, ≈ 18:30 – 6i läuft.** Release-APK 0.6.2 geprüft (arm64 + armv7 + x86_64, Signatur `0c10d8a3…`
  wie immer, minSdk 24, `pt-original.json` drin). Nico: Freund spielt mit **melonDS Android** (.sav neben der ROM →
  ROM-Ordner wählen genügt), **Run läuft schon, mit Toten** → beim ersten Start hält der Grundstand alle für lebendig.
  Daher gebaut (nicht committet): **„Als tot markieren“** – Kern `RunTracker::markDead` (Eintrag „death“ mit
  `from = 1`, Log/Verlauf „von Hand markiert“), `Session::markDead` (gemeinsame `fateQueue` mit revive, Reihenfolge
  bleibt; Fehlschlag wird geloggt), `run-test` +5 Prüfungen (inkl. Speichern/Neuladen), alle Kern-Tests grün,
  NDK-clang ok, Kern gesynct. Android: JNI `markDeadBytes`, `PokeHubNative.markDead`, Team-Schublade ganz unten
  „Als tot markieren“ (unauffällig) → Rückfrage im Stil von „Zurücknehmen“. Windows bekommt keinen Knopf (Fokus
  Handy) – falls Nico für seinen eigenen Run will, Bridge `markDead` + QML nachziehen. **Falle:** `runToJson`
  speichert das Protokoll **nicht** (steht in `.events.jsonl`) → im Test `log.back()` auf leerer Liste = Absturz.
  **Im AVD von mir geprüft (18:13–18:20):** Box 1 Kabutops → Schublade unten „Als tot markieren“ → Rückfrage →
  Log „Tod: Kabutops (Lv 53) – von Hand markiert“; nach App-Neustart: Box-Kachel dunkel/grau/☠ (neu: `BoxCell`
  zeigt Tote – vorher gar nicht, Windows-QML auch nicht), Schublade „☠ Tot … Zurücknehmen“, Run-Seite Friedhof
  (1 Tot, Kabutops Lv 53 Trophäengarten), Verlauf „TOT · von Hand markiert“. AVD-Run danach aus Sicherung
  zurückgespielt (Scratchpad `runs-backup`). **Committet + gepusht:** Desktop `2a3c3669` (Kern + Test + .md),
  Android `3ca451f2` = **0.6.3**, **CI grün, Release 0.6.3 = latest** (APK geprüft: „0.6.3 (3ca451f) GH“, neue
  `.so` enthält „von Hand markiert“; Gesamtgröße zufällig byte-gleich mit 0.6.2 – Ausrichtung im ZIP, kein Fehler).
  **Anleitung für den Freund** als Artifact-Seite (Handy, App-Farben, 6 Schritte zum Abhaken + „Klappt was nicht?“):
  https://claude.ai/artifact/66SFFADwFytKVWD83EPfiY (privat – Nico muss sie über „Teilen“ freigeben; Quelle im
  Scratchpad `pokehub-anleitung.html`, bei neuen Versionen dort ändern und neu veröffentlichen, gleiche URL nur aus
  derselben Session, sonst mit `url`). Inhalt: vorher im Spiel speichern, Download `…/releases/latest`, Installieren
  (Browser erlauben, Play Protect „App scannen“), „Set ROM directory“ = gleicher Ordner (Standard melonDS Android:
  „Save next to ROM file“ an, Savestates bei den Saves), Weiter → Pokéball → Team „Live“, Tote markieren, ab jetzt
  nur PokéHub Emu, Updates, Controller-Taste. Nico wollte sie dann **lieber als Text zum Reinkopieren** (Messenger,
  `*fett*`) – für den Freund künftig Text statt Webseite. Nico hat die Schritte im AVD (Pixel 8) durchgespielt: „ging“.
  Echte App im AVD steht danach noch auf **0.6.2** (17:57) → „Als tot markieren“ gab es dort noch nicht (nur in der
  Dev-App); der Freund bekommt direkt 0.6.3. **Offen: Nico schickt dem Freund die Anleitung und meldet dessen Ergebnis** → dann 6i abhaken, danach Phase 7 (Duo).
  Mögliche Probleme beim Freund: anderer Speicherort der .sav (melonDS-Android-Einstellung „Save file location“),
  Play Protect, viele Tote → einzeln markieren (Massen-Markieren gibt es nicht).
- **Stand 07.12.2026, ≈ 18:00 – 6h FERTIG** (Nico: „Hat alles geklappt“). Android `71e3bd3e` = **0.6.2**, Release
  `releases/latest` = 0.6.2. Geprüft im AVD: echte App hat sich **selbst** von 0.6.1 auf **„0.6.2 (71e3bd3) GH“**
  aktualisiert (17:57, Dialog → Update → Installer → Play Protect „Scan app“), Abbruch in der Dev-App → Hinweis +
  Dialog beim nächsten Start wieder da. Dev-App im AVD ist noch 0.6.1 → zeigt bei jedem Start den 0.6.2-Dialog
  (egal, „Skip“ oder neue Dev-App bauen). Alte Vorabversion `pokehub-latest` liegt noch auf GitHub (Nico kann sie
  löschen, stört nicht). **Als Nächstes: 6i Abnahme beim Freund** (Link `…/releases/latest`, APK installieren,
  ROM-Ordner wählen, Platin starten, Pokéball → Team live; danach kommen Updates über die App). Danach Phase 7 (Duo).
- **Stand 07.12.2026, ≈ 17:35 – 0.6.1 per In-App-Update installiert, 0.6.2 in Arbeit.**
  - Nicos 1. Versuch: Download ok, Android fragte nach „Unbekannte Apps“, er erlaubte, aber 0,2 s nach dem
    „Update this app?“-Dialog brach die Sitzung ab (`Session … destroyed because of [User rejected permissions]`,
    vermutlich ein Zurück zu viel). Die App sagte nichts, und wegen der 5-min-Sperre kam der Dialog nicht wieder →
    Nico dachte, es lief („Jo geht“). **Immer selbst per `dumpsys package … | grep versionName` nachprüfen.**
  - 2. Versuch (ich, per adb): Dialog → Update → „Update this app? PokéHub Emu“ → Update → **Google Play Protect
    „App scan recommended“** (Scan app / Don't install app) → „Scan app“ → installiert: **echte App = „0.6.1
    (1c7546b) GH“**. Koordinaten Pixel 8: Update-Knopf im Dialog 843,1864 · Installer „Update“ 818,1422 · „Scan app“ 540,1588.
  - **0.6.2 committet + gepusht** (`71e3bd3e`), **CI grün, Release 0.6.2 = latest** (17:49). Tests a/b an Nico
    übergeben (er war gerade selbst im AVD). Dev-App im AVD = „0.6.1 GH“ mit Toast (17:35). Inhalt: Sperre ganz weg (prüft bei jedem Start, `KEY_LAST_UPDATE_CHECK`
    wird nicht mehr benutzt), `GitHubUpdateInstallManager`: Toast bei `STATUS_FAILURE_ABORTED` und anderen Fehlern
    (`pokehub_update_aborted`/`_failed` in `pokehub_strings.xml`, Fehler zusätzlich ins Log), Release-Notiz mit
    „Neu in 0.6.2“ + Hinweisen zu „Unbekannte Apps“ und Play Protect. Plan: Dev-App als 0.6.1 bauen + installieren,
    dann Version 0.6.2, Commit + Push → (a) Dev-App: Update → Cancel → Toast? (b) echte App 0.6.1 aktualisiert
    **sich selbst** auf 0.6.2 (prüft auch den Versionsvergleich im R8-Build).
- **Stand 07.12.2026, ≈ 17:15 – 6h committet + gepusht** (Android `1c7546b3`, Version **0.6.1**). **CI grün, erstes
  echtes Release „PokéHub Emu 0.6.1“** (Tag `0.6.1`, `releases/latest`, `PokeHubEmu.apk` 22 MB, Typ apk).
  Dev-App (0.6.0 GH) zeigt im AVD **„Update available: 0.6.1“** mit dem deutschen Text (Markdown wird sauber
  dargestellt) – Dialog für Nico offen gelassen. Offen: Nicos Schritte 2–3 der Testanleitung 6h (Update installieren,
  echte App als 0.6.1 ohne Dialog). Danach 6i (Abnahme beim Freund). Neu: **Commit + Push ohne Rückfrage** (2).
- **(Vorher) 6h gebaut:** Nico hat dem Plan nicht widersprochen
  (zweimal gefragt) → gebaut wie geplant, Release = Version hochzählen. Geändert im Android-Fork: `Version.kt`
  (`fromAppVersionName`), `VersionTest.kt` (5 neue Tests), `GitHubProdUpdatesRepository.kt` (neuer Vergleich,
  Schalter-Fix, 5 min statt 22 h), `.github/workflows/main.yaml` (Release bei neuer Version, `pokehub-latest` weg),
  neu `.github/pokehub-release.md` (Text für 0.6.1). `AppConfig.versionName` steht noch auf `0.6.0` – **erst vor dem
  Commit auf `0.6.1`**, damit die lokale Dev-App (0.6.0) im AVD das Release 0.6.1 angeboten bekommt.
  **Testplan:** Nico startet AVD → Dev-App (0.6.0, mit Fix) installieren → Push mit 0.6.1 (Nico fragen; Push ist hier
  Teil des Tests) → CI legt Release 0.6.1 an → Dev-App zeigt „Update available: 0.6.1“ → Update installiert die
  echte App `de.nicoczieczor.pokehubemu` drüber (gleiche Signatur) → die meldet als 0.6.1 nichts.
  Stand AVD (17:02): echte App = „0.6.0 (af442e1) GH“ (Nico hat die alte `pokehub-latest`-APK per Link drüber
  installiert – Update ging, Dialog konnte noch nicht kommen, kein 0.6.1), Dev-App mit Fix = „0.6.0 GH“ installiert,
  startet ohne Absturz, danach beendet. **Wartet auf Nicos OK zum Commit + Push.**
  Danach in den Regeln (10.1) noch geklärt: verzweigte Familien, Evoli-Glücksrad, „falsch entwickelt“, Familien aus
  Originaldaten (beide Spieler: verschiedene Seeds, Entwicklungsziele nicht randomisiert – an Nicos ROM geprüft).
- **Stand 07.12.2026 – 6h recherchiert, Plan gezeigt.** CI von `af442e11` grün.
  Befund Updater (gitHubProd): (1) `getCurrentAppVersion` zerlegt „0.6.0 (af442e1) GH“ an Leerzeichen, hält „0.6.0“
  für einen Release-Typ → Ausnahme, wird von `suspendMapCatching` still geschluckt → App meldet nie etwas;
  (2) kein echtes Release, nur Vorabversion `pokehub-latest` → `releases/latest` = 404; (3) Upstream-Fehler
  `shouldCheckUpdates`: Schalter „Check for updates“ **aus** → `return true` (prüft trotzdem); (4) prüft nur alle 22 h.
  Ablauf sonst brauchbar: `RomListActivity` → `UpdatesViewModel` (prüft beim Start) → `ProdUpdateAvailableDialog`
  (Englisch, Release-Text als Markdown) → `GitHubUpdateInstallManager` (DownloadManager → PackageInstaller-Session,
  `REQUEST_INSTALL_PACKAGES` im gitHub-Manifest). Tag muss reine Zahl sein (`0.6.1`, kein `v` – `Version.fromString`).
  **Plan 6h:** Version robust lesen (erste `x.y.z` im Namen, `Version.fromAppVersionName` + Unit-Tests), Schalter-Fehler
  weg, Prüfen bei jedem App-Start höchstens 1×/h; CI: gibt es zur `AppConfig.versionName` noch kein Release → echtes
  Release (Tag = Version, Text aus einer Notiz-Datei, APK), sonst nur bauen + Artifact; `pokehub-latest` fällt weg,
  Link für den Freund `…/releases/latest`. Test: 0.6.1 einmal von Hand ins AVD, dann 0.6.2 → App meldet Update.
- **Stand 07.12.2026, früh (≈ 05:40) – 6g komplett** (6g1 Team/Boxen, 6g2 Run/Verlauf, 6g3 Daten aus dem Spiel –
  alle von Nico getestet, „Passt“). **Committet + gepusht:** Android `af442e11` (6g3), Desktop nur `docs/CLAUDE.md`
  („Projektgedächtnis: Stand nach 6g“). **Zuerst** CI von `af442e11` prüfen (`5ec80e5d` lief gerade).
  **Als Nächstes: 6h In-App-Update** (Roadmap 14; Updater-Versionsvergleich `getCurrentAppVersion` reparieren – zerlegt
  „0.6.0 (abc1234) GH“ an Leerzeichen und wirft, siehe 7; echtes Release mit Tag `0.6.x` statt nur `pokehub-latest`,
  damit die App Updates selbst meldet) – vorher kurz Plan zeigen. Danach 6i Abnahme beim Freund.
  Die Windows-Seiten bleiben wie sie sind (Fokus Handy).
  Danach im Chat noch besprochen (nicht gebaut): **Erstbegegnung + gesperrte Familien** – Nicos Regeln, Ausnahmen
  (Evoli, Geschlechtszweige) und offene Fragen in **10.1**, Skizze des Overlays war ihm zu laut („subtiler“).
  Bleibt Phase 8, außer Nico zieht es vor.
- **Stand 07.12.2026, früh (≈ 05:30) – 6g2 fertig** (Nico: „Super dann weiter“). **Committet + gepusht:** Android
  `5ec80e5d` (CI von `bb52007d` grün).
- **Stand 07.12.2026, früh (≈ 05:10) – 6g1 fertig** (Nico: „passt“, auch Runterziehen der Schublade).
  **Committet + gepusht:** Android `bb52007d`, Desktop nur `docs/CLAUDE.md` („Projektgedächtnis: Stand nach 6g1“).
  **Zuerst** CI von `bb52007d` prüfen (CI von 6f3 war grün). **Als Nächstes: 6g2** (Run + Verlauf, Nico: „mach dein
  Ding“ – Plan steht unten).
  Plan 6g (Nico OK): **6g1** Team & Boxen · **6g2** Run + Verlauf (`RunPage.kt` nach `RunPage.qml` mit `PathStep`,
  `HistoryPage.kt` nach `HistoryPage.qml`; Daten liegen schon in `controller.run.page` / `controller.runLog`) ·
  **6g3** Daten aus dem Spiel (ROM) mit Schalter Original | Aus dem Spiel wie Windows 2g (wichtig, Freund spielt
  randomisiert; heute zeigt Android immer Originaldaten). Nach Nicos OK: committen (fragen), dann 6g2.
- **Stand 07.12.2026, nachts (≈ 02:45) – 6f3 fertig** (Fangrate + Schaden; Details „Was gebaut ist (Phase 6)“ → 6f3).
  Nicos Test bestanden („passt“). **Committet + gepusht:** Android `a06b0e9b`, Desktop nur `docs/CLAUDE.md`
  („Projektgedächtnis: Stand nach 6f3“). **Damit ist 6f komplett.** **Zuerst** CI von `a06b0e9b` prüfen
  (`curl -s https://api.github.com/repos/NicoCzieczor/melonDS-android/actions/runs?per_page=3`; CI von 6f2 war grün).
  **Als Nächstes: 6g** (Live-Seiten Team/Boxen, Run, Verlauf in
  Compose; Vorlagen `TeamPage.qml`, `MonTile`, `RunPage.qml`, `PathStep`, `HistoryPage.qml`; JSON kommt schon aus
  `liveJson`/`views::runPage`/`runLog` – vorher prüfen, was JNI dafür noch fehlt) – vorher kurz Plan zeigen.
- **Stand 07.12.2026, nachts (01:20) – 6f2 gebaut, im AVD geprüft, Nicos Test bestanden („klappt super“)** (Pokédex-Liste
  mit Suche + Pokémon-Seite; Details „Was gebaut ist (Phase 6)“ → 6f2, Testanleitung 6f2).
  **Committet + gepusht:** Android `fe429e40`, Desktop nur `docs/CLAUDE.md` („Projektgedächtnis: Stand nach 6f2“).
  **Zuerst** CI von `fe429e40` prüfen (CI von 6f1 war grün). **Als Nächstes: 6f3** (Fangrate + Schaden; Vorlagen `CatchPage.qml`, `DamagePage.qml`,
  `MonPicker.qml`, `Picker.qml`, `Stepper.qml`, `Toggle.qml`; Kern-Ansichten `catchChances`, `natureOptions`,
  `abilityOptions`, `itemOptions`, `moveOptions`, `damageMove`, `damage`).
- **Stand 07.12.2026, morgens – 6f1 fertig** (Typen-Seite + Typen ziehen + Tastatur-Fix, Nico OK).
  **Committet + gepusht:** Android `564d18c5`, Desktop nur `docs/CLAUDE.md` (`109ff47c`). **Zuerst** CI von `564d18c5` prüfen.
  **Fokus Handy** (Nico, 4.1): Windows nicht mehr nachziehen. 6f ist in
  drei Teile geteilt (Nico OK): **6f1** Grundlage + Typen + Tastatur-Fix · **6f2** Pokédex + Pokémon-Seite ·
  **6f3** Fangrate + Schaden. Details „Was gebaut ist (Phase 6)“ → 6f1, Testanleitung 6f1. Danach committen
  **Als Nächstes: 6f2** (Pokédex + Pokémon-Seite; braucht `Segmented` + `SearchBox` in Compose – in 6f1 bewusst
  noch nicht gebaut, ohne Seite nicht prüfbar). Vorlagen `PokedexPage.qml`, `PokemonPage.qml`, `SearchBox.qml`,
  `Segmented.qml`; Kern-Ansichten `searchSpecies`, `speciesDetail`. Sprites über Coil, scharf (`FilterQuality.None`).
- **Stand 07.12.2026, frühmorgens – 6e fertig:** gebaut, im AVD geprüft, Nicos Test bestanden, Pokéball danach
  noch umgedreht (weiße Hälfte unten). **Committet + gepusht:** Android `b136cf92`, Desktop nur `docs/CLAUDE.md` (`165638cb`).
  Details „Was gebaut ist (Phase 6)“ → 6e. Nico hat entschieden: **Vollbild-Seite** + **Pokéball-Knopf in der
  Tastenleiste** (7). **Zuerst** CI-Lauf von `b136cf92` prüfen (curl wie unten). **Als Nächstes: 6f**
  (Nachschlage-Seiten in Compose: Pokédex + Pokémon, Typen, Fangrate, Schaden – braucht eine JNI-Funktion für
  `views::call`; Tastatur/Textfeld-Punkt aus 6e mit lösen). Vorher kurz Plan zeigen.
- **Stand 07.12.2026, nachts – 6d gebaut und von mir geprüft** (Seiten-Logik als JSON im Kern, Details „Was gebaut
  ist (Phase 6)“ → 6d). **Nicos Windows-Test bestanden, committet + gepusht** (Desktop `9837284a`, Android `06606f7d`, CI lief an).
  **Als Nächstes: 6e** (Compose-Overlay, vorher Layout-Optionen zeigen). **Zuerst** CI-Lauf von `06606f7d` prüfen
  (`curl -s https://api.github.com/repos/NicoCzieczor/melonDS-android/actions/runs?per_page=3`) – sollte grün sein.
- **Stand 06.12.2026, ganz spät – 6c fertig:** gebaut, im AVD von mir geprüft (Spielstand gefunden, Team per JNI
  in Kotlin, Run-Grundstand 49 Pokémon, Dateien in `files/runs`), Nico OK. **Committet + gepusht:** Desktop
  `d1068cc8`, Android `8f2b76f3`. CI grün, `pokehub-latest` hat die neue APK (22 MB, vorher 20 MB). Details „Was gebaut ist (Phase 6)“ → 6c.
  **Als Nächstes: 6d** (Seiten-Logik aus `PokeHubBridge.cpp` als JSON in den Kern) – vorher kurz Plan zeigen.
- **Stand 06.12.2026, später in der Nacht – 6b fertig** (gebaut, Keystore/Secrets durch Nico, CI grün, Release-APK
  im AVD von Nico getestet, gepusht bis `7c756d74`). Details „Was gebaut ist (Phase 6)“. **Als Nächstes: 6c** (Kern +
  JNI, logcat zeigt Team) – Bauplan unter „Nächster Schritt“, vor dem Bauen kurz mit Nico abstimmen.
- **Stand 06.12.2026, nachts – Phase 6 Android begonnen:**
  - Plan von Nico abgesegnet (Schritte 6a–6h in 14, Entscheidungen + Andockstellen in 7):
    Kern per Kopier-Skript, App „PokéHub Emu“ / `de.nicoczieczor.pokehubemu`, Tests im AVD am PC.
  - **6a läuft:** melonDS Android geklont, Remotes umgehängt, `.gitignore`/`.gitattributes`, `scripts/gradle.sh` +
    `scripts/avd.sh` angelegt (nichts committet). Android Studio + SDK installiert, SVM im BIOS an, AVD läuft,
    Fork `NicoCzieczor/melonDS-android` angelegt, `master` folgt `origin/master`, Testspiel-Kopie im AVD.
    Erster Debug-Build ok (8½ min), App im AVD installiert. **Nicos Test 6a ok:** ROM-Ordner gewählt, Platin läuft
    mit Champ-Spielstand. Gemeldet: ab und zu Flackern (vermutlich AVD-Grafik – App rendert standardmäßig in
    Software) und „Bild wird weiß“ = Knopf **DS zuklappen** (`button_toggle_lid`, kein Fehler).
    **6a abgeschlossen:** committet + gepusht als `e21696c4` („PokéHub 6a: Git-Regeln und Build-/AVD-Skripte“) im
    Android-Fork (Actions dort noch aus – erst in 6b mit Keystore/Secrets anschalten). **Als Nächstes: 6b**
    (App-ID/Name, Keystore durch Nico, Secrets, CI auf `gitHubProdRelease`).
  - Die .md hat Änderungen seit dem letzten Commit → beim nächsten Desktop-Commit `docs/CLAUDE.md` neu kopieren.
- **Stand 06.12.2026, später Abend:**
  - **Story-Marker (5b) fertig:** gebaut, von Nico getestet (A + B: neues Spiel, Rivale 203 → Veit; dazu selbst
    probiert: Pokémon überlevelt, dann Arenaleiter besiegt – alles richtig), committet `b2f9dab9` + „Projektgedächtnis:
    Stand nach 5b“, **gepusht**. Details „Was gebaut ist (Phase 5)“ → „5b Story-Marker“.
  - Nicos Spielstände (OneDrive-Run 56:41 und Testspiel) haben beide den **Champ-Titel**. Für Live-Tests vor der Liga:
    neues Spiel im Testspiel; Sicherung `C:\dev\pokehub\testspiel\sicherung-56h-champ.sav` (= aktuelle Testspiel-.sav,
    Nico hat im neuen Spiel nicht gespeichert). Test-Run-Dateien gelöscht → `%APPDATA%\PokeHubEmu\runs\` **leer**.
  - Danach Nachspiel recherchiert (8.4), Plan gezeigt → **Nico hat das Nachspiel gestrichen.** Phase 5 ist fertig.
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
  3. ~~Nachspiel~~ **gestrichen** (Nico, 06.12., nach der Recherche – Notiz in 8.4). **Phase 5 damit abgeschlossen.**
  4. ~~Nico fragen, was als Nächstes kommt~~ → **Phase 6 Android** (06.12.2026). 6a ✓, 6b ✓, 6c ✓, 6d ✓ →
     6e ✓, 6f1 ✓, 6f2 ✓, 6f3 ✓, 6g1 ✓, 6g2 ✓, 6g3 ✓, 6h ✓ (alle getestet + gepusht) → **als Nächstes 6i**.
  - (Alte Notiz zum Nachspiel, nur falls es zurückkommt:) nach dem Champ-Titel anklicken, ob es weitergeht → 11 Nachspiel-Kämpfe als Weg
     (Details „Was gebaut ist (Phase 5)“). Marker dafür vorher genauso in pret suchen (Kampfareal, Kahlberg, Revanchen).
     **Achtung:** Die pret-Skripte (`res/field/…`) liegen **nicht** mehr im Cache (Teil-Klon hat nur `res/pokemon|moves|items`,
     `generated/`) → Sparse-Checkout um `/res/field/` erweitern oder Dateien von GitHub lesen. Normale Trainer (Kampfareal,
     Revanchen?) gehen evtl. über `trainerDefeated` – prüfen, ob die Revanchen eigene Trainer-IDs haben.

---

## C. Was gebaut ist – Details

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
- **Nachspiel – gestrichen (Nico, 06.12.2026).** War geplant: nach dem Champ-Titel per Schalter die 11 Nachspiel-Kämpfe
  als Weg. Recherche (Marker, wiederholbare Kämpfe) steht in 8.4; ein fertiger Bauplan war: `postFights` in den Daten,
  Marker-Arten dauerhaft/merken/Revanche/von Hand, Merkliste im `RunState`, Schalter + Abhaken per Warteschlange.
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

### Was gebaut ist (S2/W2)
- **Phase 5 von 8 – Live (14.12.2026, gebaut, von Nico getestet, committet + gepusht):** Nico: „.md lesen, brauche keinen Plan,
  mach einfach“ → ohne Plan gebaut.
  - Neu `core/game_b2w2.{h,cpp}` (`b2w2Module()`, Schlüssel „b2w2“ = Daten, Codes IRE?/IRD?). Suchen im Namensraum
    `b2w2`: `findSaveData` (SaveData-Muster → Spielstand), `findGameData` (bag*/party* nebeneinander + Gegenprobe
    SaveControl→SaveData), `gameDataPlayTime`, `gameDataZone`, `findBattleSetup` (+0x70 = GameData, party*[0] =
    gefundene Team-Struktur), `findParties` (220 Byte, Art 1–649, Brief/Sticker leer wie Platin), `findBattleMons`
    (Zeiger +0 auf einen Platz einer gefundenen Team-Struktur, gleiche Art, glaubhafte KP/Level; erster Satz gilt).
    Offsets als Konstanten im Header (Decomp + Dumps).
  - Ein Kandidat je Lesen (SaveData→data, Team ganz gültig), Spielzeit aus GameData (`SaveCandidate::aux` = GameData,
    `canTick` nur mit GameData). `cutSave` kopiert den Bereich (0x25FA4 Byte, `storage` leer) und setzt Spielzeit +
    Zone ein (8.5). Fingerabdruck: Trainer ohne Spielzeit + Geld/Orden (nur 8 Byte von Block 52), Team-Kopf, 6 Plätze,
    Pension, 24 Boxen, Box-Kopf, beobachtet = 2 Byte Zone.
  - **KP im Kampf:** `GameModule::mergesBattleParties()` (Platin true) – S2/W2 false → Locator
    `putPartyWithBattleStats`: jedes Team-Pokémon des Spielstands entschlüsselt + sauber wieder verschlüsselt, im Kampf
    (BattleSetup da) KP/KP max/Level aus `battleMonStats` (BattleMons). `fromBattle` = weicht vom Spielstand ab.
    Pantimos zeigt so 0/37 statt 1/37 aus der umsortierten Kampf-Kopie.
  - **Kampf:** `findBattles` = BattleSetup → Kampfart auf PokéHub-Bits (wild/Trainer/Facility/Link/Fang-Demo, Stil ≠
    einzeln = DOUBLES, Wanderer, Legendär-Flag = STATUS_LEGENDARY, multiMode 3/4 = 2-gegen-2, 3/5 = mit KI-Partner),
    Zone, Trainer-IDs, Gegner aus party[1] (+ party[3] bei Multi). Immer „läuft“, Ende nach 4 Lesevorgängen ohne →
    Ergebnis unbekannt. `GameModule::knowsBattleResult()` false → Session zeichnet **keine Begegnungen** auf (sonst
    zählte jeder Kampf als verpasst). `LiveBattle::enemies` jetzt mit `partyMonSize(Daten)` lesen (encounters.cpp).
  - `GameModule::starterMetLocation()` (Platin 16, S2/W2 117 Eventura City) → `run_state` `isStarter(m, game)`.
  - `save_b2w2`: Block 28 `PLAYER` (0xA8, beim Zusammensetzen der .sav mitgeprüft), `PLAYER_ZONE` → `SaveContents::map`.
  - Daten: `gen-data-b2w2.mjs` schreibt `maps` (615 Zonen: key, loc = Ort wie Fangort, wild; type immer „none“ –
    `map_type` der Zonen ist etwas anderes). Team-Seite „Nico · 1 Orden · Vapydro City“, Tod „auf Route 20“.
  - `views` `ballKey` je Generation + Rückfall aus dem englischen Item-Namen („Dream Ball“ → dream-ball; vorher galt
    die Ball-Liste der zuerst geladenen Daten für alle Spiele).
  - Desktop: QML-Texte „Nur Platin“ weg („Noch nicht unterstützt – Geladen ist Diamant – dafür gibt es Team und Boxen
    noch nicht“, Run-Seite genauso), Live-Fenster nimmt die Daten des Moduls. Duo bleibt Platin (PokeHubDuo gibt
    Platin-Daten → `duo_host` baut für S2/W2 keine eigene Seite). Begegnungen-Seite für S2/W2 leer (keine `routes`).
  - **Android:** `androidModule(code)` in `PokeHubAndroid.cpp` gibt nur das Platin-Modul zurück (S2/W2 = „other“ wie
    vorher) – bis S2/W2 Phase 8. Kern gesynct, x86_64-Probe-Build ok, AVD lief nicht.
  - Geprüft: neu `live5-test` (37 Prüfungen: Strukturen, Locator-Reihe Titel → Spiel → Route → Kampf → K.O. → nach dem
    Kampf → PC, Reset aufs Titelbild, Kampf erkennen, Run mit Starter/Tod mit Ort, Level-Cap Mica 18, .sav-Zone,
    Session), `games-test` angepasst, alle Platin-Kern-Tests gleich (ok), check-save/-save5 0 Abweichungen,
    NDK-clang ok, Windows baut, Fotos: Weiß 2 Titelbild (Team live, Ort, Cap, Cresselia-Schublade, Boxen 24) und Platin
    wie vorher. Langsamster Lesevorgang im Test 4,5 ms (mit Kampf).
- **Phase 1 von 8 – Kern modular (13.12.2026, gebaut, von Nico getestet + nachgetestet, committet + gepusht):**
  - Neu `core/game_module.{h,cpp}`: abstrakte Klasse `GameModule` (key, dataFile, handles(code); findParties,
    saveBlocksFrom, explainSaveBlock, cutSave, partyOffset, partyMonSize, putPartyMon, saveRegions, watchedBytes;
    readSave; findBattles), `moduleForCode`/`moduleByKey`/`allModules`, `readLive(data, LiveSave)`.
  - Neu `core/game_platinum.{h,cpp}`: `platinumModule()` + die umgezogenen Platin-Suchen als `pt::findParties`,
    `pt::findSaveBlocks`, `pt::saveBlocksFrom`, `pt::explainSaveBlock`, `pt::saveRegions`, `pt::findBattles`,
    `pt::DTO_*` (vorher locator.cpp/battle.cpp, Inhalt unverändert).
  - `Locator(const GameModule&)`, `BattleWatch(const GameModule&)`; `SaveRegions` = Liste `{kind, index, hash}`
    (Texte von `describeChanges` gleich); `fingerprint()` (FNV) öffentlich in locator.h; `LiveSave::game`.
  - `Session::setGame(module)` (atomar; Desktop aus `onFrame` beim Wechsel des Spielcodes, Android in
    `onRomLoaded`), `setDataProvider(fn)` statt `setGameData` (Worker holt die Daten beim Spielwechsel bzw. solange
    keine da sind). Worker ohne Modul: keine Suche. Spielwechsel → Run sichern, Locator/Kampf/Live-Stand neu, Log
    „Spielmodul: platinum – suche den Spielstand“ bzw. „Spiel wird nicht unterstützt – keine Suche“.
  - `SaveContents::game` (readSaveBlocks setzt „platinum“) → `RunSnapshot::game`, `duo::Side::game`.
    `RunState::fileStem()`: anderes Spiel → `black2-Nico-…`, Platin unverändert.
  - Desktop: `originalData(file)` (Mutex, je Datei einmal), Bridge `loaded.supported` → Zustand „other“,
    `readLive` in Bridge/Live-Fenster. Android: Provider auf `g_data`, „other“ = kein Modul. `duo_host`: eigene Seite
    nur, wenn Modul + Stand + Daten zum Spielcode passen.
  - Geprüft: alle Kern-Tests mit derselben Ausgabe wie vorher (nur Suchzeit rauscht), neu `games-test` (15 ok, u. a.
    Session ohne Spiel → Platin → kein Modul → wieder Platin), Hub-Gegenproben 0 Abweichungen, NDK-clang ok,
    Windows + Android (x86_64) bauen, Fotos: Testspiel live wie immer, Weiß 2 → „Geladen ist Weiß 2 …“/„Nur Platin“,
    keine Run-Datei. AVD lief nicht → Android nur gebaut.
  - Bewusst noch Platin: QML-Text „Team und Boxen gibt es bisher nur für Platin“, Sprite-Adresse, Duo-Grenze 493,
    PK4 in `encounters`/`LiveBattle::enemies`.
  - **Nach Nicos 1. Test (13.12., abends), zwei Fehler, beide behoben (Nachtest bestanden):**
    (1) Weiß 2 → Platin bei offenem PokéHub: Team blieb auf „Nur Platin“, bis er ins Fenster klickte – das geladene
    Spiel (`Bridge::loaded`, daran hängt „other“) wurde nur beim Aktivieren des Fensters gelesen (schon seit 2g so,
    fiel erst beim ROM-Wechsel auf). Jetzt vergleicht `pollLive` alle 250 ms `pokehub::gameCodeFor(emu)` mit
    `loaded.code` → bei Wechsel `refreshLoadedGame()`. (2) Log voller „Kein neuer Stand seit 2.0 s – Inhalt geändert:
    Team-Platz 2“ (≈ 25 s lang, Testspiel in einer Stadt, Pokétch „Team“ an): Zwischenstand der Kampfwerte, siehe
    Forschungsnotiz 14 (13.12.). Platin-Modul (`decodePartyMon`) leert jetzt Brief + Sticker (0x9C–0xEB) jedes
    Team-Eintrags. `locator-test` +2 (halb entschlüsselt in beide Richtungen, 10–50 Wörter) – schlug vorher fehl.
    Alle anderen Tests gleiche Ausgabe, check-save 0 Abweichungen, NDK-clang ok, Kern gesynct.
- **Phase 2 von 8, Teil 1 von 2 – Daten + Nachschlagen (13.12.2026, nachts, gebaut; 14.12. von Nico getestet, committet `32484ca9`/`a3560573`, gepusht):**
  - **Quellen:** `fuddlesworth/pokebw2` (Decomp S2/W2, US) im Cache `C:\dev\pokehub\cache\pokebw2` (Teil-Klon,
    Muster in `tools/pokehub/README.md`): Werte, Formen (`<art>/form_<n>.json`, Liste `res/pokemon/forms.json`),
    versteckte Fähigkeit, Learnsets, Entwicklungen, Attacken, TM-Liste (`src/pml/pml_item.c` `TM_MOVE_LIST`: TM01–92,
    VM01–06, TM93–95), Begegnungstabellen (`res/field/encounters`, je Methode/Edition/Jahreszeit), Zonen → Ort
    (`res/field/zones`: `encounters` + `place`), Trainer. **Deutsche Texte aus der DE-ROM** (`testspiel\w2\
    Weiss2-DE.nds`, Textarchiv `a/0/0/2`, Banknummern = Zeile − 2 in `generated/text_banks.txt`: 90 Arten, 403/402
    Attacken + Beschreibung, 374/375 Fähigkeiten, 64 Items, 27 Wesen, 398 Typen, 109 Orte, 382 Trainernamen
    (komprimiert: `0xF100`, dann 9 Bit je Zeichen über 16-Bit-Wörter), 464 Kategorien; ♂/♀ = `0x246D`/`0x246E`).
    Fangorte (pokebw2 `pml_met_data.c`): 0–153 Bank 0x6d, 30001+ Bank 0x70, 40001+ 0x6e, 60001+ 0x6f.
    pokebw2 hat deutsche Namen/Kategorien nur für 1–493 → aus der ROM.
  - **Generator** `tools/pokehub/gen-data-b2w2.mjs` → `src/nuzlocke/data/b2w2-original.json` (876 KB, eine Datei
    für beide Editionen): 649 Arten (26 mit Formen; Kyurem 1 = Weiß, 2 = Schwarz; Arceus 16 Formen ohne „???“),
    559 Attacken, 164 Fähigkeiten, 639 Items, 17 Typen (kein „???“, Fluch = Geist, „Drachen“), Typentabelle Hub
    `chartFor(5)`, 101 TM/VM (TM01–95, dann VM), 63 Orte mit wilden Pokémon (nach Name zusammengefasst – Siegesstraße
    hat 2 Ortsnummern; Routen nach Nummer, dann Ortsnummer), Methoden grass/darkGrass/shakingGrass/surf/surfRipple/
    superRod/superRodRipple (Gewichte Gras 20,20,10,10,10,10,5,5,4,4,1,1 / Wasser 60,30,5,4,1), `v` black2/white2 nur
    wo verschieden, `s` Jahreszeit nur wo verschieden (13 Tabellen), Weibchen-Sprites aus pokebw2
    (`front_female.png`, 96), Level-Caps Hub + deutsche Namen aus der ROM (Roxie = **Mica**, Marlon = **Benson**,
    Iris = **Champion Lilia**, Top Vier Anissa/Astor/Kattlea/Eugen), `variants`, `generation: 5`, `sprites`
    (PokeAPI `generation-v/black-white/`), `evoPlaces` (Elektrolithhöhle, Moosfelsen Ewigenwald, Eisfelsen Wendelberg).
    Tausch-Partner Laukaps ↔ Schnuthelm abgeleitet (Spiel sagt `SPECIES_NONE`). Gegenproben im Skript: Namen pokebw2
    ↔ ROM, Werte/Typen 1–493 = Platin (493/493), Formen ↔ PokeAPI – keine Hinweise. Noch nicht drin: fights, maps,
    routes (Phase 5/6/8).
  - **Kern:** `GameData::fromJson(text, error, variant)` (behält nur wilde Pokémon der Edition, `gameName` =
    Editionsname), neu `variant`, `generation`, `spriteBase` (fehlt → Platin-Ordner), `evoPlaces`,
    `BattleData::hiddenAbility` (JSON `hidden`), `WildEncounter::season`, `LocationInfo::locs`. `GameId::dataFile`
    (games.cpp: Platin `pt-original.json`, S2/W2 `b2w2-original.json`). `pokedex`: neue Methoden + Jahreszeiten
    („Frühling 25 % · Sommer 5 % …“), Tageszeit nur noch bei morning/day/night, `trade_with_species` („Tausch gegen
    Schnuthelm“), Orte aus `evoPlaces`. `hub_views`: versteckte Fähigkeit („(versteckt)“, auch im Schadensrechner),
    Items mit Chance bei Gen 5 („Maronbeere (50 %)“).
  - **Desktop:** `originalData(file, variant)` (je Datei + Edition), Bridge `gameData` = Daten des geladenen Spiels
    (Diamant o. ä. ohne Daten → weiter Platin), ROM-Daten nur bei Platin, neue Eigenschaften `Hub.generation`,
    `Hub.speciesCount`, `Hub.spriteBase`; `Hub.types` jetzt NOTIFY (war CONSTANT). QML: `Theme.spriteUrl` nimmt
    `Hub.spriteBase`, Pokédex „N Pokémon“ statt fest 493, Formen: Umschalter nur, wenn kein Name abgeschnitten wird
    (`Segmented.elides`, sonst Liste – Kyurem), Fangrate/Schaden: Hinweis „Rechnet vorerst nach den Regeln von
    Platin (Gen 4) …“ bei `Hub.generation >= 5`. `pokehub.qrc` + `b2w2-original.json`.
  - **Geprüft:** neu `nuzlocke_check …/b2w2-original.json b2w2-test` (19 ok), alle alten Kern-Tests + Hub-Gegenproben
    gleich (0 Abweichungen), NDK-clang ok, Windows baut, Fotos mit Weiß 2 (Startseite „Weiß 2 · Originaldaten“,
    649 Pokémon, Picochilla mit B/W-Sprite, Fundorten nur Weiß 2, Kyurem-Liste, Typen 17, Fangrate-Hinweis) und
    Platin (Rotom mit Platin-Sprite, Burmadame/Giratina-Umschalter wie vorher). `nuzlocke_check` nimmt
    `<daten.json>#<edition>`.
  - Android: Kern-Kopie gesynct (enthält `b2w2-original.json` als Asset), zeigt bei S2/W2 aber weiter Platin-Daten → Phase 8.
- **Phase 3 von 8 – PK5 + Spielstand (14.12.2026, gebaut, von Nico getestet, committet + gepusht):**
  - Fachwissen (Layout, Blöcke, Kopien, PK5-Unterschiede) in **8.5**. Fixture: Kopie von Nicos Weiß-2-Run
    `testspiel\w2\W2-Run-main.sav` (Werkzeuge & Abläufe).
  - `core/pk4`: Format nach `GameData::generation` – Gen 5: Team 220 Byte (`PK5_PARTY_SIZE`, `partyMonSize(data)`),
    Wesen 0x41, `Pokemon::hiddenAbility` (0x42), Orte nur 0x7E/0x80, Ball 0x83 → Item (`ballItemGen5`: 17–24 →
    492–499, 25 → 576 – `Pokemon::ball` ist überall die Item-Nummer), `encounterType` 0, Texte `decodeGen5String`
    (UTF-16, ♂/♀, Ersatzzeichen-Paare; kaputte Hälften → �), `decodePkString(data, …)` wählt. Art-Grenze aus den
    Daten (`speciesCount()`, Platin weiter 493). `decryptPk4`/`decodePk4`/`encryptPk4`/`partyStatsPlausible` gehen
    unverändert mit 220 Byte (Puffer 236).
  - Neu `core/save_b2w2.{h,cpp}` (Namensraum `b2w2`): Konstanten aller benutzten Blöcke, `readSaveB2W2(data, bereich)`
    → `SaveContents` (game „b2w2“, Trainer, Team, 24 Boxen mit Namen/Hintergrund, aktuelle Box, Pension nur wenn
    belegt, `badSlots`; ohne Story-Marker/Karte/`gameClear` – Phase 6/8), `readTrainerB2W2`, `readPlayTimeB2W2`,
    `readSaveFileB2W2(datei)` → `B2W2File` {Bereich, valid, fromBackup, count, badBlocks}: setzt den Bereich aus Haupt-
    und Sicherungskopie zusammen wie `SaveData_LoadWithBackup` im Decomp, geprüft werden nur die gelesenen Blöcke.
    Kein `GameModule` für S2/W2 registriert (RAM-Teil fehlt noch → Phase 4/5).
  - `nuzlocke_check`: `sav` erkennt Gen-5-Daten (mit Offset: Bereich liegt dort am Stück, für Phase 4), `monJson` +
    `hiddenAbility`, Ausgabe `game`; neuer Test `save5-test <.sav>` (Text, Datei, Trainer, Team, Boxen, Verschlüsseln
    220 Byte, kaputter Block → Sicherung, beide kaputt → gemeldet, Fußzeile kaputt, Sicherung neuer, gleicher Zähler,
    leer/zu klein, Action Replay).
  - Werkzeug `tools/pokehub/pkhex-dump/` (C#, PKHeX.Core 26.12.2 von NuGet, Ausgabe/obj nicht im Repo) +
    `check-save5.mjs` (README). Gegenprobe: falsche Ball-/Kraftreserve-Zuordnung → 1021 Abweichungen erkannt.
  - Gesehen: Cresselia (Starter? Fangort Eventura City, Lv 5) hat im Spitznamen-Feld Zeichensalat, nicht umbenannt –
    PKHeX liest dasselbe, das Spiel zeigt „퉤?????????“ (Nicos Test). Kein Lesefehler.
- **Phase 2 von 8, Teil 2 von 2 – Rechner Gen 5 (15.12.2026, nachts, gebaut, wartet auf Nicos Test):**
  - **Fangrate** (`core/catch_calc`): Generation aus `GameData::generation`. Gen 5 = wörtlich pokebw2
    `src/battle/server/server_flow_sub.c` `CheckBallCapture`: Wert = (3·maxKP − 2·KP)·4096 [× dunkles Gras] × Fangrate
    × Ball ÷ (3·maxKP) × Status (Schlaf/Eis 2,5, sonst 1,5) in NitroSDK-Festkomma (`FX_MUL` +0x800 >> 12, `FX_Div`
    64/32 + 0x80000 >> 20, `FX_Sqrt` (√(x<<32) + 0x200) >> 10, `FX32_CONST` +0,5 abgeschnitten – Quellen
    `lib/nitro/…/fx_cp.c`, `fx.h`); ≥ 255 → sicher; sonst Wackel-Schwelle 65536 ÷ √√(255 ÷ Wert); **Kritischer Fang**
    (Zufall 0…255 < min(Wert,255) × Faktor ÷ 6, Faktor nach gefangenen Arten: ≤ 30 keiner, > 30 ×0,5, > 150 ×1, > 300
    ×1,5, > 450 ×2, > 600 ×2,5) → 1 Wackler statt 3. Dunkles Gras ×0,3/0,5/0,7/0,8/0,9/1 nach denselben Stufen. Bälle
    Gen 5 (`GetBallCaptureMod`): Netz 3, Tauch 3,5 (Angeln/Surfen), Nest (41 − Lv)/10 nur **unter Lv 30** (max 4), Wieder
    3, Timer 1 + 0,3/Runde (max 4), Finster 3,5, Flott **5**; ohne Safari-/Sport-/Park-/Traumball (Traumball nur im Wald
    der Träume, fängt dort immer). Pass-Kraft „Fangen“ nicht berücksichtigt. Neu: `CatchInput::darkGrass/dexCaught`,
    `catchProbabilityGen5`, `catchConditions(d)` (Schalter mit Texten, Ballnamen aus den Daten), `catchDexSteps(d)`.
    Ansicht `catchChances` liefert zusätzlich `conditions`, `conditionsTitle`, `dexSteps`.
  - **Schaden** (`core/damage_calc`): Gen 5 wie Hub `app.js calculate()` mit `g = 5` + `mechanics.js` `rollsGen5`/
    `chainMods`/`pokeRound` (Decomp `ServerEvent_CalculationDamage`, `FixedRound`, `CalculationBaseDamage` bestätigt den
    Aufbau). Fähigkeiten mit `gen` (neu wirksam: Blitzfänger, Sturmsog, Vegetarier, Multischuppe), Items mit `gen`.
    Über den Hub hinaus (nach Decomp): **Juwel** ×1,5 auf die Stärke, nur erster Treffer (`firstOnly` „Juwel“);
    **Evolith** nur bei Pokémon mit Entwicklung (`damageItemUsable`, auch im Rechner); **Muskelband/Schlauglas 4505/4096**
    (`ItemAttackValueToRatio`, Hub 4506); **Psychoschock/Psychostoß/Mystoschwert** treffen Verteidigung (+ Metallstaub
    wie im Spiel); **Schmarotzer** greift mit Angriff + Angriffs-Stufe des Ziels an (Fähigkeit/Item des Angreifers
    wirken weiter). `damageStats(d, move)`; Ansicht `damageMove` + `atkStat` (atk/spa/foeAtk), `defStat`, `note`,
    `damage` + `moveNote`; `itemOptions(d, …)` (vorher ohne Daten), KO-Chance < 0,05 % → „unter 0,1 % Chance“.
  - **QML:** `CatchPage` ohne Hinweis, Schalter aus `rules.conditions` (Repeater, `page[key]`), Aufklapper-Titel aus
    dem Kern („Besondere Bälle und Gras“), Gen 5: Auswahl „Gefangene Arten im Pokédex“ + Satz zum Kritischen Fang.
    `DamagePage` ohne Hinweis, Stufe/IV/EV folgen `atkStat`/`defStat` (Schmarotzer: „Ang.-Stufe Ziel“, „Ziel Ang.
    IV/EV“ → `defStageAtk`, `defIv[1]`), Notiz der Attacke im Ergebnis.
  - **Geprüft:** `check-catch.mjs --gen5` (→ `check-catch5.mjs`: eigene BigInt-Übertragung des Decomp-Codes, 79 086
    Chancen, + Monte Carlo des Spielablaufs; Gegenproben 4 statt 3 Wackler / Nestball +1 schlagen an),
    `check-damage.mjs --gen5` (12 000 Fälle gegen den echten Hub-Code, Abweichungen per Hub-Ergänzung bzw.
    Umformung – Gegenproben für Muskelband, Juwel, Psychoschock, Schmarotzer, Evolith schlagen an), Gen 4 weiter je
    0 Abweichungen, `b2w2-test` +7 Prüfungen (u. a. Raupy Lv 5 Pokéball 43,9 %), alle Kern-Tests grün, NDK-clang ok,
    Windows baut, Fotos Weiß 2 (Zorua: 46,6 %, Klick „Erste Runde“ → Flottball 100 %; Kleoparda Schmarotzer → Chaneira
    mit Evolith) und Platin (Fangrate wie vorher).
  - **Android (Phase 8):** Kern gesynct, Android zeigt weiter Platin-Daten. Wenn S2/W2 dort kommt: `CatchPage.kt`
    muss die Schalter aus `conditions` + `dexSteps` nehmen (heute fest verdrahtet), `DamagePage.kt` `atkStat`/`defStat`
    (+ `def.stageAtk`) wie das QML.
  - **Nach Nicos 1. Test (15.12.):** (1) Fangrate: Pokémon über die Suche gewählt → alle Teile oben übereinander, FPS
    weg. Log: „Picker.qml:30 Column: possible QQuickItem::polish() loop“ ≈ 35×/s. Der `Picker` hatte als Inhalt eine
    `Column` mit Textbreite `box.width − 44` → Inhalt so breit wie die Auswahl → implizite Breite der Auswahl noch
    breiter → … (wächst endlos, solange kein Layout die Breite festhält, z. B. im Moment des Sichtbarwerdens). Inhalt
    jetzt ein `Item` (implizite Breite 0), Optik gleich. (2) Spielwechsel bei offener Seite: Fangrate/MonPicker/
    Schaden/Pokémon-Seite prüfen `speciesId <= Hub.speciesCount` (Fangrate `hasMon`/`searching`, MonPicker `info` null
    → Suche), Schaden setzt bei `dataChanged` Pokémon aus dem anderen Spiel zurück, Form bei anderem Spiel auf −1,
    Items, die es nicht gibt (Juwel/Evolith in Platin), auf „Kein Item“, unbekannte Attacke → Suche; Pokémon-Seite
    zeigt weiter den letzten gültigen Stand und schließt sich (StackView `pop` bis unter sich), Arceus-Form → −1.
    (3) Attacke wählen warf „page is not defined“ (Schaden Z. 258, seit Phase 2): `page.move = …` ließ über die Bindung
    `pickingMove` die Trefferliste und damit die Zeile verschwinden, der Rest des Handlers lief ins Leere (Stärke nicht
    zurückgesetzt, Suchtext blieb) → `page.chooseMove(m)`. Geprüft per Foto + neuem Haken `SHOT_SWITCH` (Victini
    Fangrate → Suche, Kleoparda/Schmarotzer/Evolith → Suche/Suche/„Kein Item“, Victini-Seite → Startseite, Arceus Form
    9 → Normalform), Log ohne QML-Meldungen.

### Was gebaut ist (Phase 8) – 10.12.2026, allein gebaut (Nico war weg), danach von Nico getestet (8g/8h), Release 0.8.0
- **8a Karte:** `pt::PLAYER_LOCATION` 0x1280, `readPlayerLocation`, `SaveContents::map`, `watchedGeneralBytes`
  (Story-Marker + 4 Byte Karte – nie x/z, die ändern sich bei jedem Schritt). Daten `maps[]` (key, loc, type
  outdoors/town/indoors/cave/underground/none, wild) aus pret `res/field/maps/*/header.json` + `encounters.json` +
  `res/text/location_names.json` (Sparse-Checkout im Cache erweitert um `/include/ /src/ /generated/` und diese
  Dateien). `GameData::map/mapLocation/routeOfLoc`. `RunSnapshot::map`, `RunMon::deathMap`, `RunLogEntry::map`
  (JSON `map`, `death.map`). `views::live.location`, `runSummary.dead[].place`, `runPage.graves[].diedAt`.
- **8b Kampf:** `core/battle.{h,cpp}` (`findBattles(ram, parties)` → Kandidaten, `BattleWatch::update` →
  `current()`/`ended()`; Beginn erst beim 2. Fund, Ende sofort bei Ergebnis ≠ 0, sonst nach 4 Lesevorgängen ohne;
  ein anderer laufender Kampf beendet den alten). `Locator::parties()` (letzte Team-Strukturen, spart 2. Suche).
  Suche ≈ 1,7 ms je Lesevorgang (Desktop, Worker-Thread).
- **8c Regeln:** `core/encounters` – `encounterKind` (wild, double, static, honey, roamer, safari; Trainer/Link/
  Kampfzone/Pal Park/Tutorial = keine Begegnung), `Families` (Union-Find über `evolutions`; Endstufen, verzweigt,
  Evoli), `evaluateEncounters` (Spielzeit-Reihenfolge Grundstand → Begegnung → Fang → Tod; Grundstand-Fänge
  belegen ihren Ort VOR den Begegnungen; danach Fänge ohne gesehenen Kampf), `judgeBattle`. Dupe = eigenes,
  lebendes, nicht freies, nicht verschwundenes Pokémon der Familie (dynamisch: stirbt es → Tod-Sperre, wird es
  freigelassen → frei, „Verschwunden ≠ Verlust“). Glücksrad = FNV-Hash des Schlüssels % offene Entwicklungen.
  Daten `routes[]` aus Hub `locations.js` `encounterList('platin')` + `LOCATION_ORDER`, Aliasse aus
  `SaveViewer/main.js` `DUO_ROUTE_ALIAS.pt` (per Regex), plus Städte mit wilden Pokémon (Zweiblattdorf, Ewigenau,
  Weideburg, Fleetburg, Sonnewik, Liga, Eiseninsel, Kühnheitsufer, See der Kühnheit, Trophäengarten).
- **Annahmen – von Nico am 10.12. geklärt** (10.1): Shiny als erste Begegnung zählt (8f geändert: vorher frei),
  Großmoor ein Ort, verpasste Endstufe = ganze Reihe, Rotom/Kryppuk normal. Offen nur noch: Starter belegt keinen
  Ort (Route 201 hat eigene Erstbegegnung). Doppelkampf = Bit „Doppel“ (auch mit Begleiter).
- **8f** (Desktop `fb4a7106` Regel, `b865308b` Sparsuche; Android `bd79ca91`, `f4cb89b2` auf `phase8`): Shiny-Regel
  (`counted`-Menge: als Erstbegegnung gefangene Shinys sind normale Fänge, spätere frei; `judgeBattle`: offener
  Ort + Shiny → „zählt (Shiny ✦)“, erledigter Ort + Shiny → „darfst du trotzdem fangen“). `BattleWatch` sucht
  außerhalb von Kämpfen nur, wenn sich die Team-Strukturen ändern (Fingerabdruck), im Kampf immer.
- **Android:** `PokeHubAndroid` `battleRevision()`, `routesJson()` (Zwischenspeicher je Run-, Live-, Kampf-
  Revision), JNI + `PokeHubNative.battleRevision/routesJson`, `controller.routes` (LivePolling), `RoutesPage.kt`
  (`HubPage.ROUTES`, Symbol `pokehub_ic_routes`), `EncounterBadge` (eigener Takt 400 ms, auch bei geschlossenem
  PokéHub, Schild oben mittig 5 s). Team-Seite: „Nico · 8 Orden · Route 201“, Details „gestorben mit Lv X auf …“.
- **Windows:** `Hub.routes`, `RoutesPage.qml`, `icons/routes.svg`, Startseite; Team-Seite wie Android. Kein Schild
  (Fenster steht neben dem Spiel – Seite offen lassen). Foto-Modus `SHOT_RUN=<run.json>`.

### Was gebaut ist (Phase 7)
- **7a (07.12.2026, abends, Kern ohne Netz, App unverändert):**
  - `core/soul_link.{h,cpp}` (Namensraum `nuzlocke::soul`): Port von Hub `soul-link.js` – `compute(A, B, pins)`,
    `link/unlink/confirm/ignore/restore`, `partnerOf`, `pairId`. Ergebnis mit Indizes in A/B (`Pair`, `Unpaired` +
    `Reason`, `Warning` death/team/solo mit `sideA`). JS-Feinheiten nachgebaut: Orte aufsteigend (Zahl-Schlüssel eines
    JS-Objekts), `stable_sort` (Hub-`sort` ist stabil). **Ohne Festlegungen (fixes).** Neu gegenüber Hub:
    `Entry::autoLink` = false → Grund `shiny` (Shiny nie automatisch, Partner frei wählen).
  - `core/duo_state.{h,cpp}` (Namensraum `nuzlocke::duo`): `Mon`/`Side` + `buildSide(live, run)` (Kennungen wie
    `makeSnapshot` → gleich wie im Run, Doppelgänger „#2“; Schicksal aus dem Run; nur aus dem Run Bekannte hinten mit
    `area: "none"`; Run eines anderen Trainers wird ignoriert), `sideToJson`/`sideFromJson` (Standardwerte weggelassen,
    Testspiel-Seite 8 KB; fremde Daten geprüft: kaputte Pokémon weg, Texte mit Steuerzeichen/zu lang → leer statt
    abschneiden, doppelte Schlüssel → erster), `linkEntries` (ohne Verschwundene, tot = Run), `computeLinks(shared)`
    (Pins von/auf Verschwundene zählen nicht → Partner wieder automatisch), `Shared` + `sharedToJson/FromJson`
    (`app: "pokehub-emu"`, Website-Session → nullopt, `{}` = frisch), `merge(base, local, server, mySlot)` (eigene
    Seite von hier, Pins 3-Wege, Locks Vereinigung, ohne Ausgangsstand Pins aus der Datenbank), `validKey`.
  - Tests: `nuzlocke_check … duo-test <.sav>` (31 Prüfungen), `… soullink <fälle.json>` +
    `tools/pokehub/check-soullink.mjs` (Zufallsfälle gegen echten Hub-Code inkl. Pin-Änderungen; Gegenprobe mit
    verfälschtem Hub-Ergebnis schlägt an).
- **7c (07.12.2026, nachts; Android, Kern nur `views::duoPage`):**
  - Kern: `views::duoPage(d, status, shared, mySlot, partnerLive)` in `hub_views` (Felder im Header; Pokémon mit
    den `mon()`-Feldern + `own`, `dead`, `deathLevel`; Partner-KP aus dem Broadcast nur, wenn übergeben;
    `fromBattle` = weicht vom gespeicherten Stand ab). `duo-test` +5 Prüfungen.
  - C++ `PokeHubAndroid`: `g_duo` (eigener Mutex `g_duoMutex`, angelegt in `setup`, Datei `files/duo.json`),
    `duoTick` baut bei neuer Live-/Run-Revision die eigene Seite (`buildSide` mit **Original-Daten**, nur
    `LiveState::Live` + `ticking` + Platin) → `setMySide(side, Kampf = partyFromBattle)`, dann `tick`.
    `fromBattle` der Partner-Kacheln immer false: Vergleich mit dem gespeicherten Stand flackerte (der zieht alle
    ≤ 30 s nach) – welches Pokémon kämpft, steht nicht im Broadcast; nur „Kampf läuft“ am Team.
    `duoTakeRequests` (JSON-Liste `k: http|wsOpen|wsSend|wsClose`), Eingaben per Makro, `duoPageJson`
    (Zwischenspeicher je Client- + Daten-Revision; Partner-Broadcast nur bei `partnerOnline`).
    JNI-Klasse `me.magnum.melonds.pokehub.DuoNative`.
  - Kotlin `DuoTransport` (object): **ein** `ScheduledExecutor`-Thread „PokeHub-Duo“ für Takt (250 ms),
    HTTP-Antworten und WebSocket-Ereignisse (OkHttp-Callbacks reichen nur per `post` weiter, Identität der
    Call/Socket-Objekte geprüft); `start()`/`stop()` (Zähler) aus `EmulatorActivity.onCreate/onDestroy`; `stop`
    meldet offene Anfragen als status 0 und schließt Sockets mit `wsClosed`. `wsClose` vom Kern ohne Rückmeldung
    (wie `duo-partner.mjs`). Jede Ausnahme abgefangen (sonst stirbt der geplante Takt still).
    `implementation(libs.okhttp)` (5.5.0) jetzt direkt in `app/build.gradle.kts`.
  - Compose `DuoPage.kt` (`HubPage.DUO`, Symbol `pokehub_ic_duo` = zwei Ringe): ohne Session Erstellen + Code-Feld
    (6 Zeichen, vorbelegt mit `lastCode`; **Großschrift nur per `VisualTransformation`** – Text beim Tippen
    umwandeln brachte die Wortvorschläge von Gboard durcheinander, schnelles Tippen verlor Zeichen) + Beitreten,
    Fehler deutsch mit ✕ (`clearError`); ohne eigene Verbindung nur „Keine Verbindung – verbinde neu …“; in der Session
    Code groß (antippen/„Kopieren“ = Zwischenablage, „Teilen“ = Android-Teilen), Punkte Du/Partner, Partner-Team
    zuerst, dann eigenes (`MonTile`/`LiveChip` aus `TeamPage.kt` jetzt öffentlich; Kachel antippen = Pokédex),
    „Session verlassen“ mit Rückfrage. Startseite: Abschnitt „Soul Link → Duo“. `LivePolling` pollt
    `DuoNative.revision()` → `controller.duo`.
  - AVD-Kniffe: Flugmodus per `scripts/avd.sh adb shell cmd connectivity airplane-mode enable|disable`; Code
    tippen per `input text` (vorher `KEYCODE_MOVE_END` + 6× `KEYCODE_DEL`), Enter = Beitreten. Pixel 8: Duo-Zeile
    auf der Startseite 540,1950 · „Session erstellen“ 540,948 · Code-Feld 540,1342.
- **7d1 (08.12.2026, Kern + Android-Anzeige, committet `8bd244fd`/`020b8927`):**
  - Kern `duo_state`: `Links::locked` (feste Paare, die gerade gelten: beide da, verschiedene Seiten; widersprechende
    Locks → erstes gilt) – `computeLinks` setzt sie **über** alle Pins (auch gleichzeitige Änderungen des Partners).
    `linkAction(shared, act, a, b)` → `LinkEdit{pins, locks}` für confirm/link/unlink/none/ignore/restore (wie Hub
    `linkAction`), `link` mit Shiny → Lock; alles an festen Paaren → nullopt. Aufrufer gibt das Ergebnis an
    `Client::setPins` (7d2).
  - Kern `hub_views`: `duoLinks(d, shared, mySlot)` (Abschnitte death/teamDiff/teamSolo/team/box/grave/solo + ignored,
    eigenes Pokémon unter `me`, Texte deutsch aus dem Kern: Ort, Herkunft, Hinweise, Gründe aus Sicht des Geräts –
    „Kai hat hier nichts“ / „Du hast hier nichts“; Starter beider Seiten → Ort „Starter“; `markDead` = eigener
    Schlüssel, wenn der Partner tot ist) und `duoPick(d, shared, mySlot, key)` (Kandidaten wie Hub `openPicker`,
    `lock` = wird fest). Felder im Header.
  - Android: `duoLinksRevision()`/`duoLinksJson()` in `PokeHubAndroid` (baut bei neuer Client-Revision neu, Revision
    steigt nur bei **anderem Text** – KP-Broadcasts des Partners lösen sonst 2×/s Neuzeichnen aus), JNI
    `DuoNative.linksRevision/linksJson`, `controller.duoLinks`, Polling in `LivePolling` (auf `Dispatchers.Default`).
    Neu `DuoLinks.kt` (`TodoHint`, `PairsView`, `PairChip`, Kette per Canvas – offen = schmaler), `DuoPage.kt`:
    Umschalter **Teams | Paare** (nur wenn beide Seiten da sind), über den Teams „N Sachen zu klären → Paare“,
    Verlassen in beiden Ansichten. Zeilen noch **nicht antippbar** (7d2).
  - **Codes enthalten O und 0** (Server-Alphabet 0–9/A–Z in `duo_new_code`), Droid Sans Mono zeichnet beide fast
    gleich → ich habe mich beim Abtippen selbst vertan. `CodeText` zeichnet die Null mit Schrägstrich (geprüft mit
    Probe-Code „B0O0I1“). Das Eingabefeld zeigt weiter ohne Strich (BasicTextField).
  - Testpartner: `duo-partner.mjs --other` (als „Testpartner“ 11111/22222, Schlüssel der eigenen Fänge umgeschrieben –
    sonst haben AVD und Partner mit demselben Spielstand dieselben Schlüssel und Pins kollidieren) und Befehle
    `dead/box/release/shiny <platz>`; **Plätze jetzt 1–6** (vorher 0-basiert, auch `hit/hp/faint`). Pipe-Befehle `as`,
    `dead`, `box`, `release`, `shiny` in `tools/duo_pipe.cpp`. Befehle aus dem Hintergrund schicken:
    `tail -f befehle.txt | node … &` und Zeilen an die Datei anhängen.
  - Geprüft im AVD: Hinweis „6 Sachen zu klären“, Partner tot (beide Richtungen, rot), nur einer im Team (orange),
    Shiny „Partner frei wählen“, Freigelassenes → eigenes „Testpartner hat hier nichts“ (kein Tod), getauschte
    „Getauscht“, Box 41, Ansicht bleibt beim Hin- und Herschalten, Session übersteht App-Neustart.
- **7d2 (08.12.2026, nachts; Kern + Android, zusammen mit 7d3 committet `eca9360c`/`a58b59cf`):**
  - Kern `views::duoLinks`: jede Zeile hat jetzt `acts` (Knöpfe der Schublade: `{act, a, b, text, kind:
    primary|normal|danger}`), `reason` (nur solo, `soul::reasonName`) und `lockNote` (feste Paare). Paar: zuerst
    „Meins als tot markieren“ (danger, nur wenn `markDead`), „✓ Passt“ (nur „prüfen“), „Partner ändern“, „Trennen“;
    festes Paar: keine Knöpfe, nur `lockNote`. Ohne Partner: „Partner wählen“ (primary), „Automatisch“ (nur bei
    blocked/partnerGone), „Nicht im Run“. `act = pick` öffnet die Auswahl, `markDead` = Run, sonst
    `duo::linkAction`. Damit braucht Windows (7e) keine eigene Logik. `duo-test` +7 Prüfungen.
  - Android C++: `duoLinkAction(act, a, b)` (unter `g_duoMutex`: `linkAction` → `Client::setPins`; abgelehnt → Log),
    `duoPickJson(key)` (`views::duoPick`). JNI `DuoNative.linkActionBytes/pickJsonBytes`, Kotlin
    `DuoNative.linkAction/pickJson`, `DuoTransport.linkAction` (auf dem Duo-Thread, danach `drain`).
  - Neu **`HubSheet.kt`**: gemeinsame Schublade (`HubSheetState` mit `open/drag/scroll`, `BoxScope.HubSheet(sheet,
    visible, maxHeight, onDismiss) { … }`: Tippen daneben, Zurück, Runterziehen, Griff, Rand). Team-Seite darauf
    umgestellt (`DetailSheet` ist jetzt nur noch Inhalt, `ColumnScope`). **Künftige Schubladen nur noch damit.**
    Eigene `BackHandler` im Inhalt gewinnen (später komponiert) → so geht „Zurück“ in der Partner-Auswahl erst zu
    den Knöpfen. `TextAction` (TeamPage) ist jetzt paketweit.
  - `DuoLinks.kt`: Zeilen antippbar (`PairRow` + `PairBody`, auch oben in der Schublade), `PairSheetState` (Zeile
    per id, sonst Stand beim Antippen; `pickKey`; `confirm` = „markDead“ oder Schlüssel des Shiny-Kandidaten),
    `PairActions` (Knöpfe aus `acts`; „Meins als tot markieren“ mit Rückfrage → `PokeHubNative.markDead`),
    `PickPartner` (`produceState` auf `DuoNative.pickJson`, neu bei jedem neuen Paar-Stand; Gruppen wie Hub;
    `lock` → Rückfrage „Festes Paar?“; unten „Zurück“ + „Ohne Partner lassen“ = `none`), `ConfirmBox`,
    `SheetButton`. „N nicht im Run“: je Pokémon „Zurückholen“ (`restore`). `DuoPage.kt`: Seite in
    `BoxWithConstraints`, `HubSheet` unten.
  - Geprüft im AVD gegen `duo-partner.mjs --other` (`dead 1`, `shiny 4`): Passt → „manuell“ (Pins beim Partner),
    Meins als tot → Rückfrage → Friedhof + Team-Seite „TOT“, Shiny-Bisaflor wählen → Rückfrage → „fest“, festes
    Paar ohne Knöpfe + Hinweis, nicht mehr in fremden Auswahllisten, Trennen → beide „Manuell getrennt“,
    Automatisch-Knopf, Nicht im Run → Zurückholen, Partner wählen → „manuell“, Zurück in der Auswahl → Knöpfe,
    Team-Schublade (Tot-Hinweis, Ziehen schließt).
  - Kleinkram gesehen: Bei Shiny-Namen („Bisaflor ✦“) rutscht die Zeile darunter 1–2 px tiefer (✦ aus einer
    Ersatzschrift, höher) – egal.
  - **Nach Nicos 1. Test (08.12., ≈ 03:00):**
    - **„Automatisch“** (`linkAction restore`, gilt auch für „Zurückholen“) gibt jetzt auch gesperrte Pokémon am
      gleichen Fangort auf der anderen Seite frei – ein Tipp, und das Paar steht wieder (vorher Hub-Verhalten: nach
      „Trennen“ beide gesperrt, eine Seite zurück → „… hat hier nichts“).
    - **Tod = Tod** (Entscheidung in 10): Abschnitt „Partner tot“ und Knopf „Meins als tot markieren“ sind weg. Ein
      Paar mit einem Toten steht sofort im Friedhof (`duo::deadInPair`), der Lebende als „Tot · Soul Link“; Hinweis
      „Stirbt bei X automatisch mit, sobald die App dort läuft“, solange es dort noch lebt. Jede App trägt den Tod
      ihres Pokémon selbst in den Run ein: Kern `duo::soulLinkFates(shared, mySlot, run)` → `kill`/`revive`, Android
      `soulLinkTick` im Duo-Takt (bei neuer Client- oder Run-Revision; je Schlüssel höchstens alle 10 s einreihen) →
      `Session::soulLinkDeath/soulLinkRevive` (gemeinsame `fateQueue`, jetzt `FateChange`).
    - Run: `RunMon::linkPartner` (tot durch diesen Partner), `linkSpared` (von Hand zurückgenommen → derselbe Partner
      tötet es nicht nochmal); Log `death` from 2 „Soul Link (Partner gestorben)“, `revive` from 2 „Soul Link (Partner
      lebt wieder)“ – lebt der Partner wieder (sein K.O. zurückgenommen), lebt es automatisch wieder. `duo::Mon::linkDeath`
      geht mit in die Seite (sonst würde ein von Hand zurückgenommener Tod sofort wieder durch den Partner getötet,
      der ja nur wegen ihm tot ist). `runSummary.dead[…].soulLink` → Team-Seite „☠ Tot · Soul Link“ + eigener Text
      beim Zurücknehmen; Verlauf „· Soul Link“.
    - Testpartner (`duo-pipe`) macht das auch (stirbt/lebt mit, Log „Soul Link: …“), neuer Befehl `revive <platz>`.
    - **Fehler beim ersten Probelauf:** ANR – `soulLinkTick` wurde im kurzen Weg von `duoTick` noch unter
      `g_duoMutex` aufgerufen und sperrte sie nochmal (std::mutex ist nicht rekursiv → Duo-Thread hängt, UI wartet
      auf `DuoNative.revision()`). Behoben, Stolperfalle in 12.
    - Geprüft im AVD gegen den neuen Testpartner (Session 1PAB7K): Beitreten → Partner stirbt sofort mit Vulnona/
      Walraisa mit (AVD-Seite tot); `dead 2` → AVD-Mamutel stirbt mit (Log), nichts „zu klären“; `revive 2` →
      lebt wieder (Log); `dead 3` → Groudon tot, Team-Seite „☠ Tot · Soul Link“ → von Hand zurück → bleibt am
      Leben; Mamutel in Nicos Session per „Automatisch“ mit einem Tipp wieder „auto“-Paar.
  - **Nach Nicos 2. Test (08.12., ≈ 03:20):**
    - **Tod im Duo:** Paar-Schublade hat „Tod zurücknehmen“ (tote Paare, zuerst; auch tote Einzelne) und „Als tot
      markieren“ (lebende, zuletzt, rot; nur eigene – der Partner stirbt per Soul Link mit). Beide mit Rückfrage; die
      Texte kommen aus dem Kern (`acts[].confirm {title, text, ok}`, „Dein X und X von <Partner> leben dann wieder“).
      Gehen auch bei festen Paaren. Kern `duo::fateAction(shared, mySlot, act, a, b)` → `FateEdit{killOwn, reviveOwn,
      revives}`: eigene über die Run-Warteschlange (`Session::markDead/reviveMon`, wie Team-Seite), die des Partners
      als **Auftrag** `Shared::revives` (Schlüssel → `Mon::deathMs` = Todeszeit des Besitzers, kennzeichnet genau diesen
      Tod; JSON `revives`, Zusammenführen = Vereinigung/neuester). Die App des Partners führt ihn aus
      (`LinkFates::reviveAsked` → `soulLinkRevive(key, 3)`, Log „Tod zurückgenommen: X – vom Partner im Duo“,
      Verlauf „· vom Partner im Duo“). Aufträge bleiben stehen – stirbt es später wieder, passt die Zeit nicht.
      `RunTracker::revive(id, ms, from)` (0 von Hand / 2 Soul Link / 3 Duo), `Client::requestRevives`, JNI
      `DuoNative.fateAction` → `pokehub::duoFateAction`, `DuoTransport.fateAction`. Testpartner führt Aufträge aus und
      setzt Todeszeiten.
    - **Hinweis an der Kachel:** `duoLinks.marks` = { Schlüssel: { kind solo|team, text „Kein Partner“ | „Partner
      nicht im Team“ } } für Team-Pokémon beider Seiten (Abschnitte teamSolo/teamDiff). `MonTile(mark = …)`: Rand
      orange 2 dp + Schildchen oben rechts auf dem Rand (getönt, nicht knallig). Auf der Team-Seite und in den
      Duo-Teams (beide über `controller.duoLinks`, wird auf allen Seiten gepollt).
    - Geprüft im AVD (Session 5H079I gegen Testpartner): `dead 6` → Milotic stirbt mit → Friedhof → „Tod
      zurücknehmen“ → Rückfrage → beide leben (AVD-Log + Partner „Tod vom Partner zurückgenommen“); Groudon „Als tot
      markieren“ → Rückfrage → tot, Partner-Groudon stirbt mit; `shiny`/`box` → Schildchen „Kein Partner“ /
      „Partner nicht im Team“ in Duo-Teams und Team-Seite.
    - Stolperer beim Bauen: Mein eigener Testpartner hielt `build/nuzlocke_check.exe` offen → Linker-Fehler, die
      Tests liefen kurz mit der alten Datei („Alles ok“ war nichtssagend). **Vor dem Bauen Testpartner beenden.**
- **7d3 (08.12.2026, früh; nach Nicos 3. Test 7d2 – Shiny-Zusatzlink, Reiter-Seite):**
  - Kern `duo_state`: `Shared::locks` = **Shiny-Links, zusätzlich** zu den normalen Paaren (Ziel behält seinen
    Partner → zwei). `Links::shiny` (Index-Paare) + `shinyOf` (statt `locked`); gültig nur mit einem Shiny, je
    Pokémon höchstens einer; Partner-Pins von/auf Shinys zählen nicht, Shiny-Link schlägt Ignored-Pins. `allLinks`,
    `linkGroup` (Soul-Link-Gruppe über alle Verknüpfungen). `linkAction link` mit Shiny → nur Lock, nimmt niemandem
    den Partner; Shiny mit Link = alles gesperrt, Ziel darf seinen normalen Partner ändern (nicht „ignore“).
    `soulLinkFates` über Paare + Shiny-Links (je Pokémon ein kill) → Kette läuft über beide Apps. `fateAction revive`
    nimmt die ganze Gruppe zurück.
  - Kern `views::duoLinks` neu (Felder im Header): `rows` (Map), `byKey`, `partners`, `marks`, `open` (Sachen:
    noPair = eigenes + Partner-Pokémon im Team ohne Partner = **eine** Sache mit „Verknüpfen“, solo, team, both),
    `check`, `box` (nach eigenen Boxen, „Pension“, „Nur bei <Partner>“), `graves`/`gravesSolo` (neueste zuerst),
    `ignored` (eigene Zeilen mit „Zurückholen“). Gruppen-Tod: stirbt einer, ist die ganze Gruppe im Friedhof.
    Team-Regel je Pokémon: im Team → genau ein Partner im Team (0 → „Partner nicht im Team“, 2 → an beiden „Nur einer
    erlaubt“). Rückfrage-Texte nennen die ganze Gruppe („Dein X, dein Y und Z von Kai leben dann wieder“).
    `duoPick`: Shiny-Kandidaten mit `lock`, Gruppe „Schon verknüpft – behält seinen Partner (dann zwei)“.
  - Tests `duo-test` 96 ok (neuer Block „Shiny mit zweitem Partner, Tod als Kette, Team-Regel“).
  - Android: `DuoPage.kt` = schmale Code-Zeile (Code antippen kopiert, ⋯ = Kopieren/Teilen/Verlassen) + Reiter
    `DuoTabs` (Offen mit Zahl), beide kleben oben, jeder Reiter eigene Scroll-Lage. Team-Reiter = Kacheln wie vorher,
    `MonTile(partners = …)` zeigt unten links klein den/die Partner; Kachel → Paar-Schublade mit allen Zeilen des
    Pokémon + „Im Pokédex ansehen“. `DuoLinks.kt` neu: `BoxTab` (Raster 4 Spalten, `PairTile`), `GraveTab`
    (`GraveTile` 3 Spalten), `OpenTab` (`IssueCard`, `CheckRow` mit „✓ Passt“), Schublade `PairSheetState.open(ids,
    links, mon)` zeigt mehrere Zeilen. `TodoHint`/`PairsView`/Umschalter Teams | Paare sind weg.
- **7b (07.12.2026, abends, Kern ohne Netz, App unverändert):**
  - `core/duo_client.{h,cpp}` (`duo::Client`, Protokoll in Abschnitt 10 „So gebaut“): Bedienung `create`, `join(code)`
    (Leerzeichen/Kleinschreibung egal, Unsinn ohne Anfrage → `not_found`), `leave` (ohne letztes Speichern),
    `setMySide(side, inBattle)` (bei jedem Live-Stand), `setPins(pins, locks)`; Ausgabe `status()` = `{state:
    idle|busy|online|offline, busy, error: not_found|full|too_many|website|lost|offline|failed, code, lastCode, slot,
    partnerOnline, pending}`, `shared()`, `partnerLive()`, `revision()`. `step()` entscheidet nach jedem Ereignis, was
    als Nächstes zu senden ist (Anmelden → Wünsche → Mitgliedschaft → Laden → Speichern → Lebenszeichen → Realtime).
    Datei (`storePath`): Geräte-Kennung, Tokens, Session/Platz, letzter Datenbank-Stand + eigener Stand + „ausstehend“
    (Merge nach Neustart). Website-Session beim Beitreten → gleich wieder verlassen, Fehler `website`.
    `HUB_SUPABASE_URL`/`HUB_SUPABASE_ANON_KEY` im Header (= Hub `Duo/main.js`, geprüft).
    `LiveTeam` + `liveToJson`/`liveFromJson` (geprüft) / `liveFromSide`.
  - Tests: `duoclient-test` (56 Prüfungen, Fake-Server nach `duo-setup.sql` inkl. Plätze/Übernahme/Fehlversuche/RLS,
    Realtime mit Presence/Broadcast/Heartbeat): erstellen, beitreten, KP live + Takt, Spielzeit allein, Konflikt →
    zusammenführen, Netz weg, Token 1 h/401/ungültig → neue Kennung + Platz, Neustart mit Ausstehendem, voll,
    unbekannt, Website, 526-Aussetzer, Heartbeat tot, Verlassen + erneut. Gegenprobe: Zusammenführen abgeschaltet →
    5 Fehler. Pipe-Modus `nuzlocke_check … duo-pipe <store|-> [<.sav>]` (`tools/duo_pipe.cpp`) +
    `tools/pokehub/duo-partner.mjs` (README dort).
  - **Echt gegen Supabase (07.12., ≈ 21:00):** zwei Partner-Prozesse, Session `SV3MPG` (Testspiel-Seiten, beide wieder
    ausgetreten, Zeile bleibt in der Datenbank): Anmelden, Erstellen, Beitreten, Realtime, Presence beidseitig,
    Seite nach 2 s beim anderen, KP im Kampf alle 2 s live beim Partner, Verlassen – alles ok. Dabei ≈ 4 anonyme
    Test-Nutzer angelegt (auch durch curl-/Node-Proben beim 526).

- **7e1 (08.12.2026, nachmittags; Kern + Android-Umbau + Windows, getestet, `fb4472ba`/`cd6c8e51`):**
  - Kern `core/duo_host.{h,cpp}` (`duo::Host`): Client + `tick(now, Session*, Original-Daten, Spielcode)` (eigene Seite
    nur bei `Live` + `ticking` + Platin, dann `soulLinkTick` außerhalb der Sperre), Netz-Eingaben, Bedienung,
    `linkAction`, `fateAction(…, Session*)`, Ansichten `page`/`linksRevision`/`links`/`pick` (nlohmann::json, Zwischen-
    speicher mit „gültig“-Merker – Revisionen dürfen bei 0 anfangen). Eigener Mutex. `tick` + Netz aus einem Thread.
  - Android: `PokeHubAndroid.cpp` Duo-Teil nur noch Weiterreichen (`g_duo` = `shared_ptr<Host>` unter `g_mutex`,
    `duoHost()`), JNI/Kotlin unverändert. x86_64-Build 36 s.
  - Windows: `desktop/PokeHubDuo.{h,cpp}` (Host + `QNetworkAccessManager`/`QWebSocket`, alle Netz-Signale
    `QueuedConnection`, Takt 250 ms, `start()` aus `addMenu` beim ersten Fenster → teilt dessen Spiel, Programmende
    schließt Sockets). `PokeHub.cpp`: Emu-Thread merkt sich den Spielcode je Instanz (`gameCodeFor`, atomar – kein
    anderer Thread fasst die Cart an), `appDataDir()`. `desktop.cmake`: `Qt6::WebSockets` (MSYS2-Paket
    `mingw-w64-ucrt-x86_64-qt6-websockets` 6.12.1 installiert). Bridge: `Hub.duo`, `Hub.duoLinks` (in `pollLive`
    nur bei neuer Revision umgewandelt), `duoCreate/Join/Leave/ClearError`, `duoLinkAction`, `duoFateAction`,
    `duoPick`, `copyText`.
  - QML: Kachel-Bausteine aus `TeamPage.qml` als eigene Dateien (`MonTile` mit `death`, `capLevel`, `mark`,
    `partners`; `MonIcon`, `GenderMark`, `StatusBadge`, `HpBar`, `LiveChip`, neu `LinkMark`). `DuoPage.qml`: ohne
    Session (Erstellen, Code-Feld Consolas mit Großschrift nur in der Anzeige, letzter Code vorbelegt, Fehler),
    Session (Code-Zeile: Code anklicken kopiert, Punkte, ⋯ = Kopieren/Verlassen mit Rückfrage; 4 Reiter mit Zahl an
    „Offen“, je Reiter eigener Flickable), Team-Reiter wie Android (Kachel → vorerst Pokédex). Box/Friedhof/Offen
    zeigen „kommt in 7e2“. Startseite „Soul Link → Duo“, `icons/duo.svg`, `Theme.warning` (#ff9944). Team-Seite:
    Schildchen (`marks`), keine Partner-Symbole (wie Android).
  - `scripts/shot.sh`: `SHOT_APPDATA=<ordner>` (eigener APPDATA für Probeläufe). Neu `scripts/start-pokehub-test.cmd`.
    Seit 15.12. auch `SHOT_SWITCH='pt-original.json#platinum@6000'` (ms nach dem Start Daten eines anderen Spiels laden
    – Spielwechsel bei offener Seite nachspielen; Foto mit `SHOT_DELAY` danach).
- **Ablauf Probelauf Windows-Duo (ohne Spiel):** `SHOT_APPDATA=$SP/appdata SHOT_CLICKS="206,303@2500" SHOT_DELAY=8000
  scripts/shot.sh … duo '{}'` → Log „Duo: in Session XXXXXX“; Testpartner beitreten lassen; zweiter Lauf mit gleichem
  `SHOT_APPDATA` setzt die Session fort und zeigt das Partner-Team.

- **7e2 (08.12.2026, abends; nur Desktop, getestet, `f7616d8c`):**
  - `DuoPage.qml` nach Android `DuoLinks.kt`: Reiter Box (Raster 4 Spalten aus `PairTile`, nach Boxen, „N nicht im
    Run“ mit „Zurückholen“), Friedhof (`GraveTile` 3 Spalten, „Ohne Partner gestorben“), Offen (`IssueCard` mit
    Knopf + „Anders …“, „Zu prüfen“ mit `CheckRow` + „✓ Passt“). Paar-Schublade `pairSheet` (Popup wie Team-Details,
    `slide`): Zeilen per id (neuester Stand, sonst Schnappschuss), Knöpfe aus `acts` (Rückfrage an Stelle des
    Knopfs, „Als tot markieren“ je Pokémon nur einmal), „Im Pokédex ansehen“ bei Team-Kacheln, `PickPartner`
    (`Hub.duoPick`, Shiny-Rückfrage, „Zurück“/„Ohne Partner lassen“). Team-Kachel → Schublade mit allen Zeilen.
    Raster: letzte Zeile mit unsichtbaren Platzhaltern auffüllen (feste Breite per `preferredWidth` ließ den
    Hintergrund verschwinden). Bausteine `DashedFrame`, `SecHead` (`rightText` – `right` ist eine Item-Eigenschaft),
    `PairChip`, `EmptySlot`, `PairBody`, `SrcBadge`, `TileMon`, `PillButton`, `SmallButton`, `TextAction`,
    `SheetButton`.
  - **Duo-Vorschau für Fotos:** `nuzlocke_check <daten> duo-preview <.sav> <aus.json> [dead3 shiny5 box2 mydead1 …]`
    (Platz 1 = .sav, Platz 2 = dieselbe .sav als Testpartner 11111/22222; Befehle ändern den Partner, `my…` die eigene
    Seite; Plätze 1–6 der **aktuellen** Team-Reihenfolge) → `{status, mySlot, shared}`.
    `SHOT_DUO=<aus.json> scripts/shot.sh … duo '{}'` → Bridge rechnet Seite + Paare daraus, `duoLinkAction` und
    `duoPick` laufen auf dem Vorschau-Stand (Tod-Knöpfe nur Log) → Bedienung per `SHOT_CLICKS` prüfbar.
    Koordinaten (412 × 860): Reiter Team 66 · Box 160 · Friedhof 252 · Offen 340 (y 147).

### Was gebaut ist (Phase 6)
- **6a ✓ (06.12.2026, `e21696c4`):** Klon, Remotes, `.gitignore`/`.gitattributes`, `scripts/gradle.sh` + `scripts/avd.sh`,
  SDK/NDK, AVD „Pixel 8“; unveränderter Build läuft im AVD (Details 7).
- **6b ✓ (06.12.2026, `83b15f73` + Aufräum-Commit `7c756d74`, beide gepusht, von Nico getestet):**
  `applicationId` `de.nicoczieczor.pokehubemu`, `app_name` „PokéHub Emu“ in allen 8 `values*/strings.xml` + Debug
  („PokéHub Emu Dev“), `AppConfig.versionName = "0.6.0"`, `GitHubApi.kt` → `NicoCzieczor/melonDS-android`, `main.yaml`
  neu, `release.yaml` + `release-playstore.yaml` gelöscht (alles in 7).
  - Keystore `C:\dev\pokehub\keystore\pokehub-emu.jks` (Alias `melonds`, **ein** Passwort für Store + Key), von Nico
    angelegt, Datei + Passwort von ihm gesichert (USB-Stick). Secrets `MELONDS_KEYSTORE` (Base64 der Datei) +
    `MELONDS_KEYSTORE_PASSWORD` gesetzt, Actions an. Neu erzeugen wäre `keytool -genkeypair -v -keystore … -alias melonds
    -keyalg RSA -keysize 2048 -validity 10000` (aus Android Studios `jbr\bin`) – würde aber die Signatur ändern.
  - CI ≈ 13 min grün → Release **`pokehub-latest`** (Vorabversion), `PokeHubEmu.apk` 20 MB, „0.6.0 (7c756d7) GH“.
    Link damals `…/releases/tag/pokehub-latest` – **seit 6h:** https://github.com/NicoCzieczor/melonDS-android/releases/latest
  - Signatur geprüft (`apksigner verify --print-certs`, build-tools im SDK, `JAVA_HOME` = `jbr`): Zertifikat SHA-256
    `0c10d8a30b295d35ab5c7b0942c77c8debe9d2f1aebd9cab32b014dcc747c013` → künftige APKs müssen denselben Wert haben.
  - AVD hat jetzt drei Apps: `me.magnum.melonds.dev` (alt, 6a), `de.nicoczieczor.pokehubemu.dev` (Debug),
    `de.nicoczieczor.pokehubemu` (Release aus der CI). Beide neuen mit ROM-Ordner Downloads/PokeHub, Platin läuft.
  - **Panne:** `git add -A` nahm `common/bin/`, `rcheevos-api/bin/` mit (Kopien der Quellen von der VS-Code-Java-
    Erweiterung) → per `git rm --cached` + `.gitignore` entfernt. **Vor jedem Commit `git status` lesen, nie blind `add -A`.**
  - Kleinkram offen: eigenes App-Symbol (noch die Melone); Updater-Versionsvergleich (7) vor einem echten Release reparieren.
- **6c ✓ (06.12.2026, ganz spät; Desktop `d1068cc8`, Android `8f2b76f3`, beide gepusht, Nico OK):**
  - **Desktop-Fork:** `scripts/sync-core-android.sh` (ersetzt `melonDS-android/app/src/main/cpp/nuzlocke/` komplett
    durch `CMakeLists.txt`, `core/`, `third_party/`, `data/` + `KOPIE-NICHT-BEARBEITEN.txt` mit Commit-Stand).
    `src/nuzlocke/CMakeLists.txt`: `nuzlocke_check` nur `if (NOT ANDROID)`. Kern: `Log::setEcho(fn)` (jede Zeile
    zusätzlich an eine Funktion, Android → logcat; Desktop setzt nichts). `catch_calc.cpp`: `3 : 1` → `3.0 : 1.0`
    (clang: Narrowing in `{…}` ist ein Fehler, GCC warnt nur) – `check-catch.mjs` weiter 0 Abweichungen, alle
    Kern-Tests grün.
  - **Android-Fork:** `app/src/main/cpp/pokehub/PokeHubAndroid.{h,cpp}` (statische Sessions je Instanz-ID, `setup`
    = Spieldaten + `filesDir` → Log `files/pokehub.log`, Runs `files/runs`, keine Diagnose-Dumps; `onFrame`,
    `onRomLoaded` loggt „Spiel geladen: Platin (CPUD)“; `liveJson` = vorläufiges JSON `state` none/other/search/live/
    lost, `game`, `trainer`, `party` [key, species, name, nickname, level, hp, hpMax, egg, battle], `inBattle`,
    zwischengespeichert je Revision) und `PokeHubJNI.cpp` (Texte als UTF-8-`ByteArray`, nicht `jstring`).
    Hooks `MelonInstance.cpp` (Include, `loadRom`, nach `RunFrame`), `app/CMakeLists.txt` (`add_subdirectory`,
    2 Quellen, `log nuzlocke_core`), `build.gradle.kts` (`main.assets` += `src/main/cpp/nuzlocke/data` →
    Asset `pt-original.json`). Kotlin `me.magnum.melonds.pokehub.PokeHubNative` (`start(context)` aus
    `MelonDSApplication.onCreate` im Hintergrund-Thread, `liveRevision()`, `liveJson()`,
    `logTeamChanges(scope)` = vorläufiger Beobachter aus `EmulatorActivity.onCreate`, schreibt „Team (live): …“
    nach logcat – kommt in 6e/6g weg). `scripts/avd.sh install` nimmt die neueste Debug-APK und installiert mit `-t`.
  - AVD-Probe: logcat `-s PokeHub` zeigt Start, „Spiel geladen: Platin (CPUD)“, „Modul aktiv“, Ladepuffer
    (56:44:58 / 56:45:30 wie Desktop), Team-Zeile, nach „Weiter“ Live-Kopie `0x0227E2DC` + „Run begonnen – Grundstand
    mit 49 Pokémon“. Run-Datei `files/runs/Nico-13706-52857.json` (nur im AVD, stört Windows nicht).
  - Probe-Build nur x86_64: `scripts/gradle.sh :app:assembleGitHubProdDebug -Pandroid.injected.build.abi=x86_64`
    (≈ 2½ min) → APK liegt dann unter `app/build/intermediates/apk/gitHubProd/debug/` (nicht `outputs/`!) und ist
    „test-only“ (adb `-t`). Die `outputs/`-APK ist dann veraltet.
  - Bedienen im AVD per Skript: `input tap` ist zu kurz fürs Spiel → `adb shell input swipe x y x y 200`
    (200 ms gedrückt). Tasten im Hochformat (1080 × 2400): A 1012,2215 · START 597,2345.

- **6d gebaut (07.12.2026, nachts; Plan `C:\Users\Cziec\.claude\plans\gentle-mapping-pelican.md`), Nicos
  Windows-Test bestanden, committet + gepusht: Desktop `9837284a`, Android `06606f7d`):**
  - Kern `core/hub_views.{h,cpp}` (Namensraum `nuzlocke::views`, liefert `nlohmann::json`, Felder im Header
    beschrieben): `mon`, `live(d, state, LiveSave*, SaveContents*)`, `box`, `badgesNow`, `fightsDoneNow`, `runLog`,
    `runSummary` (= früher `Hub.run`), `runPage`, `types`, `defense/offenseProfile`, `speciesWithTypes`,
    `searchSpecies`, `speciesDetail`, `catchChances(d, input)`, `natureOptions`, `abilityOptions`, `itemOptions`,
    `moveOptions`, `damageMove`, `damage(d, input)`; Verteiler `views::call(d, name, args)` (für Android: eine
    JNI-Funktion für alle Nachschlage-Seiten). Eingaben werden nachsichtig gelesen wie `QVariant::toInt/toBool`
    (Text-Zahlen, Kommazahlen gerundet). Deutsche Zahlen `formatDe` (Tausenderpunkt, Komma, „5 aufwärts“ auf dem
    exakten Binärwert – gleich wie QLocale, an 435 000 Werten geprüft). `pokedex.h`: `foldText` öffentlich.
  - **ADL-Falle:** In `views` gleichnamige Kern-Funktionen (`defenseProfile`, `searchSpecies` …) → Aufrufe innerhalb
    von `views` immer mit `views::` bzw. `nuzlocke::` schreiben (sonst „ambiguous“).
  - Desktop: `PokeHubBridge.cpp` 1065 → ≈ 290 Zeilen, nur noch Abfragen/Zwischenspeichern/Signale + Umwandlung über
    neues `desktop/PokeHubJson.{h,cpp}` (`toVariant`, `toVariantMap/List`, `toJson(QVariant)`; null → `QVariant()`).
    `PokeHubBridge.h` nach außen gleich, QML unverändert.
  - Geprüft: vorübergehender Selbsttest (eigenes Programm, alte Bridge-Logik per `sed` ausgeschnitten, danach
    gelöscht): **483 895 Vergleiche, 0 Abweichungen** (alle Pokémon/Formen, Typen, 6000 Fang- und 26 000 Schadens-
    Zufallseingaben, Live/Boxen/Run in 4 Fortschritten, Original- + ROM-Daten; Gegenprobe erkennt Unterschiede).
    Kern-Tests + `check-types/-catch/-damage/-save.mjs` grün, NDK-clang ok, Fotos Team/Details/Boxen/Run/Rotom wie
    vorher. `nuzlocke_check <daten> view <name> '<args-json>'` für Stichproben.
  - Android: Kern-Kopie gesynct (vor dem Commit nach dem Desktop-Commit **nochmal syncen**, damit die Hinweisdatei
    den Commit nennt), `liveJson` = `views::live` + `game`, Kotlin-Beobachter liest `nick`/`maxHp`/`fromBattle`.
    x86_64-Probe-Build 42 s, im AVD: Team-Zeile in logcat, Run geladen (49 Pokémon).

- **6e ✓ (07.12.2026, frühmorgens; nur Android-Fork, `b136cf92`, gepusht, Nicos AVD-Test bestanden):**
  - **Taste „PokéHub“** als echte melonDS-Taste: `Input.POKEHUB` (-1 = Frontend-Taste), `LayoutComponent.BUTTON_POKEHUB`,
    in `ControllerConfiguration` (→ in „Key mapping“ als letzte Zeile „PokéHub“, Standard: nicht belegt),
    `FrontendInputHandler.onPokeHubPressed`, Namen in `InputSetupScreen`/`InputUtils` (`R.string.input_pokehub` in
    eigener `values/pokehub_strings.xml`), Bild `drawable/button_pokehub.xml` (Vektor im Stil der 72-px-PNGs: graues
    Quadrat #808080, weißer Pokéball – **untere Hälfte gefüllt**, obere als Umriss; andersrum „steht er auf dem Kopf“
    (Nico)), Berührung in `RuntimeLayoutView`. Alle Stellen mit `// PokéHub` markiert.
  - `DefaultLayoutProvider`: Hoch- und Querformat → Leiste mit 5 Knöpfen **neu zentriert** (Zuklappen · Touch · Mikro ·
    Vorspulen · PokéHub); Faltgeräte → rechts angehängt. Standard-Layouts werden nie gespeichert (immer neu gebaut) →
    der Knopf erscheint automatisch; eigene Layouts des Nutzers brauchen ihn per Layout-Editor.
  - Gehaltene Controller-Taste schickt wiederholt „gedrückt“ → `PokeHubController.onButtonPressed` zählt erst nach
    dem Loslassen wieder (Notfall nach 2 s); `EmulatorActivity.frontendInputHandler.onKeyReleased` meldet das Loslassen.
  - **Compose** (`app/src/main/java/me/magnum/melonds/pokehub/ui/`): `PokeHubTheme` (`HubColors`/`HubDims` = Werte aus
    `Theme.qml`, **Material 2** wie der Rest der App – Material 3 ist nur als „adaptive“ eingebunden, `material3.Text`
    usw. gibt es nicht), `PokeHubController` (offen/zu, eigener Seitenstapel statt navigation-compose → bleibt beim
    Schließen erhalten wie das Windows-Fenster, `live`), `PokeHubOverlay` (Vollbild, `AnimatedVisibility`,
    `BackHandler` = eine Seite zurück bzw. zum Spiel, Kopfzeile ‹ Titel ✕, Seiten höchstens 600 dp breit und mittig,
    Platzhalter mit Tipp-Test-Feld), `HomePage` (wie QML: Kopf „PokéHub“ + `data.gameName · data.label`, Hinweis bei
    anderem Spiel, Mein Spiel/Nachschlagen/Rechner, Team-Zeile zeigt die Spitznamen), `HubComponents` (`MenuWindow`,
    `MenuRow`, `IconCircle`, `SectionLabel`, JSON-Helfer `obj/arr/str/int/bool`). Symbole `drawable/pokehub_ic_*.xml`
    = `desktop/icons/*.svg` als Vektoren.
  - Einbau in `EmulatorActivity`: `PokeHubOverlay(pokeHub)` als letztes in `layoutCompose`; **nicht** in
    `activeOverlays` (Spiel läuft, Controller geht ans Spiel, Bildschirm bleibt an). Ein `pointerInput` auf dem
    Hintergrund sorgt dafür, dass keine Berührung zu den Bildschirmtasten darunter durchfällt (ComposeView reicht
    sonst unbehandelte Berührungen weiter). Live-Stand: `LaunchedEffect` pollt `liveRevision()` alle 250 ms, nur
    solange offen; JSON per kotlinx.serialization. Vorläufiger logcat-Beobachter aus 6c entfernt.
  - JNI-Seite: `liveJson` hat zusätzlich `data: { gameName, label }` (Label fest „Originaldaten“ bis 6g).
  - Geprüft im AVD: Knopf in der Leiste (hoch + quer), Öffnen, Team → Platzhalter, Tippen mit Bildschirmtastatur,
    Zurück-Kette Tastatur → Startseite → Spiel, Intro lief währenddessen weiter, „PokéHub“ in der Tastenbelegung.
    x86_64-Probe-Build 24 s – 1¼ min.
  - AVD drehen per Skript: `adb shell wm user-rotation lock 1` (quer) / `free` – `settings put system user_rotation`
    allein reichte beim zweiten Mal nicht.
  - **Offen für 6f (Suchfelder):** `EmulatorActivity.dispatchKeyEvent` gibt jede belegte Taste zuerst ans Spiel – auch
    wenn in PokéHub ein Textfeld den Fokus hat. Bildschirmtastatur ist nicht betroffen (schickt Text, keine Tasten),
    Controller auch nicht; nur eine echte Tastatur mit belegten Buchstaben. Lösung in 6f: Ist PokéHub offen und ein
    Textfeld fokussiert, Tastatur-Ereignisse (nicht Gamepad) nicht an `nativeInputListener` geben.

- **6g3 ✓ (07.12.2026, früh; nur Android-Fork, Kern unverändert, `af442e11`, gepusht, Nicos Test bestanden):** Daten aus dem Spiel wie
  Windows 2g.
  - C++ `PokeHubAndroid`: `onRomLoaded` liest bei Platin `gameDataFromRom` aus `cart->GetROM()` (Lade-Thread, im AVD
    34 ms), gleiche ROM (`romDataFingerprint`) nur einmal; anderes/unlesbares Spiel → ROM-Daten weg.
    `shownDataLocked()` = ROM-Daten, wenn an und vorhanden, sonst Original – benutzt von live/box/run/runLog/view.
    `dataChangedLocked()` (Revision +1, alle Zwischenspeicher leer); Zwischenspeicher werden nur geschrieben, wenn die
    Daten-Revision beim Bauen noch stimmt. `setDataSource(bool)`, `dataRevision()`. Run-Worker bleibt auf Original
    (wie Desktop). `romSummary` = gleicher Text wie Desktop `romData` (bewusst doppelt, ist nur Anzeigetext).
  - `liveJson.data` = { gameName, label „Daten aus dem Spiel“/„Originaldaten“, source, romAvailable, romSummary,
    revision }.
  - Kotlin: `PokeHubNative.dataRevision()`, `setDataSource(context, fromRom)` speichert in SharedPreferences
    `pokehub`/`dataFromRom` (Standard true) und setzt sie beim App-Start nach `setup`. `HubInfo.revision` →
    `rememberView` rechnet bei Datenwechsel neu, `LivePolling` holt bei neuer Daten-Revision alles neu.
    Startseite: Karte „Daten“ (Original | Aus dem Spiel + Text mit Zusammenfassung) nur bei `romAvailable`,
    Umschalter reagiert sofort (lokaler Zustand, Kern folgt).
  - Geprüft im AVD (Random-ROM): Log „ROM-Daten gelesen (CPUD, 34 ms): bei 33 Pokémon die Entwicklungen, bei 490
    Pokémon die Fundorte“ (= Windows), Kopf „Platin · Daten aus dem Spiel“, Staralili-Fundorte ROM: Sonnewik
    Superangel 40 % Lv 30–55 / Original: Route 201/202, See der Wahrheit …; „Trägt (wild)“ — / Kiroyabeere.
    Wahl „Original“ übersteht App-Neustart; danach wieder auf „Aus dem Spiel“ gestellt.
- **6g2 ✓ (07.12.2026, früh; nur Android-Fork, nur Kotlin, `5ec80e5d`, gepusht, Nicos Test bestanden):**
  - `RunPage.kt` 1:1 nach `RunPage.qml` (`controller.run.page`): Kopf (Trainer-Bild 3× über `PixelSprite` 88 dp,
    nächster Kampf, Cap-Kasten, Orden grau/farbig, Bilanz oder Hinweis), „Dein Weg“ ab dem nächsten Kampf
    (`PathStep`: Linie per `drawBehind`, Knoten bzw. Orden-Kreis, Karte nur bei Arenen/„Du bist hier“ sichtbar,
    `CapChip`), Geschafftes einklappbar (Zustand bleibt in der Seite), Friedhof 4 Spalten (`Grave`, Symbol grau).
    `TrainerPortrait`: 48 × 48-Ausschnitt ab (16, 2) aus dem 80 × 80-Hub-Bild in ganzer Vergrößerung
    (`density` gerundet, Pixel 8 = 3×) per `layout`-Modifier. `BadgeImage` (Coil, glatt, `GreyMissing`).
    `MonIcon` aus `TeamPage.kt` jetzt paketweit.
  - `HistoryPage.kt` 1:1 nach `HistoryPage.qml` (`controller.runLog`, neueste oben, `LazyColumn` mit gespeicherter
    Scroll-Lage): „Wichtig | Alles“, Karten (Streifen per `drawBehind`, Sprite/Ei/Orden, Tod rötlich + grau),
    Kleinkram als Zeile.
  - Platzhalter-Seite aus 6e entfernt (alle Seiten gebaut), `HubPage.step` weg.
  - **Vorschau-Haken (nur Dev-App, `FLAG_DEBUGGABLE`):** `files/preview-run.json` überschreibt Felder der Run-Seite wie
    `previewRunPage` am Desktop, `"doneUpTo": N` setzt Kämpfe 0…N-1 geschafft, Rest offen. Ablegen:
    `printf '{"next":1,"doneUpTo":1,"capLevel":14,"hasRun":true}' > …`, `adb push` nach `/data/local/tmp`, `chmod 644`,
    `run-as … cp … files/preview-run.json`; danach **löschen**. Gelesen bei jedem neuen Stand (App öffnen reicht).
  - Geprüft im AVD: Champ-Fall (Geschafft, 8 Orden, Bilanz 49/0/0, 28 eingeklappt → aufgeklappt als blauer Weg),
    früher Fall per Vorschau (Rivale Route 203, Cap 14, „1 von 28“, offene Arenen grau, Startseite „Als Nächstes:
    Rivale Jochen · Level-Cap 14“), Friedhof + Verlauf per Test-Tod und Test-Protokoll (Tod, Orden 8 Volkner,
    Entwicklung, Fang, Level nur bei „Alles“, Start). Danach AVD-Run-Datei, Protokoll und Vorschau wieder entfernt.
  - Build nur Kotlin 12–52 s.
- **6g1 ✓ (07.12.2026, früh; nur Android-Fork, Kern unverändert, `bb52007d`, gepusht, Nicos Test bestanden):**
  - C++ `PokeHubAndroid`: merkt sich zum Live-JSON den entschlüsselten Stand (`g_contents`) und zählt jeden Neubau
    (`g_liveBuild`). Neu: `boxJson(box)` (views::box), `runRevision()`, `runJson()` = `{ summary: views::runSummary,
    page: views::runPage }` (Zwischenspeicher je Live-Neubau + Run-Revision), `runLogJson()` (views::runLog, je
    Run-Revision), `reviveMon(key)`. JNI + Kotlin `PokeHubNative` entsprechend (Texte als UTF-8-Bytes).
  - `PokeHubJNI.cpp` hatte seit 6f1 ein **echtes NUL-Byte** in `'\0'` (Git sah die Datei als binär, Edit-Werkzeug
    verweigerte) → repariert. Solche Bytes nie per `sed` ersetzen (ging zweimal schief), sondern per Perl-Skript aus
    einer Datei mit `chr(92)` für den Backslash.
  - Kotlin: `PokeHubController.run`/`runLog`/`liveCount`, `push(entry)`; `LivePolling` pollt `liveRevision` +
    `runRevision`, holt bei Änderung Live + Run, das Protokoll nur bei neuem Run. `HubSprites`: `iconUrl`, `badgeUrl`,
    `greyFilter` (`GreyFaint` -0,15 / `GreyMissing` -0,4 = MultiEffect), `PixelSprite(url, width, height,
    fallbackUrl, filter)` (Ersatzbild, wenn die Form kein eigenes Symbol hat). `HubData`: `statusColor`, `FaintRed`,
    `DeadRed`, `hpColor(Double)`. `PokemonPage.kt`: `controller.openPokemon(id, form, female)` (Seite mit
    vorbelegtem Zustand). Startseite: Run-Zeile „Als Nächstes: … · Level-Cap N“ wie Windows.
  - `TeamPage.kt` 1:1 nach `TeamPage.qml`: Hinweise ohne Stand, Team | Boxen, Trainer · Orden · Live/Kampf läuft/
    Letzter Stand, Cap-Leiste, Kacheln (Symbol darf links überstehen – Klickfläche ist eine eigene Ebene darunter),
    Boxen 6 × 5 (`rememberBox` lädt bei neuem Live-Stand/anderer Box), Pension. **Schublade** eigene Lösung (kein
    Material-BottomSheet): Ebene „Tippen daneben schließt“ + `AnimatedVisibility` von unten, max. 88 % Höhe,
    `BackHandler` schließt zuerst die Schublade; zeigt immer den neuesten Stand des Pokémon (Schlüssel), sonst den beim
    Antippen. **Tod zurücknehmen: Rückfrage in der Schublade** statt Dialog (ein Dialog wäre ein eigenes Fenster
    über dem Spiel). Eier zeigen das Ei-Symbol.
  - **Runterziehen zum Schließen** (Nico nach seinem 1. Test, „passt alles soweit“): `rememberSheetDrag` =
    `NestedScrollConnection` am Schubladen-Scroll – steht der Inhalt oben, schiebt der restliche Zug die Schublade
    mit (`TeamState.sheetDrag`, `offset`), hoch schiebt sie erst zurück. Loslassen ≥ 120 dp oder Wisch ≥ 900 dp/s →
    zu, sonst federt sie in 160 ms zurück. Im AVD per `input motionevent` geprüft (200 px → zurück, 420 px → zu,
    danach öffnet die nächste Schublade normal). Gilt für alle künftigen Schubladen (gleiches Muster nehmen).
  - Geprüft im AVD (Champ-Stand): Team (6 Kacheln, ♀/♂, KP), Groudon-Schublade (Typ, Item, Wesen, Fähigkeit, EP,
    Attacken mit AP, Fang mit Ball), „Im Pokédex ansehen“ → Groudon-Seite → Zurück, Zurück-Taste schließt Schublade,
    Tippen daneben schließt, Boxen + Pfeile, Box-Pokémon-Schublade, Startseite. **Tot-Fall** per Test-Tod in der
    AVD-Run-Datei: Kachel dunkel/grau, „☠ TOT“, „Gestorben mit Lv 70“, Schublade mit Tot-Hinweis → Rückfrage →
    Zurücknehmen → Log „Tod zurückgenommen“, Kachel wieder normal. Danach Run-Datei + `events.jsonl` im AVD wieder
    auf den alten Stand gesetzt. Nicht geprüft (kein Stand vor der Liga): Cap-Leiste, „Lv ▲“, Run-Zeile mit Kampf.
  - **AVD-Run-Datei testen:** `am force-stop`, Datei per `adb push` nach `/data/local/tmp`, `chmod 644`,
    `run-as <paket> cp … files/runs/…`. Holen nur mit `adb exec-out` – `adb shell cat` macht aus `\n` `\r\n`.
  - Build mit C++ 51 s (x86_64).
- **6f3 ✓ (07.12.2026, nachts; nur Android-Fork, nur Kotlin, `a06b0e9b`, gepusht, Nicos Test bestanden):**
  - `HubControls.kt`: `Toggle` (ganze Zeile tippbar, Schalter 42 × 24), `Stepper` (Knöpfe per `awaitEachGesture`:
    Antippen = Schritt beim Loslassen, Halten = nach 400 ms alle 80 ms; beginnt der Finger zu scrollen, zählt nichts),
    `Picker` (Auswahlliste mit Beschriftung, `DropdownMenu` so breit wie das Feld, Optionen als `SegOption`),
    `HpSlider` (Material-2-`Slider`, KP-Farbe, gesperrt grau), `MoreButton`, `SmallButton`, `FieldLabel`,
    `StepperRow`/`EmptyCell`. `HubData`: `probColor`, `hpColor`; `HubSprites`: `itemSpriteUrl`;
    `HubComponents`: `dbl`; `SearchBox(autoFocus)` (Fokus + Tastatur beim Erscheinen, für „Ändern“);
    `moveCat`/`MoveCat` aus `PokemonPage.kt` jetzt öffentlich.
  - `MonPicker.kt` (nach `MonPicker.qml`, Zustand `MonPickerState` im Seitenzustand): gewählt = Sprite, Name, Typen,
    „Ändern“; sonst Suche + Treffer (Sprite 56 dp wie Pokédex), „Abbrechen“, Form-Auswahl (`showForms`), `subline`.
    **Auch die Fangrate benutzt ihn** (Windows-`CatchPage.qml` hat noch die eigene Suche – Kleinkram, bleibt so).
  - `CatchPage.kt` 1:1 nach `CatchPage.qml` (`catchChances`; Prozent wie JS `toFixed(1)` per `BigDecimal` auf dem
    exakten Binärwert). `DamagePage.kt` 1:1 nach `DamagePage.qml` (`abilityOptions`, `itemOptions`, `natureOptions`,
    `moveOptions`, `damage`; wirksame Fähigkeit berechnet; feste Kurzfassung unten, „Details“ scrollt zur
    Ergebnis-Karte). Overlay: `HubPage.CATCH/DAMAGE` eingehängt.
  - Geprüft im AVD: Fangrate (Rotom: Fangrate 45, Bälle sortiert, Trugschlag sperrt Regler, Status, Level halten
    20 → 40, Besondere Bälle), Schaden (Glurak Lv 50 Feuersturm → Bisaflor: 94,2 – 112,3 %, 1-Treffer-KO 68,8 % –
    gleich wie `nuzlocke_check … view damage`; Wahlglas → 140,6 – 166,5 %; Pinch-Schalter nur bei Großbrand +
    Feuer; Auswahllisten; „Ändern“ öffnet Tastatur, „Abbrechen“; Scrollen auf einem „+“ zählt nicht).
    Build nur Kotlin 17–49 s.
- **6f2 ✓ (07.12.2026, nachts; Android `fe429e40`, gepusht, Nicos Test bestanden):**
  - Seitenstapel: `HubEntry(page, arg)` (Pokémon-Seite: `arg` = Nationaldex-Nr.), `HubEntry.title` (Kopfzeile;
    Pokémon-Seite setzt den Namen), `HubPage.POKEMON`, `controller.open(page, arg)`. `LocalHubController` für
    Bausteine tief in den Seiten. Overlay: Fokus + Bildschirmtastatur weg bei Schließen/Seitenwechsel.
  - `HubInputs.kt`: `Segmented` (`SegOption(value, text)`; `fill` = Breite nach Textlänge; passt die natürliche
    Breite nicht → gleich breite Teile wie QML `squeeze`; Textbreite per `rememberTextMeasurer`) und `SearchBox`
    (`BasicTextField`, Platzhalter fest, ✕ leert, „Suchen“-Taste der Tastatur und Enter → `onAccepted`,
    `hubTextInput` automatisch über `LocalHubController`).
  - `HubSprites.kt`: `spriteUrl(id, female)` wie `Theme.spriteUrl`; `PixelSprite(url, box)` lädt die
    Originalgröße (`Size.ORIGINAL`) und zeichnet im **nächsten ganzzahligen Vielfachen** zur Kastengröße ohne
    Glätten (`FilterQuality.None`), mittig, überstehend abgeschnitten (Liste 56 dp → 2×, Seite 160 dp → 5× auf dem
    Pixel 8). `HubCard`: Untertitel steht jetzt auch unter einem Kicker eng (2 dp, wie QML).
  - `PokedexPage.kt` (Suche im Kern `searchSpecies`, `LazyColumn`, Liste + Suchtext bleiben beim Schließen/
    Zurückkommen erhalten; „N Pokémon“ ohne Suche statt fest 493). `PokemonPage.kt` 1:1 nach `PokemonPage.qml`
    (`speciesDetail`): Steckbrief (♂/♀ bei `hasFemale`, Formen ≤ 3 `Segmented`, mehr `DropdownMenu`), Basiswerte,
    Typ-Wirkung, Fähigkeiten, Entwicklung (gemeinsame Stufen + eingerückte Zweige, Stufe antippen → neue
    Pokémon-Seite), Attacken (Reiter mit Anzahl), Fundorte, Details. **Nur Android:** Attacke antippen klappt die
    Beschreibung auf (`desc` lag schon im JSON; am Handy gibt es kein Darüberfahren).
  - Geprüft im AVD: Liste, Suche „rotom“ → 1 Treffer, „Suchen“-Taste und Hardware-Enter öffnen den ersten Treffer,
    Rotom-Formen (Wasch-Rotom: Werte 520), Evoli-Zweige = Windows-Foto, Flamara antippen → Zurück landet an
    derselben Scroll-Stelle, Hippopotas ♀-Sprite, Fundorte/Details. Build (nur Kotlin) 1¼ min.
  - Kleinkram gesehen: In Fundorten bricht „nachts 5 %“ zwischen Zahl und „%“ um (Kern-Text, normales Leerzeichen;
    Windows genauso) → bei Gelegenheit im Kern geschütztes Leerzeichen.
- **6f1 ✓ (07.12.2026, morgens; Android `564d18c5`, gepusht, Nico OK):**
  - JNI `viewJson(name, args)` → `pokehub::viewJson` → `views::call` mit den Original-Spieldaten (shared_ptr-Kopie
    unter Mutex, kaputtes args-JSON → `{}`, Ausnahme → `{ error }` + Log). Kotlin `PokeHubNative.viewJson`.
  - Compose: `HubData.kt` (`rememberView(name, args)` = `produceState`, rechnet auf `Dispatchers.Default`, alter Wert
    bleibt bis der neue da ist; `LocalHubTypes`, `LocalHubInfo` (gameName/dataLabel aus `live.data`),
    `LocalTypeSheet` = `Types.png` vom Hub über Coils Singleton-ImageLoader (Disk-Cache, `allowHardware(false)`);
    Typfarben, `onColor`, `multColor`/`multText`, `darker`/`lighter` wie Qt). `TypeWidgets.kt` (`TypeIcon` = 144-px-
    Ausschnitt aus der Grafik per `drawImage`, ohne Grafik Kreis in Typfarbe; `TypeChip` mit weißem Ring per
    `drawBehind` außerhalb – belegt keinen Platz; `EffectRow` mit `FlowRow`; `NamePill`). `HubCard` (Verlauf,
    kicker/heading/sub) und `Modifier.dashedBorder` in `HubComponents.kt`. `TypesPage.kt` 1:1 nach `TypesPage.qml`.
  - Seitenzustand: Stapel aus `HubEntry` (Seite + `state(key) { … }` + `scroll`) → Auswahl und Scroll-Lage bleiben
    beim Schließen/Öffnen erhalten, Zurück wirft sie weg (wie Windows).
  - **Tastatur-Fix:** `Modifier.hubTextInput(controller)` an jedes Textfeld → `controller.textInputFocused`;
    `EmulatorActivity.dispatchKeyEvent` gibt dann Tasten, die nicht von Gamepad/Joystick kommen, nicht ans Spiel.
    Geprüft: P (bei Nico auf PokéHub gelegt) tippt im Feld „p“, ohne Feld schaltet es PokéHub.
  - Geprüft: Typen-Seite im AVD = Windows-Foto mit gleicher Auswahl (Wasser → Feuer/Flug: ×2, ×4 Gestein …,
    Glurak/Lavados/Ho-Oh). Build mit C++ 2 min.
  - **Typen ziehen (Nico, nach seinem 6f1-Test):** Plakette **gedrückt halten** und in ein Feld ziehen
    (`detectDragGesturesAfterLongPress` – sofortiges Ziehen würde mit dem Scrollen der Seite kollidieren).
    Plakette hängt am Finger (weißer Ring, ×1,08), Feld darunter leuchtet (Akzent-Rand 3 dp, ×1,04), kurzes
    Vibrieren. `TypesState.dropInto`: 2. Typ ohne Verteidiger rückt nach vorn, derselbe Typ nie zweimal. Loslassen
    nach dem Ziehen zählt nicht als Antippen (Sperre 300 ms), nur Halten ohne Ziehen tut nichts. Nur Android –
    Windows bekommt es nicht (Fokus Handy, 4.1).
  - AVD: Ziehen per Skript mit `adb shell input motionevent DOWN|MOVE|UP x y` (`input swipe` hält nicht vorher).
    Nach `am force-stop` + Start braucht die ROM-Liste ≈ 8 s, bevor ein Tipp aufs Spiel greift.

### App-Symbol (11.12./13.12.2026)

**App-Symbol – seit 13.12.2026 Motiv 7 „Spielkarte“** (Nico: das vorige „sieht aus wie Instagram :D“). DS-Modul
(Ecke oben rechts abgeschrägt, 5 Kontakte, Etikett) mit Hub-Ball im Etikett, **Neon-Linien im Verlauf des Hub-Logos**
#ffd60a → #a5dd7a → #4dd5ff (schräg, (90,90) → (430,420)) mit **Leuchten** (Weichzeichner 9, Deckkraft 0,65) auf
dunklem Blau #25496e → #161b3f (.55) → #433a2a (schräg). Knopf gefüllt mit dunklem Ring #12142e. Maße 1:1 aus der
Entwurfs-Galerie vom 11.12. (Motiv 7), alles oben in `gen-icon.mjs`. Bis 24 px nur Modul + größerer Ball (×1,15
vergrößert, ohne Etikett/Kontakte), 32 px ohne Kontakte, ≤ 48 px dickere Linien.
(Vorher 11.12.–13.12., Release 0.8.1: „4d“ Emulator-Fenster mit Hub-Ball, flach weiß auf GTA-VI-Verlauf – Instagram-Look.)
- Quelle: **`tools/pokehub/gen-icon.mjs`** (Desktop-Fork, README dort) → `node tools/pokehub/gen-icon.mjs --android
  ../melonDS-android`; nur ansehen: `--preview <ordner>` (schreibt nichts ins Repo). Braucht `rsvg-convert` (MSYS2).
- Windows: `src/nuzlocke/desktop/icons/app/` (`pokehub-emu.svg`, `.ico` 16–256 px mit PNG-Einträgen, `app-16/32/48/
  256/384.png`, Ecken rx 92). `res/melon.rc.in` zeigt auf die `.ico` (`// PokéHub`) – **ein zweites .rc mit
  Symbol-Nummer 1 half nicht** (MinGW). **CMake merkt eine geänderte `.ico` nicht** → vor dem Bauen
  `build/src/frontend/qt_sdl/CMakeFiles/melonDS.dir/__/__/__/res/melon.rc.obj` löschen. Fenster/Taskleiste:
  `QApplication::setWindowIcon` in `pokehub::addMenu` (`PokeHub.cpp`), Bilder über `pokehub.qrc`.
  **Startbild** („File->Open ROM… to get started“): `Screen.cpp` Z. 90 `splashLogo` → `:/pokehub/icons/app/app-384.png`,
  Zeile darunter „PokeHub Emu - auf Basis von melonDS“ (`splashText[2]`; Bildschirmschrift `font.h` nur ASCII
  0x10–0x7E). Geprüft per `ExtractAssociatedIcon` (.exe) und `PrintWindow`-Foto (Titelleiste + Startbild).
  Angeheftete Taskleisten-Symbole cached Windows → evtl. lösen und neu anheften.
- Android: `AndroidManifest.xml` `android:icon="@mipmap/pokehub_launcher"`, adaptiv
  `mipmap-anydpi-v26/pokehub_launcher.xml`: Hintergrund `drawable/pokehub_launcher_background.xml` (Vektor, Verlauf
  über die sichtbaren 72 dp), **Vordergrund `mipmap-*/pokehub_launcher_foreground.png`** (108 dp je Dichte – Vektoren
  können kein Leuchten; bis 13.12. Vektor `drawable/…_foreground.xml`, vom Skript gelöscht), einfarbig
  `drawable/pokehub_launcher_monochrome.xml` (ohne Leuchten, dunkler Ring als Loch). Entwurf ×0,1585 + 13,42 → Ecke oben
  links bei r 33,8 dp. Runde `mipmap-*/pokehub_launcher.png` für Android 7. Melone (`ic_launcher*`) liegt unbenutzt.
- Für die Taskleiste: `build\PokeHubEmu.exe` direkt anheften (seit `scripts/deploy-dlls.sh`, Abschnitt 6).

---

## D. Testanleitungen

### Testanleitung S2/W2 Phase 5 (für Nico, Windows, ≈ 15 min)
1. `scripts\start-pokehub-test.cmd` → Platin-Testspiel → „Weiter“ → Strg+P → Team live wie immer (kurz Boxen/Verlauf).
2. Datei → ROM öffnen → `testspiel\w2\W2-Run.nds`. Schon auf dem Titelbild: Team mit 4 Pokémon, „Nico · 1 Orden ·
   <Ort>“, Level-Cap 18 · Mica. Verlauf noch leer (Titelbild zählt nicht).
3. „Weiter“ → ein paar Sekunden → Verlauf „Start: Run begonnen · 4 Pokémon“. Auf eine andere Karte gehen → Ort oben
   ändert sich nach ≈ 1 s.
4. Wildkampf: KP sinken nach jedem Treffer in der Kachel, oben „Kampf läuft“. Ein Pokémon K.O. gehen lassen → „☠ TOT“
   noch im Kampf, Schublade „Gestorben mit Lv … auf Route …“. Pokémon-Center → bleibt tot.
5. Etwas fangen → Verlauf „Gefangen: … in <Ort>“. PC: ein Pokémon in die Box → nach 1–2 s Team/Box neu, kein
   „verschwunden“.
6. Log: „Spielmodul: b2w2“, „Spielstand im RAM gefunden: 0x0220…“, „Wildkampf: … auf <Ort>“ und am Ende „– Ende
   unbekannt“, „Tod: …“. Noch nicht: Run-Seite (Kämpfe, Phase 6), Begegnungen, Duo, Android.

### Testanleitung S2/W2 Phase 4 – Dumps (für Nico, Windows, ≈ 20 min)
Start: `scripts\start-pokehub-test.cmd` → Datei → ROM öffnen → `testspiel\w2\W2-Run.nds`. Dump = PokéHub →
Entwickler → RAM-Dump speichern… → Name → Enter (Stand beim Klick, Spiel läuft weiter). Im Spiel speichern nicht nötig.
1. `w2-titel` – Hauptmenü mit „Weiter“ (noch nicht drücken).
2. `w2-spiel` – „Weiter“, ≈ 10 s stehen bleiben. Ort merken.
3. `w2-route` – auf eine andere Karte gehen (Stadt ↔ Route), mind. 1 min nach Dump 2. Ort merken.
4. `w2-kampf-start` – Wildkampf, sobald das Kampfmenü da ist.
5. `w2-kampf-schaden` – nach einem Treffer gegen dein Pokémon. KP notieren.
6. `w2-kampf-ko` – eigenes Pokémon besiegen lassen, dumpen, wenn das Spiel nach dem nächsten fragt. Welches?
7. `w2-nach-kampf` – Kampf beenden (fliehen/gewinnen), ≈ 5 s warten.
8. `w2-box` – Pokémon-Center-PC: ein Team-Pokémon in die Box, PC verlassen, dumpen. Welches?
9. Trainer (Nico fragte nach → empfohlen, spart später eine zweite Runde): `w2-vor-trainer` (vor dem Ansprechen),
   `w2-trainer-kampf` (im Kampfmenü), `w2-nach-trainer` (nach dem Sieg) – für Story-Marker/Flags und Kampfart
   Trainer ↔ Wild (Begegnungen).
Danach melden: Orte (2, 3), KP (5), K.O.-Pokémon (6), Box-Pokémon (8).

### Testanleitung S2/W2 Phase 3 (für Nico, Windows, ≈ 10 min)
1. `scripts\start-pokehub-test.cmd` → Platin-Testspiel → „Weiter“ → Strg+P → Team, Boxen, Verlauf: alles wie vorher.
2. VS-Code-Terminal im Ordner `C:\dev\pokehub\melonDS`:
   `node tools/pokehub/check-save5.mjs ../testspiel/w2/W2-Run-main.sav` → „4 Pokémon, 220 Felder verglichen –
   0 Abweichungen“. Dann `node tools/pokehub/check-save5.mjs --random 20 ../testspiel/w2/W2-Run-main.sav` →
   „… 0 Abweichungen“ (≈ 10 s).
3. Datei → ROM öffnen → `C:\dev\pokehub\testspiel\w2\W2-Run.nds` (Kopie deines alten Runs) → „Weiter“. Im Spiel
   nachsehen, ob es zu meinem Leser passt: Team Cresselia Lv 15 (64 KP), Pantimos Lv 13, Dragonir Lv 14, Galapaflos
   Lv 11; Trainerpass Nico, ID 52661, 1 Orden, 3:56 Spielzeit, 5876 $, Spielfigur das Mädchen. PokéHub zeigt dabei
   weiter „Nur Platin“ (kommt in Phase 5).
4. Frage: Welchen Namen zeigt das Spiel bei Cresselia? Im Spielstand steht Zeichensalat („퉤遀脙…“), umbenannt ist es
   nicht.

### Testanleitung S2/W2 Phase 2 Teil 2 – Nachtest (für Nico, Windows, ≈ 5 min)
1. `scripts\start-pokehub-test.cmd` → Weiß 2 laden → Strg+P → Fangrate → „victini“ tippen → antippen. Erwartet: Seite
   sauber (Kampf, „Gefangene Arten“, Bälle), FPS bleiben bei 60.
2. Schaden: Angreifer „kleoparda“, Attacke „Schmarotzer“ antippen → Suchfeld leer, Attacke steht da. Verteidiger
   „chaneira“, Item Evolith.
3. PokéHub offen lassen (Schaden-Seite), Platin-Testspiel laden. Erwartet: Angreifer + Attacke wieder Suche,
   Chaneira bleibt mit „Kein Item“. Fangrate: Victini weg → Suche. Pokédex → Victini öffnen geht nur in Weiß 2; ist
   die Seite beim Wechsel offen, springt PokéHub zurück.
4. PokéHub → Entwickler → Log: keine Zeilen mit „QML“ oder „polish“.
5. Rest der Anleitung darunter (Prozentwerte) gilt weiter.

### Testanleitung S2/W2 Phase 2 Teil 2 (für Nico, Windows, ≈ 10 min)
1. `scripts\start-pokehub-test.cmd` → Datei → ROM öffnen → `C:\dev\pokehub\testspiel\w2\Weiss2-DE.nds` → Strg+P.
2. **Fangrate:** oben kein grauer Hinweis mehr. „zorua“ wählen, Level 30, KP 50 %, Status „Schlaf · Eis“.
   Erwartet: neue Auswahl „Gefangene Arten im Pokédex“ (bis 30) → Pokéball **58,6 %**.
3. Auswahl auf „151–300“ → Pokéball **60,5 %** (Kritischer Fang), der Satz darunter ändert sich.
4. „Besondere Bälle und Gras“ aufklappen: 5 Schalter, „Erste Runde“ sagt „Flottball ×5“. Anschalten → Flottball 100 %.
   „Dunkles Gras“ an → Pokéball **46,6 %**. Kein Safariball in der Liste.
5. **Schaden:** oben kein Hinweis. Angreifer „kleoparda“, Attacke „Schmarotzer“, Verteidiger „chaneira“, Item Evolith.
   Erwartet: Stufe heißt „Ang.-Stufe Ziel“, unter „Wesen, IV/EV“ steht „Ziel Ang. IV/EV“, im Ergebnis „Greift mit dem
   Angriff des Ziels an“. Item beim Angreifer → „Juwel zur Attacke“ → Ergebnis „Juwel wirkt nur beim ersten Treffer“.
6. Verteidiger auf „heiteira“ wechseln → Evolith steht nicht mehr in der Item-Liste (entwickelt sich nicht weiter).
7. Wieder das Platin-Testspiel laden → Fangrate/Schaden wie früher (4 Schalter, „Besondere Bälle“, Flottball ×4,
   keine Auswahl „Gefangene Arten“), Team live wie immer.

### Testanleitung S2/W2 Phase 2 Teil 1 (für Nico, Windows, ≈ 10 min)
1. `scripts\start-pokehub-test.cmd` → Datei → ROM öffnen → `C:\dev\pokehub\testspiel\w2\Weiss2-DE.nds` → Strg+P.
2. Startseite oben: „Weiß 2 · Originaldaten“.
3. Pokédex: „649 Pokémon“, unten Victini bis Genesect mit Sprites im Schwarz/Weiß-Stil.
4. „picochilla“ → Seite: Fähigkeiten mit „Wertelink (versteckt)“, Fundorte „in Weiß 2“: Route 4, 5, 9, 16 (Gras /
   Dunkles Gras), unten „Trägt (wild): Maronbeere (50 %)“, Attacken-Reiter Level/TM/Tutor/Ei.
5. „dusselgurr“ → Fundorte Route 20 mit „Frühling … Sommer … Herbst … Winter“. „kyurem“ → Formen als Liste
   (Weißes/Schwarzes Kyurem, andere Werte). „evoli“ → Folipurba „am Moosfelsen (Ewigenwald)“.
6. Typen: 17 Typen, „Drachen“. Fangrate/Schaden: oben grauer Hinweis „Rechnet vorerst nach den Regeln von Platin“.
7. Wieder das Platin-Testspiel laden → Startseite „Platin · Daten aus dem Spiel“, Pokédex „493 Pokémon“ mit
   Platin-Sprites, kein Hinweis bei den Rechnern, Team live wie immer.

### Testanleitung S2/W2 Phase 1 (für Nico, Windows, ≈ 5 min)
1. `C:\dev\pokehub\melonDS\scripts\start-pokehub-test.cmd` (Test-Starter) → Testspiel → „Weiter“ → Strg+P.
2. Team: 6 Kacheln, „Live“. Ein Pokémon in die Box legen → nach 1–2 s neuer Stand. Run, Verlauf, Begegnungen kurz
   öffnen → wie vorher.
3. Datei → ROM öffnen → `C:\dev\pokehub\testspiel\w2\Weiss2-DE.nds`. Erwartet: Spiel läuft, PokéHub-Startseite
   „Geladen ist Weiß 2 …“, Team „Nur Platin“, kein Absturz.
4. Wieder das Testspiel laden → „Weiter“ → Team nach ein paar Sekunden wieder „Live“.
5. PokéHub → Entwickler → Log: „Spielmodul: platinum – suche den Spielstand“, dazwischen „Spiel wird nicht
   unterstützt – keine Suche“.

### Testanleitung 8 (für Nico, Windows, ≈ 15 min – Test-Starter, damit dein echter Run sauber bleibt)
1. `scripts\start-pokehub-test.cmd` → Testspiel → „Weiter“ → Strg+P → Team: oben „Nico · 8 Orden · Route 201“.
   Ein paar Schritte nach rechts bis Sandgemme → nach ≈ 1 s „· Sandgemme“.
2. Startseite → **Begegnungen**: oben Bilanz, „Du bist hier“, darunter alle Orte; viele „vor der App gefangen“
   (aus den Fangorten deiner Box-Pokémon).
3. Zurück auf Route 201 ins hohe Gras, PokéHub-Seite „Begegnungen“ offen lassen. Bei einem Wildkampf erscheint oben
   „Route 201 schon erledigt“ (grau). Fliehen → Route 201 aufklappen: „Danach noch 1 Wildkampf“.
4. Neues Spiel wäre der echte Test (Route 201 als Erstbegegnung: grün „Erstbegegnung Route 201 – zählt“), geht
   aber nur mit der Sicherung (`testspiel\sicherung-56h-champ.sav` danach zurückkopieren).
5. Log (PokéHub → Entwickler → Log): „Wildkampf: … auf Route 201“ beim Start, „… – geflohen“ am Ende.
6. Gesperrte Arten unten aufklappen, ein Symbol anklicken → Grund („Dupe: Groudon“ …).

### Testanleitung 7e2 (für Nico, Windows + Terminal, ≈ 10 min)
1. `scripts\start-pokehub-test.cmd` → Testspiel → „Weiter“ → Strg+P → Duo → „Session erstellen“.
2. Terminal in `melonDS`: `node tools/pokehub/duo-partner.mjs --join CODE --other --sav ../testspiel/sicherung-56h-champ.sav`
3. Im Terminal nacheinander `dead 3`, `shiny 5`, `box 2`.
4. **Offen:** „Kein Paar im Team“ (Rossana + Rossana ✦) mit „Verknüpfen“ / „Anders …“, „Partner nicht im Team“
   (Mamutel), darunter „Zu prüfen“. Bei einem Paar „✓ Passt“ → verschwindet aus der Liste. Dann bei Rossana
   „Verknüpfen“ → Kasten weg, Rossana hat im Team-Reiter die goldene Kette.
5. **Friedhof:** Groudon-Paar → anklicken → „Tod zurücknehmen“ → Rückfrage → „Zurücknehmen“ → beide leben wieder
   (Terminal: „Tod vom Partner zurückgenommen“).
6. **Box:** Raster ansehen, eine Kachel anklicken → „Partner ändern“ → Liste → „Zurück“. „Trennen“ → beide ohne
   Partner, dann „Automatisch“ → wieder verknüpft.
7. **Team:** deine Mamutel-Kachel anklicken → Schublade mit dem Paar + „Im Pokédex ansehen“.
8. Aufräumen: ⋯ → „Session verlassen“, im Terminal `quit`.

### Testanleitung 7e1 (für Nico, Windows + Terminal, ≈ 10 min)
1. Im Explorer `C:\dev\pokehub\melonDS\scripts\start-pokehub-test.cmd` doppelklicken (Test-Starter: eigene Run-/
   Duo-Dateien, deine echten bleiben unberührt) → Testspiel laden → „Weiter“ bis ins Spiel.
2. Strg+P → Startseite: neuer Abschnitt „Soul Link → Duo“ → „Session erstellen“ → Code oben links.
3. Terminal in `C:\dev\pokehub\melonDS`:
   `node tools/pokehub/duo-partner.mjs --join CODE --other --battle --sav ../testspiel/sicherung-56h-champ.sav`
4. Erwartet nach 1–3 s: oben „● Du ● Testpartner“, Team-Reiter: sein Team mit „Kampf läuft“ und sinkenden KP,
   darunter dein Team „Nico (du)“ mit „Live“, an den Kacheln unten links klein der Partner.
5. Terminal `box 2` → deine Mamutel-Kachel bekommt orangen Rand + „Partner nicht im Team“ (auch auf der normalen
   Team-Seite), „Offen“ zeigt eine Zahl.
6. Terminal `dead 3` → dein Groudon stirbt nach 1–3 s mit (Kachel „☠ TOT“, Verlauf „Soul Link“).
7. PokéHub zu (✕), ein paar Schritte spielen → im Terminal kommt weiter „Partner live: …“ mit deinen KP.
8. ⋯ → „Session verlassen“ → Rückfrage → „Verlassen“ → das Code-Feld ist mit dem Code vorbelegt. Terminal `quit`.

### Testanleitung 7d3 (für Nico, AVD + Terminal, ≈ 10 min)
1. AVD: „PokéHub Emu Dev“ steht im Spiel → Pokéball → Duo → „Session erstellen“ → Code.
2. Terminal in `C:\dev\pokehub\melonDS`: `node tools/pokehub/duo-partner.mjs --join CODE --other --sav ../testspiel/sicherung-56h-champ.sav`
3. Oben Code-Zeile + Reiter Team | Box | Friedhof | Offen (bleiben beim Scrollen stehen). Team: beide Teams als
   Kacheln, unten links klein der Partner.
4. Terminal `shiny 4` (Testpartners Bisaflor wird Shiny). Offen → „Kein Paar im Team“ (dein Bisaflor + Bisaflor ✦)
   = eine Sache. „Anders …“ → beim Bisaflor ✦ „Partner wählen“ → dein **Groudon** („behält seinen Partner“) →
   „Festlegen“. Erwartet: Groudon behält Testpartners Groudon; Offen „Nur einer darf ins Team“; deine Groudon-Kachel
   zeigt zwei Partner mit goldener Kette; beim Testpartner Groudon + Bisaflor ✦ „Nur einer erlaubt“.
5. Terminal `box 3` (sein Groudon in die Box) → „Nur einer darf ins Team“ verschwindet.
6. Terminal `dead 4` → nach 1–3 s: dein Groudon stirbt mit, beim Testpartner Groudon auch (Terminal „Soul Link …“).
   Friedhof: zwei Gräber (Route 210, Shiny-Link). Grab antippen → „Tod zurücknehmen“ → Rückfrage nennt alle drei →
   alle leben wieder.
7. Box-Reiter ansehen (Raster, Kachel antippen → Schublade). Zum Schluss ⋯ → „Session verlassen“, Terminal `quit`.

### Testanleitung 7d2 (für Nico, AVD + Terminal, ≈ 10 min)
1. AVD: „PokéHub Emu Dev“ (neu installiert, ohne Session) → Platin → „Weiter“ → Pokéball → Duo → „Session
   erstellen“ → neuer Code.
2. Terminal in `C:\dev\pokehub\melonDS`:
   `node tools/pokehub/duo-partner.mjs --join CODE --other --sav ../testspiel/sicherung-56h-champ.sav`
   (Einen alten Testpartner vorher mit `quit` beenden.)
3. Im Terminal `dead 6` → dein Milotic stirbt nach 1–3 s mit (Team-Seite „☠ Tot · Soul Link“).
4. Duo → **Paare** → Friedhof → Milotic antippen → „Tod zurücknehmen“ → Rückfrage „Dein Milotic und Milotic von
   Testpartner leben dann wieder“ → „Zurücknehmen“. Erwartet: beide leben, Terminal „Tod vom Partner zurückgenommen“.
5. Groudon antippen → ganz unten „Als tot markieren“ (rot) → Rückfrage → bestätigen. Erwartet: dein Groudon tot, im
   Terminal „Soul Link: … stirbt mit“, Paar im Friedhof. Danach dort „Tod zurücknehmen“ → beide leben wieder.
6. Im Terminal `shiny 5`, dann `box 2`. Erwartet in den Duo-**Teams** und auf der normalen **Team-Seite**: Rossana
   mit orangem Rand + Schildchen „Kein Partner“ (bei beiden), dein Mamutel „Partner nicht im Team“.
7. Aufräumen: Terminal `leave`, dann `quit`.

### Testanleitung 7d1 (für Nico, AVD + Terminal, ≈ 10 min)
1. AVD: „PokéHub Emu Dev“ öffnen → Platin → „Weiter“ → Pokéball → Duo. Du bist noch in Session **B9CO23**
   (das O ist ein Buchstabe), „Partner offline“.
2. VS-Code-Terminal im Ordner `C:\dev\pokehub\melonDS`:
   `node tools/pokehub/duo-partner.mjs --join B9CO23 --other --sav ../testspiel/sicherung-56h-champ.sav`
3. Erwartet im AVD nach 1–2 s: „Partner online“, darunter Umschalter **Teams | Paare** und „1 Sache zu klären“
   (Walraisa ist in deinem AVD-Run tot). Antippen → Paare: „Zu klären · Partner tot“ (Walraisa, rot), Team (6),
   Box (41), Ohne Partner (2 × Shadow, getauscht). Links steht immer dein Pokémon, rechts „Testpartner“.
4. Im Terminal nacheinander `dead 1`, `box 2`, `shiny 3`, `release 4` (je Enter). Nach ≈ 3 s: Vulnona „Bei
   Testpartner ist es tot – … deins auch sterben“, Mamutel „Nur einer im Team“, Bisaflor als Shiny ✦ „Partner frei
   wählen“, Rossana (beim Partner freigelassen) → deins „Testpartner hat hier nichts“ (kein Tod).
5. Zurück auf Teams → „6 Sachen zu klären“ → antippen springt zu Paare.
6. Im Terminal `leave`, dann `quit`.

### Testanleitung 7c (für Nico, AVD + Terminal, ≈ 10 min)
1. AVD läuft, „PokéHub Emu Dev“ ist neu installiert und steht im Spiel. Pokéball → Startseite: neuer Abschnitt
   „Soul Link → Duo“ → antippen → „Session erstellen“ → großer Code.
2. VS-Code-Terminal im Ordner `C:\dev\pokehub\melonDS`:
   `node tools/pokehub/duo-partner.mjs --join CODE --sav ../testspiel/sicherung-56h-champ.sav --battle` (CODE ersetzen).
3. Erwartet im AVD nach 1–2 s: „Partner online“, oben das Team „Nico“ mit „Kampf läuft“, Vulnonas KP sinken alle
   2 s, nach dem 6. Treffer voll geheilt. Darunter dein eigenes Team „Nico (du)“ mit „Live“.
4. PokéHub zu (✕), kurz spielen, wieder auf → läuft weiter. „Kopieren“/„Teilen“ ausprobieren (Teilen öffnet das
   Android-Menü – Spiel pausiert dabei, das ist normal).
5. Im Terminal `leave` + Enter → im AVD „Partner offline“, Team „Letzter Stand“. Dann `quit`.
6. Umgekehrt: `node tools/pokehub/duo-partner.mjs --create --sav ../testspiel/Platin-Random-2026-10-27-0054.sav --battle`
   → Code aus dem Terminal. Im AVD unten „Session verlassen“ → Rückfrage → „Verlassen“ → Code ins Feld tippen →
   „Beitreten“ → „Du · Spieler 2“, Partner-KP live.
7. Zum Schluss im AVD „Session verlassen“, im Terminal `quit`.

### Testanleitung 7b (für Nico, ≈ 5 min – App unverändert)
1. `scripts/start-pokehub.cmd`, Testspiel laden, „Weiter“, PokéHub kurz durchklicken → alles wie vorher.
2. Optional, zum Zuschauen: zwei Terminals in VS Code (PowerShell geht auch) im Ordner `C:\dev\pokehub\melonDS`:
   `node tools/pokehub/duo-partner.mjs --create --sav ../testspiel/Platin-Random-2026-10-27-0054.sav` → zeigt CODE,
   im zweiten `node tools/pokehub/duo-partner.mjs --join ABC123 --sav ../testspiel/sicherung-56h-champ.sav --battle`
   (ABC123 durch den Code ersetzen – in PowerShell nie `<…>` tippen, `<` ist dort eine Umleitung).
3. Erwartet: beide „online · Partner online“, im ersten Terminal „Partner live: …“ mit sinkenden KP alle 2 s.
   Beenden mit `leave` + Enter, dann `quit` (oder Strg+C).

### Testanleitung 7a (für Nico, ≈ 2 min – App unverändert, nur prüfen, dass nichts kaputt ist)
1. `scripts/start-pokehub.cmd`, Testspiel laden, „Weiter“.
2. PokéHub öffnen → Team, Boxen, Run, Verlauf kurz durchklicken.
3. Erwartet: alles wie vorher (neu ist nur Kern-Code, den noch keine Seite benutzt).

### Testanleitung 6h (bestanden 07.12., als Vorlage für künftige Releases: Abbruch → Hinweis; echte App aktualisiert sich selbst)
1. „PokéHub Emu Dev“ (0.6.0 mit neuem Updater) öffnen → erwartet Dialog „Update available: 0.6.1“ mit deutschem Text.
2. „Update“ → Download → Android fragt einmal, ob die Dev-App Apps installieren darf → erlauben → „Aktualisieren“
   → die echte App „PokéHub Emu“ wird 0.6.1 (prüfen: `dumpsys package de.nicoczieczor.pokehubemu | grep versionName`).
3. „PokéHub Emu“ öffnen → kein Dialog, Platin läuft, PokéHub geht auf.

### Testanleitung 6g3 (für Nico, AVD, ≈ 5 min)
1. „PokéHub Emu Dev“ ist neu installiert (App ist zu) → Platin → „Weiter“ → Pokéball.
2. Startseite: Kopf „Platin · Daten aus dem Spiel“, darunter Karte **Daten** mit „Original | Aus dem Spiel“ und
   „Anders als im Original: bei 33 Pokémon die Entwicklungen, bei 490 Pokémon die Fundorte.“
3. Pokédex → „staralili“ → ganz runter zu Fundorte: **Sonnewik, Superangel** (deine Random-ROM).
4. Zweimal zurück → „Original“ antippen → Kopf „Originaldaten“ → Pokédex → Staralili → Fundorte **Route 201/202 …**
5. App ganz schließen und neu starten → PokéHub zeigt weiter „Original“ (Wahl wird gemerkt). Zum Schluss wieder
   „Aus dem Spiel“ wählen.
6. Team, Run, Verlauf, Typen, Fangrate, Schaden laufen wie vorher.

### Testanleitung 6g2 (für Nico, AVD, ≈ 5 min)
1. „PokéHub Emu Dev“ ist neu installiert (App ist zu) → Platin → „Weiter“ → Pokéball.
2. **Run** → Kopf „Geschafft – Alle Story-Kämpfe gewonnen“, 8 farbige Orden, Bilanz 49 · 0 · 0.
3. „✓ 28 Kämpfe geschafft · anzeigen“ → Weg mit blauer Linie, Orden farbig, Trainer grau. „zuklappen“ klappt zu.
   PokéHub zu und wieder auf → Run steht noch so da.
4. Friedhof: „Noch niemand gestorben.“
5. Zurück → **Verlauf** → nur „Start: Run begonnen · 49 Pokémon übernommen“ (dein AVD-Run hat noch nichts erlebt).
   „Alles“ umschalten geht.
6. Optional live: ein Pokémon fangen oder K.O. gehen lassen → Verlauf zeigt eine Karte, bei K.O. auch der Friedhof.
   (Den frühen Spielstand mit „Du bist hier“, Tod, Orden, Entwicklung hab ich per Testdaten geprüft – Bilder im Chat.)

### Testanleitung 6g1 (für Nico, AVD, ≈ 10 min)
1. „PokéHub Emu Dev“ ist neu installiert (App ist zu) → öffnen → Platin → „Weiter“ bis ins Spiel → Pokéball.
2. Startseite: Team zeigt deine 6 Namen. Run: „Kämpfe, Level-Cap und Friedhof.“ (Champ-Titel → kein nächster Kampf).
3. **Team** → 2 × 3 Kacheln mit Symbol, Name, ♀/♂, Lv, KP-Balken, oben „Nico · 8 Orden · Live“.
4. Groudon antippen → Schublade von unten: Bild, Typ, KP, Item/Wesen/Fähigkeit/EP, Attacken, Fang (Superball, Route 210).
   Zurück-Taste → nur die Schublade geht zu. Nochmal öffnen, daneben tippen → geht auch zu.
4b. (Nachtrag) Schublade mit der Maus nach unten ziehen: folgt dem Zeiger; kurz ziehen → federt zurück, weit ziehen
   oder schnell wischen → geht zu.
5. Schublade → „Im Pokédex ansehen“ → Groudon-Seite → Zurück → wieder Team.
6. **Boxen** → Box 1 mit Symbolen, ‹ › blättert, ein Pokémon antippen → Schublade.
7. Live: Im Spiel ein Pokémon tauschen oder in die Box legen (Menü/PC), PokéHub öffnen → nach 1–2 s neuer Stand.
8. Optional K.O.: Ein Pokémon im Kampf besiegen lassen → Kachel dunkel, „☠ TOT“, unten „Gestorben mit Lv …“.
   Antippen → „Zurücknehmen“ → Rückfrage → „Zurücknehmen“ → nach 1–2 s wieder normal. (Ich hab das im AVD mit einem
   Test-Tod schon durchgespielt.)
9. Spiel läuft beim Öffnen/Blättern weiter, Ton stockt nicht.

### Testanleitung 6f3 (für Nico, AVD, ≈ 10 min)
1. „PokéHub Emu Dev“ ist neu installiert → Platin starten → Pokéball → **Fangrate**.
2. „rotom“ suchen, Rotom antippen. Erwartet: Rotom mit „#479 · Fangrate 45“, darunter Kampf und alle Bälle nach
   Chance sortiert (Meisterball oben).
3. KP-Regler ziehen → Prozent und Farbe ändern sich, Bälle rechnen mit. Trugschlag an → „1 KP“, Regler grau.
   Status umschalten, Level-„+“ gedrückt halten → zählt schnell hoch. „Besondere Bälle“ klappt 4 Schalter auf.
4. Zurück → **Schaden**. Angreifer Glurak, Attacke Feuersturm, Verteidiger Bisaflor (alles Level 50).
   Erwartet: unten fest „94,2 – 112,3 % · 1-Treffer-KO · 68,8 % Chance …“, „Details“ springt zur Ergebnis-Karte.
5. Item beim Glurak auf Wahlglas → 140,6 – 166,5 %. Fähigkeit/Wesen/IV/EV (unter „Wesen, IV/EV, Initiative“)
   ändern → Ergebnis rechnet mit. Mit Windows vergleichen, wenn du magst (gleiche Eingaben = gleiche Zahlen).
6. „Ändern“ beim Angreifer → Tastatur geht auf; „Abbrechen“ → wieder Glurak.
7. PokéHub zu und wieder auf → alles steht noch da. Zurück zur Startseite und wieder rein → leer (wie Windows).

### Testanleitung 6f2 (für Nico, AVD, ≈ 10 min)
1. „PokéHub Emu Dev“ ist neu installiert → Platin starten → Pokéball → **Pokédex**.
2. Erwartet: Suchfeld, „493 Pokémon“, Liste mit Sprite, Nummer, Name, Typ-Symbolen. Sprites laden beim ersten Mal
   kurz aus dem Netz. Schnell durchscrollen → flüssig.
3. Ins Suchfeld tippen, „rotom“ schreiben → 1 Treffer. „Suchen“ (Lupe auf der Tastatur) oder Enter → Rotom-Seite.
4. Formen-Auswahl unter den Typen → Wasch-Rotom → Bild und Basiswerte ändern sich (Gesamt 520).
5. Runterscrollen: Typ-Wirkung, Fähigkeiten, Entwicklung, Attacken (Reiter Level/TM/Tutor/Ei umschalten, eine
   Attacke antippen → Beschreibung klappt auf), Fundorte, Details. Mit Windows vergleichen, wenn du magst.
6. Zurück → Pokédex, Suche steht noch da. „evoli“ suchen → Entwicklung: Evoli oben, darunter 7 Zweige.
   Flamara antippen → Flamara-Seite. Zurück → wieder Evoli an derselben Stelle.
7. Hippopotas öffnen → oben rechts ♂/♀ → ♀ zeigt das Weibchen (dunkler).
8. PokéHub mit ✕ zu, wieder auf → gleiche Seite. Tastatur (PC) im Suchfeld: Tasten gehen ins Feld, nicht ins Spiel.

### Testanleitung 6f1 (für Nico, AVD, ≈ 5 min)
1. „PokéHub Emu Dev“ ist neu installiert → Platin starten → Pokéball → **Typen**.
2. Erwartet: drei Felder (Angriff → Verteidiger, 2. Typ), darunter alle 17 Typen mit Symbol. Symbole laden beim
   ersten Mal kurz aus dem Netz.
3. Feuer und Flug antippen (füllen Verteidiger und 2. Typ), dann Feld „Angriff“ antippen, Wasser antippen.
   Erwartet: „×2 Sehr effektiv“, darunter „Feuer / Flug verteidigt“ (×4 Gestein …), „Wasser-Attacken“ und
   „Pokémon mit Feuer / Flug: Glurak, Lavados, Ho-Oh“ – gleich wie unter Windows.
4. ✕ an einem Feld leert es, „Leeren“ leert alles, ein ausgewählter Typ nochmal angetippt wird abgewählt.
5. Etwas auswählen, PokéHub zu (✕ oder P), wieder auf → Auswahl ist noch da. Zurück zur Startseite und wieder
   in Typen → leer (wie Windows).
6. Tastatur: Team → Platzhalter-Feld antippen → **P** tippen → erscheint als „p“, PokéHub bleibt offen. Auf der
   Startseite schaltet P weiter PokéHub.
7. (Nachtrag Ziehen) Einen Typ gedrückt halten, bis es vibriert, und in ein Feld ziehen → Feld leuchtet beim
   Drüberziehen, nach dem Loslassen steht der Typ drin. In „2. Typ“ ziehen, solange Verteidiger leer ist → landet
   im Verteidiger. Daneben loslassen → nichts passiert. Scrollen auf den Plaketten geht weiter.

### Testanleitung 6e (für Nico, AVD, ≈ 10 min)
1. AVD „Pixel 8“ läuft, „PokéHub Emu Dev“ ist schon installiert. App öffnen → Platin → bis ins Spiel („Weiter“).
2. In der Leiste unter dem DS-Bild ist rechts neben Vorspulen ein **Pokéball** → antippen.
3. Erwartet: PokéHub füllt den Bildschirm, oben „PokéHub – Platin · Originaldaten“, bei Team stehen deine Pokémon.
   **Ton läuft weiter**, kein Ruckeln beim Öffnen.
4. Team antippen → Platzhalter „kommt in Schritt 6g“. Ins Feld tippen und etwas schreiben (PC-Tastatur geht auch).
   Erwartet: Text erscheint, im Spiel passiert nichts.
5. Zurück (Pfeil oben links oder Esc/Zurück des AVD) → Startseite → nochmal Zurück → wieder im Spiel. Das ✕ oben
   rechts geht immer direkt zum Spiel.
6. PokéHub nochmal öffnen → ist wieder auf der Seite, wo du warst? (Startseite, wenn du zurückgegangen bist.)
7. Optional Controller-Taste: Pause-Menü → Settings → Input → Key mapping → ganz unten „PokéHub“ → eine
   PC-Taste drücken (z. B. P). Im Spiel P drücken → PokéHub auf/zu; P gedrückt halten → kein Flackern.
8. Optional Querformat: AVD drehen → Pokéball oben in der Leiste, Seite mittig.

### Testanleitung 6c (für Nico)
1. AVD „Pixel 8“ läuft (Device Manager). Ich habe die neue Debug-App schon installiert („PokéHub Emu Dev“).
2. App öffnen → Platin antippen → bis „Weiter“ durchdrücken, ins Spiel.
3. Ein paar Minuten spielen: Läuft es wie vorher (Ton, Bildrate, keine Hänger beim Laden)?
4. Optional: Pokémon tauschen/in die Box legen, Kampf → ich lese logcat (`scripts/avd.sh log`) und sage, was ankam.
5. Erwartet: Spiel unverändert; logcat zeigt Team-Änderungen nach 1–2 s.

### Testanleitung 6d (für Nico, Windows, ≈ 5 min)
1. `scripts/start-pokehub.cmd`, Testspiel laden, „Weiter“.
2. PokéHub öffnen und durchklicken: Team (Kachel → Details), Boxen (blättern), Verlauf, Run, Pokédex → Rotom
   (Formen umschalten), Typen, Fangrate, Schaden (Pokémon + Attacke wählen, Werte ändern).
3. Erwartet: alles sieht aus und rechnet wie vorher, keine leeren Stellen.

### Testanleitungen Platin Phase 5 / 5b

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

---

## E. Forschungsnotizen (alter Abschnitt 14)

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
- 13.12.2026, Nicos Test S2/W2 Phase 1 (Testspiel, Stadt, unten Pokétch „Team“): ≈ 25 s lang bei fast jedem Lesen
  „Inhalt geändert: Team-Platz 2“ (Mamutel), dazwischen „Kampfwerte unplausibel (Lv 57, KP 200/200)“ = Level und KP
  schon entschlüsselt, Werte dahinter noch nicht. Das Spiel ver-/entschlüsselt die Kampfwerte (100 Byte, Startwert PID)
  **Wort für Wort**; endet `RunFrame()` mittendrin, ist der Anfang offen, der Rest verschlüsselt (bzw. umgekehrt beim
  Verlassen: Flags schon 0, Box-Teil noch offen, Kampfwerte vorn schon wieder verschlüsselt). Ab ≥ 10 Wörtern sind
  Status/Level/KP/Werte (bis 0x9B) richtig und glaubhaft, Brief/Sticker (0x9C–0xEB) aber Zufall → jeder Lesevorgang
  „anders“, nie „zweimal gleich“. Liest das Spiel ein Pokémon ständig (Pokétch-Team, Team-Menü), passiert das oft.
  Lösung: Brief/Sticker im Locator immer leer (PokéHub braucht sie nicht).
- 14.12.2026, **S2/W2-Dumps** von Nico (W2-Run, DE-Random `IRDD`, gespeichert 3:56:23 in Vapydro City, Nico mit
  Vorspulen): `w2-titel` (Hauptmenü), `w2-spiel` (Vapydro City), `w2-route` (Route 20), `w2-kampf-start` (Angel-/
  Wasser-Wildkampf gegen Lampi Lv 3, Cresselia 64/64), `w2-kampf-schaden` (63/64), `w2-kampf-ko` (Pantimos K.O.,
  Auswahl „Nächstes Pokémon“), `w2-nach-kampf` (geflohen, Route 20), `w2-box` (Galapaflos am PC Vapydro in Box 1).
  Werkzeug `scan5` (Team-Strukturen, Fußzeilen, Decomp-Strukturen) + Node-Suchen im Scratchpad. Ergebnis komplett in
  8.5 „RAM“. Kurz: ein Live-Spielstand über die SaveData-Struktur (kein Kopien-Raten), Spielzeit/Zone nur in GameData
  (Spielzeit gefunden als einzige Stelle, die über alle Dumps steigt: 3:57:23 → 4:16:20, schneller als Echtzeit
  wegen Vorspulen), Live-KP im Kampf in den BattleMons. Trainer-Dumps (`w2-vor-trainer`, `w2-trainer-kampf`,
  `w2-nach-trainer`) macht Nico später – für Story-Marker (EventWork-Diff, Block 45 bei 0x1FF00) und Kampfart Trainer.

---

## F. Erledigte Pläne und überholte Notizen

### Nachspiel Platin (aus 8.4, gestrichen 06.12.2026)

**Nachspiel (Hub `bosses.json` `post`, 11 Kämpfe) – recherchiert 06.12.2026, NICHT gebaut: Nico hat das Nachspiel
gestrichen (06.12.2026, „vielleicht sollte man das Nachspiel weglassen“). Nur als Notiz, falls es doch kommt.**
(pret-Skripte, Sparse-Checkout jetzt mit `/res/field/maps/*/scripts.s`). `StartTrainerBattle`/`StartTagBattle` setzen
**kein** Trainer-Flag (wie Story):

| Kampf | Marker | Art |
|---|---|---|
| Volkner + Flint, Kampfareal (ein Tag-Kampf mit dem Rivalen) | `VAR_FIGHT_AREA_STATE` (0x4081) ≥ 2 (vor dem Kampf 1) | dauerhaft |
| Mars + Jupiter, Kahlberg (hintereinander, Niederlage → beide neu) | `VAR_STARK_MOUNTAIN_ROOM_1_STATE` (0x40AD) ≥ 1 (einzige Schreibstelle) | dauerhaft |
| Rivale Überlebensareal, Team 1 | `FLAG_DAILY_DEFEATED_SURVIVAL_AREA_RIVAL` (2738) – **Tages-Flag** | App merkt sich den 1. Sieg |
| Top-Vier-/Champ-Revanche | dieselben `FLAG_DEFEATED_AARON…CYNTHIA` (176–180); Revanche-Teams, sobald `FLAG_ARRESTED_CHARON_STARK_MOUNTAIN` (214) | Flag war 0 → jetzt 1 (nach Charon) |
| Rivale Überlebensareal, Team 2 | gleiches Tages-Flag, Team 2 erst ab **20 Liga-Siegen** (`GetLeagueVictories`, Ort im Spielstand unbekannt) | **von Hand** (Nico) |

- Nico (06.12.2026): wiederholbare Kämpfe merkt sich die App beim ersten Sieg, Rivale Team 2 hakt er selbst ab.
- Level-Caps fürs Nachspiel hat der Hub für Platin nicht → Cap = höchstes Gegner-Level des nächsten Nachspiel-Kampfs.
- Testspiel/`vor-trainer.bin`: Nachspiel nicht angefangen (alle Marker 0, Charon nicht verhaftet).


### 10.1 überholte Varianten A/B (07.12.2026, ersetzt durch „GILT“)

- **(Alt, überholt) Verzweigte Familien – noch unsicher (Nico, 07.12.2026, klärt mit dem Freund):** Nico erinnert sich inzwischen
  eher an **Variante B**: Den **Stamm darf man immer nehmen, solange es noch eine unbenutzte Entwicklung gibt** – für
  alle verzweigten Familien, nicht nur Evoli. Beispiel: Galagladi benutzt → Trasla darf man trotzdem fangen und zu
  Guardevoir entwickeln; Evoli erlaubt, solange man zu einer unbenutzten Evoli-Entwicklung entwickelt. Dann würde ein
  gefangenes Evoli ein zweites Evoli **nicht** sperren. Variante A = die Punkte direkt darunter (Stand vorher).
  Beim Bauen: Regel als Einstellung anlegen oder vorher fragen. Offen auch in B: Was sperrt eine **verpasste**
  Erstbegegnung eines Stamms (z. B. Trasla geflohen)?
- **Ausnahmen (Variante A):**
  - **Evoli-Reihe** zählt nicht als eine Familie („uncool, 1× Evoli tot = 8 Pokémon weg“): Jede Evoli-Entwicklung
    sperrt nur sich selbst. Gefangenes Flamara sperrt Flamara; ein Evoli darf man danach fangen und zu allen anderen
    entwickeln, nur nicht zu Flamara. Ein gefangenes Evoli sperrt ein zweites Evoli.
  - **Geschlechtsgebundene Entwicklungszweige** sind getrennt: Frosdedje nicht gefangen → Firnontor und Schneppke
    weiter erlaubt. Genauso Burmy → Burmadame ♀ / Moterpel ♂, Kirlia → Galagladi ♂, Wadribie → Honweisel ♀.

### (Erledigt) Plan Phase 6c – Kern in die Android-App (Plan `C:\Users\Cziec\.claude\plans\temporal-shimmying-piglet.md`)
- **Desktop-Fork:** `scripts/sync-core-android.sh` kopiert `src/nuzlocke/{CMakeLists.txt,core,data,third_party}` nach
  `melonDS-android/app/src/main/cpp/nuzlocke/` + Hinweisdatei „Kopie – nicht hier bearbeiten, Stand <Commit>“.
  In `src/nuzlocke/CMakeLists.txt` `nuzlocke_check` mit `if(NOT ANDROID)` umschließen (einzige Desktop-Änderung).
- **Android:** `app/CMakeLists.txt` → Kern-Ordner einbinden, `nuzlocke_core` an `melonDS-android-frontend` linken; neu
  `app/src/main/cpp/pokehub/PokeHubAndroid.cpp` (Session je `MelonInstance`, Log → logcat + `filesDir/pokehub.log`,
  Runs in `filesDir/runs`, keine Diagnose-Dumps) und `PokeHubJNI.cpp`. Hook in `MelonInstance::runFrame()` nach
  `nds->RunFrame()` (Z. 359, `// PokéHub`).
- `pt-original.json` als Asset (Gradle `assets.srcDir`), Kotlin `me.magnum.melonds.pokehub.PokeHubNative`
  (`init(daten, filesDir)`, `liveRevision()`, `liveJson()` …). Spiel-/ROM-Erkennung wie Desktop über die Cart-ROM.
- Vorher prüfen: wie `MelonInstance` an `nds`/`MainRAM` kommt, ob der Kern mit dem NDK (clang, C++17) unverändert baut,
  wie `filesDir` nach C++ kommt. Probe-Builds nur für x86_64 (AVD), sonst dauern sie dreimal so lang.
- **Geprüft (06.12.2026, neue Session):** `MelonInstance` hat `NDS* nds` (Member, `nds->MainRAM/MainRAMMask` wie Desktop).
  Jeder Emulator-Start legt eine **neue** `MelonInstance` an (`MelonDSAndroid::setup`, `MelonDS.cpp` Z. 61), `instanceId`
  ist immer 0 → Session **statisch je ID** wie Desktop (lebt so lange wie die App, Kotlin darf jederzeit fragen).
  `filesDir` kommt schon nach C++ (`EmulatorConfiguration.internalDirectory` → `MelonDSAndroid::internalFilesDir`), aber
  erst beim Emulator-Start → PokéHub bekommt `filesDir` lieber direkt per eigenem `init`. Lib wird in
  `MelonDSApplication` (companion `init`) geladen, JNI-Namen `Java_me_magnum_melonds_…`. Kern nutzt `std::filesystem`
  (`run_state.cpp`) – nutzt melonDS Android auch schon. Gradle setzt `-std=c++17` für die App; `app/src/main/assets`
  gibt es noch nicht. Spielcode wie Desktop: `nds->NDSCartSlot.GetCart()->GetHeader().GameCode`.
- Fertig, wenn: logcat zeigt „Modul aktiv“, gefundene Spielstand-Kopie und Team-Namen; Spiel läuft wie vorher.

### Mehrere Spiele – Schätzung und Planung S2/W2 (07./11.12.2026)

- **Aufwand S/W + S2/W2 geschätzt (07.12.2026, auf Nicos Frage):** ≈ 9–12 Schritte (etwa so viel wie Phase 3–5 für
  Platin), S2/W2 danach ≈ +2–3. Hub hat schon: Level-Caps `schwarz-weiss`/`schwarz2-weiss2` (`Duo/level-caps.js`),
  Karten/Fundorte `Karte/unova.json`/`unova-b2w2.json`, Schaden nach Generation (`DamageCalc/mechanics.js`, Gen 5 im
  Decomp bestätigt). ~~Fangrate mit Gen-5-Teilen~~ → **Hub-Fangrate Gen 5 ist nur vereinfacht** (`Catchrate/main.js`
  `computeProb`: P = a ÷ 255, ohne Wackler/Kritischen Fang, Nestball bis Lv 30) – die App rechnet nach dem Decomp
  (15.12.2026, S2/W2 Phase 2 Teil 2). Fehlt im Hub: Gen-5-Spielstand-Parser (SaveViewer nur
  Platin + ORAS) → Referenz PKHeX (`PK5`, `SAV5BW`, `SAV5B2W2`); Story-Kämpfe für Einall (`Bosse/` nur Pt, ORAS, RB,
  Gelb); ~~keine vollständige Decomp~~ → **doch: `fuddlesworth/pokebw2`** (13.12.2026 gefunden, Decomp von S2/W2 mit
  `generated/vars.txt`, `flags.txt`, Trainern, Skripten) → Story-Marker wie bei Platin vermutlich möglich. Reihenfolge: zuerst Kern
  modular machen (auch für HG/SS), dann Daten-Generator, PK5 + Spielstand, RAM-Forschung (Dumps von Nico), Locator,
  Run-Seite, ROM-Daten (Random-ROM), Rechner-Unterschiede. Oberflächen (Android/Windows) brauchen nichts Neues.
  HG/SS zum Vergleich ≈ 4–6 Schritte (gleiches PK4).
- **S2/W2 geplant (Nico, 11.12.2026): ab nächster Woche.** ~~Nico und Freund spielen S2/W2 schon (Run vor der 2. Arena)~~
  → **richtiggestellt 13.12.2026:** Der S2/W2-Run (`main.sav`, Juni 2025) ist abgebrochen; **aktiv ist gerade ORAS**,
  S2/W2 kommt **wahrscheinlich danach** als neuer Run. Gespielt wird S2/W2 dann
  beide mit melonDS (Freund Android). Nico hat ROM, Spielstand und kann Dumps machen. Plan: erst **abgespeckte
  Version** (≈ 7–8 Schritte: Kern modular, Daten, PK5 + Spielstand, RAM-Forschung + Locator, Run mit Caps über Orden,
  ROM-Daten), Begegnungen + genaue Story-Marker danach. Erst Windows testen, dann Kern-Sync + Release für Android
  (≈ 1 Schritt). Vorher: frühen Spielstand als Fixture kopieren (fehlte bei Platin). Tipp an beide: schon jetzt in
  PokéHub Emu spielen, im Spiel speichern (keine Savestates aus anderem melonDS mitnehmen). ~~Kein Gen-5-Decomp~~
  (pokebw2, s. o.) → Story-Kämpfe anfangs über Orden, Marker später aus pokebw2. Bereits mitten im Run: Grundstand + Tote von Hand; verpasste Erstbegegnungen
  von vor der App müssten nachgetragen werden (beim Bauen klären).

---

## G. CLAUDE.md vor dem Aufräumen (15.12.2026, ganze Datei wörtlich)

> Nico: „möchtest du vorher nicht noch deine .md etwas aufräumen“ (vor ORAS). Was noch gilt, steht kompakt in der
> neuen CLAUDE.md. Überschriften hier zwei Ebenen tiefer; Abschnittsnummern (8.4, 15 …) meinen diese alte Fassung.

### CLAUDE.md – PokéHub Emu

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

#### 1. Kurzfassung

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

#### 2. Über Nico – so arbeitest du mit ihm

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

#### 3. Features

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

#### 4. Architektur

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

##### 4.1 Seiten im Emulator – Entscheidung 02.12.2026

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

#### 5. Repos, Ordner, Git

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

#### 6. Setup & Build – Windows (Desktop-Fork)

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

#### 7. Setup & Build – Android (ab Phase 6)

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

#### 8. Platin-Fachwissen

##### 8.1 Pokémon-Datenstruktur (PK4)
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

##### 8.2 Spielstand (.sav, 512 KB)
- melonDS-`.sav` = rohe 0x80000 Byte. Zwei Partitionen à **0x40000**; das Spiel schreibt abwechselnd.
- **General-Block** ab Partitionsanfang, Größe **0xCF2C**. **Storage-Block** (PC) ab **0xCF2C**, Größe **0x121E4**.
- Footer (0x14 Byte am Blockende): Spar-Zähler (u32 @ Ende−0x14 und −0x10), Größe (u32 @ −0xC), Magic `0x20060623` (@ −0x8),
  CRC16 (u16 @ −0x2) über den Block ohne Footer. Neuerer Block per Zähler; ist er kaputt, den älteren nehmen (`pickBlock()` in `pt-save.js`).
- General-Block: Trainer `0x68`, **Team-Anzahl `0x9C`, Team `0xA0`** (6 × 236), Pokédex `0x1328`, Pension `0x1654`, Rivale `0x27E8`.
- Storage-Block: 4 Byte Kopf, dann **18 Boxen × 30 Plätze × 136 Byte**, danach Boxnamen (18 × 40 Byte) und Hintergründe.

##### 8.3 RAM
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

##### 8.4 Flags & Variablen (Story-Fortschritt) – gefunden 06.12.2026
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

##### 8.5 Schwarz 2 / Weiß 2 (Gen 5) – Spielstand und PK5 (S2/W2 Phase 3, 14.12.2026)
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

#### 9. Erkennungslogik (tracker)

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

#### 10. Soul Link & Sync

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

##### 10.1 Begegnungen & gesperrte Familien – Regeln von Nico und Freund (07.12.2026)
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

#### 11. Zaubertricks (Werkzeuge & Vorgehen)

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

#### 12. Stolperfallen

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

#### 13. Pokémon Hub als Referenz (`NicoCzieczor/Pokemon-Hub`, lokal `C:\Users\Cziec\Dateien\PokemonHub-PWA`)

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

#### 14. Roadmap mit Abnahme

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

#### 15. Aktueller Stand (am Ende jeder Session aktualisieren)

##### Kurz (Übergabe für die nächste Session)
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

##### Was es gibt (Überblick – Details je Phase: Archiv C)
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

##### Bausteine & Regeln für neue Seiten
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

##### Werkzeuge & Abläufe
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

##### Gestaltungsregeln (Nico, gelten für alle Seiten)
- Handy-Vorschau zuerst (Hochformat, große Tippflächen); **Hub-CSS als Vorlage**, nicht frei erfinden. Nicht überladen.
- **Nichts halbtransparent** – Flächen deckend; Mischungen nur über `Theme.tint(base, farbe, anteil)`, kein `Qt.rgba(…, 0.x)`.
- Typ-Plaketten in **voller Typfarbe** mit Symbol (`TypeChip`), Auswahl = weißer Ring. Typfarben = Kreisfarbe der Symbole in Hub
  `Types.png` (zur Laufzeit geladen, nicht im Repo). Gift = [2,3] Totenkopf, Psycho = [3,2] Spirale.
- Sprites ohne Kreis/Schein/Plattform – nur das Bild. Formen: ≤ 3 → `Segmented`, mehr → Auswahlliste; ♂/♀ oben rechts.
- Umschalter `Segmented`, **zentriert**. Lange Texte immer umbrechen (`wrapMode`), nie abschneiden.
- Texte nie fest „Platin“/„Originaldaten“ → `Hub.gameName`, `Hub.dataLabel`.
- Sprite-Adressen immer mit der App-Logik (`Theme.spriteUrl`) prüfen, nicht nur die Dateien (Stand: 157 Adressen ok).

##### QML-Fallen (alle schon einmal passiert)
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

##### Erkenntnisse zur Umgebung
- Windows-Build ist portabel (`melonDS.toml` neben der `.exe` in `build/`) → Nicos normales melonDS bleibt unberührt.
- Nico spielt mit **Controller**; Tastatur ist komplett unbelegt. Controller-Eingaben gehen ans Spiel, auch wenn PokéHub den Fokus hat.
- Nico nutzt den **Software-Renderer** (`UseGL = false`) → der UI-Thread zeichnet das Spielbild mit, QML-Seiten schlank halten.
- Eigenes Fenster statt eingebettet, weil melonDS' OpenGL-Bild ein natives Fenster ist (Qt Quick daneben würde die Komposition umstellen).

##### Mehrere Spiele (Nicos Wunsch, später)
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

##### Offene Entscheidungen (Nico fragen, wenn sie relevant werden)
- Fork evtl. umbenennen (z. B. `PokeHub-Emu`) – dann `git remote set-url origin …`.
- ~~Duo-Format kompatibel zum Web-Hub oder eigenes?~~ → eigenes, Duo-Seite in beiden Apps (Nico, 07.12.2026, Abschnitt 10).

**Kleinkram, falls Zeit:** Datenquelle-Wahl speichern; Fangrate-Seite auf `MonPicker` umstellen (Android erledigt in
6f3, Windows nicht nötig – Fokus Handy). ~~Gegner-Level der Kämpfe aus der ROM~~ – nicht nötig (Nico, 11.12.2026:
Option „Trainer-Level ändern“ im Randomizer nie benutzt). Falls doch mal: Hub `Bosse/rando.js` liest `trpoke.narc`.

##### Geklärt
- ROM-Sprache **Deutsch**; sie spielen **randomisiert** (→ Basiswerte/Learnsets nie zur Plausibilität, siehe 2).
- Seiten: QML + Material, eigenes Fenster, mobil zuerst; Daten Original + ROM mit Schalter (2g).
- **K.O. = sofort tot** (Nico, 03.12.2026), aber **von Hand zurücknehmbar** (z. B. wenn ein K.O. nicht zählen soll).
- **Regeln:** nur Gentlemen's Agreement zwischen Nico und Freund → die App **erzwingt keine Klauseln** (Dupes, Shiny,
  Geschenke …), sie zeichnet nur auf und zeigt an. Entscheidungen treffen die Spieler. Ihre Begegnungs-/Dupes-Regeln
  samt Ausnahmen (Evoli, Geschlechtszweige) stehen in **10.1**.

##### Bekannte Probleme / Grenzen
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
