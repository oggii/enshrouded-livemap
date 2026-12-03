# Live Map: Nexus promises of 25.11.2026

**Wo wir stehen:** 1.9.0 mit ExploreMode am 26.11.2026 veröffentlicht (GitHub, Nexus 2740/2741, Check PASS) und auf dem Live-Server (ExploreMode dort aus). Versprechen 2 (Dungeon-Spieler): Spec abgenommen, Aufgaben 1 bis 3 gebaut und geprüft auf Zweig feat/dungeon-players (bis 7fb4800, nicht gepusht). Als Nächstes: Spieltest auf dem Test-Server (Aufgabe 4).

## Wartet auf dich

- OK für den Neustart des Test-Servers mit dem Dungeon-Build und Zeit für den Spieltest (Hollow Halls hinein und hinaus)
- Vorher main in diesen Zweig mergen: die Server laufen seit 2.12.2026 auf Build 27054986, den erst main (1.9.1) kennt. Ohne den Merge meldet diese DLL «unknown server build» und bleibt aus.

## 1. Spoiler-Schalter (ExploreMode=1), Version 1.9.0

- [x] Entwurf besprochen (Seite sperrt, kleine Marker ab 50 m)
- [x] Spec geschrieben
- [x] Spec von Oggi abgenommen
- [x] Umsetzungsplan (docs/superpowers/plans/2026-11-25-explore-mode-plan.md)
- [x] Server: Store mit Radius, near.json, /near, nearVersion, Schalter in config
- [x] Test explored_test für 50 m
- [x] Seite: Nebel deckend, Marker, Namen, Suche, Item-Quellen
- [x] Seitencheck explore_check.mjs
- [x] Spieltest auf dem Test-Server
- [x] Release 1.9.0 (GitHub, Nexus nach OK) und Antwort an entrigant, unholyhakisak und GitHub-Issue #2
- [x] Live-Server nach OK

## 2. Spieler in Dungeons am Eingang zeigen

- [x] Entwurf (Weg 1: letzte Position draussen, gespeichert in outside.json)
- [x] Spec geschrieben
- [x] Spec von Oggi abgenommen
- [x] Umsetzungsplan
- [x] Umsetzung: dungeon-Modul, Server, Seite, dungeon_check.mjs
- [x] main (1.9.2, Builds 27054986 und 27094742) in den Zweig geführt, Test-Server läuft seit 3.12.2026 21:09 UTC mit dem Dungeon-Build (Rückweg /mnt/hdd4t/enshrouded-test/pre-dungeon-20261203)
- [x] Spieltest auf Live (1.10.0, 3.12.2026): Login im Dungeon ohne gemerkte Position -> «DUNGEON in», pos null, nur in der Liste; Hinausgehen -> «DUNGEON out», outside.json gespeichert, Pfeil zurück
- [ ] Im Spiel noch nicht gesehen: Hineingehen mit gemerkter Position (Dungeon-Zeichen am Eingang)
- [x] Release 1.10.0: GitHub, Nexus 3217 + HD 3218, Beschreibung, check PASS (3.12.2026)
- [x] Antwort an Radianshot (Bug 1160538, 3.12.2026): Bericht war geschlossen, kurz wieder geöffnet, beantwortet, wieder geschlossen

## 3. Kacheln mit Licht von oben links

- [x] Ursache: DetailHeight ist von unten rechts beleuchtet (gemessen r = +0.48 SE / -0.48 NW), render_map.py nutzte es unverändert
- [x] Vorzeichen umgedreht, 539 Kacheln neu gerendert, Vorher/Nachher von Oggi abgenommen
- [x] Release 1.10.1: GitHub, Nexus 3220 + HD 3221, check PASS
- [x] Antwort an entrigant (181063539 + Nachtrag 181063551)
- [x] Live-Server 3.12.2026: neue Kacheln aktiv (alte in premod-20261016/pre-livemap1101-20261203/tiles); DLL bleibt 1.10.0, weil jemand online war (nur Versionsnummer anders)

## 4. Server-Build 27054986 (Spiel-Update vom 1.12.2026), Version 1.9.1

- [x] Build erkannt, Abbau-Stelle und entdeckte Orte werden aus dem Spielcode gelesen (docs/RESEARCH.md Abschnitt 23)
- [x] Selftest auf allen vier Builds, lokaler Start mit Kopie der Live-Welt
- [x] Release 1.9.1 (GitHub, Nexus) und Live-Server
- [ ] Spieltest mit Spieler auf 27054986: Position, Erzfund, entdeckter Ort
- [ ] Truhen-Stelle für 27054986 neu herleiten (zweite Hook-Stelle nach dem Lookup, Befund in Abschnitt 23); bis dahin fehlt dort «wer hat die Truhe geöffnet»
- [ ] Marker- und Beutedaten (pois.json, loot.json, Kacheln) aus den Spieldateien von 27054986 neu erzeugen; aktuell Stand November
- [ ] feat/dungeon-players mit main zusammenführen (dem Zweig fehlt die Unterstützung für 27054986)
