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
- [ ] Spieltest auf dem Test-Server
- [ ] Antwort an Radianshot (Bug 1160538)

## 3. Kacheln mit Licht von oben links

- [ ] Ursache in render_map.py finden
- [ ] Kacheln neu rendern und vergleichen
- [ ] Antwort an entrigant (179900613)
