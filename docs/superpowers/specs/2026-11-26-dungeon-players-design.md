# Players in dungeons: show them at the entrance

Design for the second of three features promised on Nexus on 2026-11-25 (order: explore mode,
players in dungeons at the entrance, tiles lit from the top left). Reported by Radianshot in
Nexus bug 1160538: players in the Hollow Halls showed up far away on the live map, while the
game's own map kept them at the entrance. Decided with the user on 2026-11-26.

## Goal

A player inside a dungeon interior shows on the map where they went in, marked as being in a
dungeon, instead of in the empty sea in the top-left corner of the world.

Decisions:
- The entrance is the player's last position outside, remembered by the server. Reading the
  entrance from the game files was rejected for now: one to three days of research with no
  certainty that the link between interior and entrance can be read. It can come later on top
  of this.
- The remembered positions survive a server restart (`livemap/outside.json`).
- A player with no remembered position (inside already before the update) shows only in the
  player list, with "in a dungeon".

## 1. Interior test

The game places dungeon interiors off the island in the top-left corner. A position is inside
an interior when it lies in one of the two rectangles that `tools/extract_pois.py` already uses
(`INTERIOR_CORNERS`):
- x < 1600 and z > 8000, or
- x < 2600 and z > 8200.

New files `src/dungeon.h` and `src/dungeon.cpp` hold the test as
`bool dungeon::inside(double x, double z)`, with the rectangles as constants and a comment that
points to `INTERIOR_CORNERS`.

## 2. Server: last position outside

`dungeon::Outside`, in the same files, keeps one position per player name:
- `void update(const std::string& name, double x, double y, double z)` stores the position
  when it is outside an interior and ignores it otherwise. The version goes up only when a
  stored value changes by 1 m or more, so a player standing still causes no saves.
- `bool get(const std::string& name, double& x, double& y, double& z) const`.
- `uint64_t version() const`, `std::string to_json() const`, `bool from_json(const std::string&)`.
- JSON: `{"version":1,"players":{"<name>":[x,y,z]}}`, metres with one decimal.
- Thread-safe with one mutex, like `explored::Store`.

`world.cpp`:
- `refresh_outside()` runs once per second from the main loop, for every slot with a name and a
  position seen in the last 5 s, independent of `Discovered`. It calls `update`.
- It logs `DUNGEON <name> in` when a player's position moves into an interior and
  `DUNGEON <name> out` when it moves out, once per change.
- `snapshot_json()`: for a player whose current position is inside an interior, `pos` is the
  remembered outside position, `rot` is left out and `"inDungeon":true` is added. Without a
  remembered position, `pos` is `null` and `"inDungeon":true` is added. Players outside keep
  today's output unchanged.

`main.cpp`:
- Loads `livemap/outside.json` at start and logs `outside: N players loaded`.
- Saves it at most every 30 s when the version changed, with `write_file_atomic`, like
  `explored.json`.

## 3. Side effects removed

- `refresh_explored()` skips positions inside an interior. A dungeon visit no longer clears
  fog in the sea in the top-left corner, and in explore mode it no longer reveals small markers
  there. Discovered places that count by distance follow, because they read the explored store.
- Unchanged, and out of scope: ore finds, chests and creatures read inside an interior keep
  their real position in the corner.

## 4. Page

Everything that uses a player's `pos` (map marker, following, search, distances, weather) gets
the entrance from the server without changes. New on the page:
- A player with `inDungeon` gets the dungeon icon (`icons/dungeon.png`) in their colour
  instead of the walking arrow, slightly greyed, and the tooltip says "in a dungeon".
- The player list shows `in a dungeon` instead of the coordinates and weather.
- A player with `inDungeon` and `pos: null` is listed with `in a dungeon` and has no marker.
- The page's own live fog reveal uses `pos` as today; at the entrance that land is already
  explored, so it changes nothing.

## 5. Errors

- A missing or broken `outside.json` is logged and the map starts with no remembered
  positions.
- If a future game update moves the interiors, players inside show in the sea as today; the
  log's `DUNGEON` lines make that visible.

## 6. Tests

- Unit test `tests/dungeon_test.cpp` (ctest): `inside` on both rectangles, their edges and a
  point on the island; `update` ignores interior positions and keeps the last outside one;
  version only rises on a change of 1 m or more; JSON round trip including a name with quotes.
- Page check `tools/perf/dungeon_check.mjs`, built like `players_check.mjs`: a player with
  `inDungeon` and a position gets the dungeon marker and "in a dungeon" in the list; a player
  with `inDungeon` and `pos: null` is in the list without a marker; a normal player is
  unchanged. The existing page checks stay green.
- Game test on the test server with the user: walk into a dungeon and out again. Expected: the
  marker stays at the entrance with the dungeon icon, the log shows `DUNGEON <name> in` and
  `out`, and no fog clears in the top-left corner.

## 7. Release

Version 1.10.0, published like 1.9.0 (GitHub release, Nexus main and HD file, description,
changelog), only after the user's OK. Then a reply in Radianshot's bug report 1160538 and the
live server after the user's OK for the restart.
