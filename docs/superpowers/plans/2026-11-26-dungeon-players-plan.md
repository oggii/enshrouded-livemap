# Players in Dungeons Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A player inside a dungeon interior shows on the live map at the spot where they went in, marked "in a dungeon", instead of in the sea in the top-left corner.

**Architecture:** A new core module `dungeon` holds the interior test (two corner rectangles) and a store of each player's last position outside, saved to `livemap/outside.json`. `world.cpp` feeds the store once a second, swaps the position in `/state` for players inside and stops interior positions from clearing fog. The page draws such a player with the dungeon icon and "in a dungeon" in the list.

**Tech Stack:** C++23 (MSVC, CMake, Ninja via `build.cmd`), plain assert tests with ctest, one-file Leaflet page `web/index.html`, headless page checks with playwright-core in `tools/perf`.

**Spec:** `docs/superpowers/specs/2026-11-26-dungeon-players-design.md`

## Global Constraints

- Interior rectangles, exactly as `INTERIOR_CORNERS` in `tools/extract_pois.py`: x < 1600 and z > 8000, or x < 2600 and z > 8200 (strict comparisons).
- `outside.json` format: `{"version":1,"players":{"<name>":[x,y,z]}}`, metres with one decimal.
- The store's version rises only when a stored position changes by 1 m or more.
- `/state` for a player inside: `pos` = remembered outside position, no `rot`, plus `"inDungeon":true`; without a remembered position `pos` is `null` plus `"inDungeon":true`. Players outside: output unchanged.
- Log lines: `DUNGEON <name> in`, `DUNGEON <name> out`, `outside: N players loaded`.
- Page text: `in a dungeon` (list and tooltip).
- Code, commits and comments in English. Commit messages end with `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.
- Never print the map key. Subagents never use the Playwright MCP tools or the user's Chrome; page checks run their own headless Chromium from `%LOCALAPPDATA%\ms-playwright`.
- Nothing is pushed, published or restarted without Oggi's OK.

---

### Task 1: Interior test and outside store

**Files:**
- Create: `src/dungeon.h`, `src/dungeon.cpp`
- Create: `tests/dungeon_test.cpp`
- Modify: `CMakeLists.txt` (add `src/dungeon.cpp` to `livemap_core`; add the test)

**Interfaces:**
- Produces: `bool livemap::dungeon::inside(double x, double z)`; class `livemap::dungeon::Outside` with `void update(const std::string& name, double x, double y, double z)`, `bool get(const std::string& name, double& x, double& y, double& z) const`, `uint64_t version() const`, `size_t players() const`, `std::string to_json() const`, `bool from_json(const std::string& text)`.

- [ ] **Step 1: Write the failing test** `tests/dungeon_test.cpp`:

```cpp
// Plain assert-based tests for the dungeon interior test and the outside store (no framework).
#include <cstdio>
#include <string>

#include "../src/dungeon.h"

using namespace livemap::dungeon;

static int failures = 0;

#define EXPECT(cond)                                                                              \
    do {                                                                                          \
        if (!(cond)) { std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); ++failures; } \
    } while (0)

int main() {
    // The two corner rectangles, their edges, and the island.
    EXPECT(inside(1000, 9000));
    EXPECT(inside(1599.9, 8000.1));
    EXPECT(!inside(1600, 8100));       // x not below 1600, z not above 8200
    EXPECT(!inside(1000, 8000));       // z not above 8000
    EXPECT(inside(2000, 8300));        // second rectangle
    EXPECT(inside(2599.9, 8200.1));
    EXPECT(!inside(2600, 8300));
    EXPECT(!inside(2000, 8100));
    EXPECT(!inside(3753, 1421));       // Springlands
    EXPECT(!inside(5000, 5000));

    Outside o;
    EXPECT(o.version() == 0 && o.players() == 0);
    double x = 0, y = 0, z = 0;
    EXPECT(!o.get("A", x, y, z));
    o.update("A", 3753.2, 120.5, 1421.7);
    EXPECT(o.version() == 1 && o.players() == 1);
    EXPECT(o.get("A", x, y, z) && x == 3753.2 && y == 120.5 && z == 1421.7);
    o.update("A", 1000, 50, 9000);                 // inside: ignored
    EXPECT(o.version() == 1);
    EXPECT(o.get("A", x, y, z) && x == 3753.2 && z == 1421.7);
    o.update("A", 3753.6, 120.5, 1421.7);          // 0.4 m: no change
    EXPECT(o.version() == 1);
    EXPECT(o.get("A", x, y, z) && x == 3753.2);
    o.update("A", 3754.4, 120.5, 1421.7);          // 1.2 m: stored
    EXPECT(o.version() == 2);
    EXPECT(o.get("A", x, y, z) && x == 3754.4);
    o.update("A", 3754.4, 121.6, 1421.7);          // 1.1 m up: stored (3D distance)
    EXPECT(o.version() == 3);

    // Round trip, with a name that needs escaping.
    o.update("Bro \"Two\" \\", 5000.04, 10, 5000.06);
    const std::string json = o.to_json();
    EXPECT(json.find("\"version\":1,\"players\":{") == 1);
    Outside t;
    EXPECT(t.from_json(json));
    EXPECT(t.players() == 2);
    EXPECT(t.get("Bro \"Two\" \\", x, y, z) && x == 5000.0 && y == 10.0 && z == 5000.1);
    EXPECT(t.get("A", x, y, z) && x == 3754.4 && y == 121.6 && z == 1421.7);
    EXPECT(t.version() > 0);
    Outside e;
    EXPECT(e.from_json("{\"version\":1,\"players\":{}}") && e.players() == 0);
    EXPECT(!e.from_json("garbage"));
    EXPECT(!e.from_json("{\"version\":1,\"players\":{\"A\":[1,2]}}"));
    if (failures == 0) std::printf("dungeon: all passed\n");
    return failures == 0 ? 0 : 1;
}
```

- [ ] **Step 2: Register it in `CMakeLists.txt`.** Add `src/dungeon.cpp` at the end of the `add_library(livemap_core STATIC ...)` source list, and after the `deaths_test` block:

```cmake
add_executable(dungeon_test tests/dungeon_test.cpp)
target_link_libraries(dungeon_test PRIVATE livemap_core)
add_test(NAME dungeon COMMAND dungeon_test)
```

- [ ] **Step 3: Run it to see it fail.** `cmd //c "C:\claudino\enshrouded-livemap\build.cmd"` — expected: the build fails because `src/dungeon.cpp` and `src/dungeon.h` do not exist.

- [ ] **Step 4: Write `src/dungeon.h`:**

```cpp
// Dungeon interiors: the game places them off the island in the top-left corner of the world, so
// the server reports a player inside one far from where they went in. The map shows such a
// player at their last position outside, which this store keeps per name and saves to
// livemap/outside.json.
#pragma once

#include <array>
#include <cstdint>
#include <map>
#include <mutex>
#include <string>

namespace livemap::dungeon {

// (x below, z above) in metres; the same rectangles as INTERIOR_CORNERS in tools/extract_pois.py.
struct Corner {
    double x_below, z_above;
};
constexpr Corner kCorners[] = {{1600.0, 8000.0}, {2600.0, 8200.0}};

// True when world position (x, z) lies in a dungeon interior.
bool inside(double x, double z);

class Outside {
public:
    // Remembers the position when it is outside an interior and at least 1 m from the stored one;
    // positions inside an interior are ignored.
    void update(const std::string& name, double x, double y, double z);
    bool get(const std::string& name, double& x, double& y, double& z) const;
    uint64_t version() const;
    size_t players() const;
    // {"version":1,"players":{"<name>":[x,y,z]}}, metres with one decimal.
    std::string to_json() const;
    bool from_json(const std::string& text);

private:
    mutable std::mutex mutex_;
    std::map<std::string, std::array<double, 3>> pos_;
    uint64_t version_ = 0;
};

}  // namespace livemap::dungeon
```

- [ ] **Step 5: Write `src/dungeon.cpp`:**

```cpp
#include "dungeon.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace livemap::dungeon {

namespace {

void append_escaped(std::string& out, const std::string& s) {
    for (unsigned char c : s) {
        if (c == '"' || c == '\\') {
            out += '\\';
            out += static_cast<char>(c);
        } else if (c < 0x20) {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\u%04x", c);
            out += buf;
        } else {
            out += static_cast<char>(c);
        }
    }
}

double tenth(double v) { return std::round(v * 10.0) / 10.0; }

}  // namespace

bool inside(double x, double z) {
    for (const Corner& c : kCorners) {
        if (x < c.x_below && z > c.z_above) return true;
    }
    return false;
}

void Outside::update(const std::string& name, double x, double y, double z) {
    if (inside(x, z)) return;
    std::lock_guard lock(mutex_);
    auto it = pos_.find(name);
    if (it != pos_.end()) {
        const auto& p = it->second;
        const double dx = x - p[0], dy = y - p[1], dz = z - p[2];
        if (dx * dx + dy * dy + dz * dz < 1.0) return;
    }
    pos_[name] = {x, y, z};
    ++version_;
}

bool Outside::get(const std::string& name, double& x, double& y, double& z) const {
    std::lock_guard lock(mutex_);
    auto it = pos_.find(name);
    if (it == pos_.end()) return false;
    x = it->second[0];
    y = it->second[1];
    z = it->second[2];
    return true;
}

uint64_t Outside::version() const {
    std::lock_guard lock(mutex_);
    return version_;
}

size_t Outside::players() const {
    std::lock_guard lock(mutex_);
    return pos_.size();
}

std::string Outside::to_json() const {
    std::lock_guard lock(mutex_);
    std::string out = "{\"version\":1,\"players\":{";
    bool first = true;
    for (const auto& [name, p] : pos_) {
        out += first ? "\"" : ",\"";
        first = false;
        append_escaped(out, name);
        char buf[96];
        std::snprintf(buf, sizeof buf, "\":[%.1f,%.1f,%.1f]", p[0], p[1], p[2]);
        out += buf;
    }
    out += "}}";
    return out;
}

bool Outside::from_json(const std::string& t) {
    size_t i = t.find("\"players\"");
    if (i == std::string::npos) return false;
    i = t.find('{', i);
    if (i == std::string::npos) return false;
    std::map<std::string, std::array<double, 3>> loaded;
    for (++i;;) {
        while (i < t.size() && (t[i] == ' ' || t[i] == ',' || t[i] == '\n' || t[i] == '\r')) ++i;
        if (i >= t.size()) return false;
        if (t[i] == '}') break;
        if (t[i] != '"') return false;
        std::string name;
        for (++i; i < t.size() && t[i] != '"'; ++i) {
            if (t[i] == '\\' && i + 1 < t.size()) ++i;
            name += t[i];
        }
        i = t.find('[', i + 1);
        if (i == std::string::npos) return false;
        std::array<double, 3> p{};
        const char* s = t.c_str() + i + 1;
        for (int k = 0; k < 3; ++k) {
            char* end = nullptr;
            p[k] = std::strtod(s, &end);
            if (end == s) return false;
            s = end;
            while (*s == ' ') ++s;
            if (k < 2) {
                if (*s != ',') return false;
                ++s;
            }
        }
        if (*s != ']') return false;
        loaded[name] = {tenth(p[0]), tenth(p[1]), tenth(p[2])};
        i = static_cast<size_t>(s - t.c_str()) + 1;
    }
    std::lock_guard lock(mutex_);
    pos_ = std::move(loaded);
    ++version_;
    return true;
}

}  // namespace livemap::dungeon
```

Note for the test's exact comparisons: `get` after `update` returns the values as given (no rounding); after `from_json` they are rounded to one decimal, which is why the round trip compares with `5000.0` and `5000.1`.

- [ ] **Step 6: Run the tests.** `cmd //c "C:\claudino\enshrouded-livemap\build.cmd"` — expected: `100% tests passed out of 11`, including `dungeon`.

- [ ] **Step 7: Commit.**

```bash
git add src/dungeon.h src/dungeon.cpp tests/dungeon_test.cpp CMakeLists.txt
git commit -m "Dungeon: interior test and last position outside per player"
```

---

### Task 2: Server wiring (state, log, fog, outside.json)

**Files:**
- Modify: `src/world.h`, `src/world.cpp` (`refresh_explored`, `snapshot_json`, new `refresh_outside`, `outside_store`)
- Modify: `src/main.cpp` (load at start, refresh every second, save every 30 s)

**Interfaces:**
- Consumes: `dungeon::inside`, `dungeon::Outside` (Task 1).
- Produces: `dungeon::Outside& livemap::world::outside_store()`, `void livemap::world::refresh_outside()`; `/state` player entries with `"inDungeon":true` as in the Global Constraints.

- [ ] **Step 1: `src/world.h`.** Add `#include "dungeon.h"` with the other includes, and below the `near_store` / `enable_explore_mode` lines:

```cpp
// Each player's last position outside a dungeon interior (players inside one show there);
// main.cpp calls refresh_outside once a second and saves the store to livemap/outside.json.
dungeon::Outside& outside_store();
void refresh_outside();
```

- [ ] **Step 2: `src/world.cpp` globals.** Next to `g_explored` / `g_near`, add:

```cpp
dungeon::Outside g_outside;
std::array<bool, kSlotCount> g_in_dungeon{};   // refresh_outside only: last state, for the log
```

- [ ] **Step 3: `refresh_outside()` in `src/world.cpp`**, after `refresh_explored()`:

```cpp
dungeon::Outside& outside_store() { return g_outside; }

void refresh_outside() {
    const uint64_t now = GetTickCount64();
    for (int i = 0; i < kSlotCount; ++i) {
        const Slot& s = g_slots[i];
        const uint64_t seen = s.seen_ms.load(std::memory_order_relaxed);
        if (s.entity.load(std::memory_order_relaxed) == 0 || seen == 0 || now - seen > 5000) {
            g_in_dungeon[i] = false;
            continue;
        }
        std::string name;
        {
            std::lock_guard lock(g_names_mutex);
            name = g_names[i];
        }
        if (name.empty()) continue;
        const double x = meters(s.x.load(std::memory_order_relaxed)), y = meters(s.y.load(std::memory_order_relaxed)),
                     z = meters(s.z.load(std::memory_order_relaxed));
        const bool in = dungeon::inside(x, z);
        if (in != g_in_dungeon[i]) {
            log("DUNGEON %s %s", name.c_str(), in ? "in" : "out");
            g_in_dungeon[i] = in;
        }
        g_outside.update(name, x, y, z);   // ignores positions inside
    }
}
```

- [ ] **Step 4: `refresh_explored()` skips interiors.** In the loop, right after `const double x = ..., z = ...;`, add:

```cpp
        if (dungeon::inside(x, z)) continue;   // interiors lie in the sea of the top-left corner
```

- [ ] **Step 5: `snapshot_json()`.** Replace the `else { ... }` branch for a player with a position (the one that prints `pos`, `rot`, `ageMs`) with:

```cpp
        } else {
            std::snprintf(buf, sizeof buf, "{\"entity\":%u,\"name\":\"", entity);
            out += first ? "" : ",";
            out += buf;
            append_escaped(out, name);
            const double x = meters(s.x.load(std::memory_order_relaxed)), y = meters(s.y.load(std::memory_order_relaxed)),
                         z = meters(s.z.load(std::memory_order_relaxed));
            if (dungeon::inside(x, z)) {
                // In a dungeon interior: show the player where they went in.
                double ox = 0, oy = 0, oz = 0;
                if (!name.empty() && g_outside.get(name, ox, oy, oz)) {
                    std::snprintf(buf, sizeof buf, "\",\"pos\":[%.2f,%.2f,%.2f],\"inDungeon\":true,\"ageMs\":%llu}", ox, oy, oz,
                                  static_cast<unsigned long long>(now - seen));
                } else {
                    std::snprintf(buf, sizeof buf, "\",\"pos\":null,\"inDungeon\":true,\"ageMs\":%llu}",
                                  static_cast<unsigned long long>(now - seen));
                }
            } else {
                float q[4];
                uint32_t qbits[4] = {s.qx.load(std::memory_order_relaxed), s.qy.load(std::memory_order_relaxed),
                                     s.qz.load(std::memory_order_relaxed), s.qw.load(std::memory_order_relaxed)};
                std::memcpy(q, qbits, sizeof q);
                std::snprintf(buf, sizeof buf, "\",\"pos\":[%.2f,%.2f,%.2f],\"rot\":[%.4f,%.4f,%.4f,%.4f],\"ageMs\":%llu}", x, y, z,
                              q[0], q[1], q[2], q[3], static_cast<unsigned long long>(now - seen));
            }
            out += buf;
        }
```

- [ ] **Step 6: `src/main.cpp` load.** After the line `const std::wstring near_path = ...;` add `const std::wstring outside_path = dir + L"\\livemap\\outside.json";`. After the whole `if (config.discovered) { ... } else { ... }` block, add:

```cpp
    if (read_file(outside_path, text)) {
        if (livemap::world::outside_store().from_json(text)) {
            livemap::log("outside: %zu players loaded", livemap::world::outside_store().players());
        } else {
            livemap::log("outside: could not read livemap\\outside.json, starting empty");
        }
    }
    uint64_t outside_saved = livemap::world::outside_store().version(), last_outside = 0, last_outside_save = 0;
```

- [ ] **Step 7: `src/main.cpp` loop.** Inside `for (;;)`, before the `// Explored area:` block, add:

```cpp
        // Dungeons: each player's last position outside, every second, saved at most every 30 s.
        if (now - last_outside >= 1'000) {
            last_outside = now;
            livemap::world::refresh_outside();
            const uint64_t version = livemap::world::outside_store().version();
            if (version != outside_saved && now - last_outside_save >= 30'000) {
                last_outside_save = now;
                if (write_file_atomic(outside_path, livemap::world::outside_store().to_json())) outside_saved = version;
            }
        }
```

- [ ] **Step 8: Build and test.** `cmd //c "C:\claudino\enshrouded-livemap\build.cmd"` — expected: builds with no new warnings (`/W4`), `100% tests passed out of 11`. Then `build\livemap_selftest.exe "<path to enshrouded_server.exe build 26430253>"` if a copy is on disk (see `docs/RESEARCH.md`); expected unchanged result.

- [ ] **Step 9: Commit.**

```bash
git add src/world.h src/world.cpp src/main.cpp
git commit -m "Dungeon: /state shows players inside at their last position outside; interiors clear no fog"
```

---

### Task 3: Page: dungeon marker and list text

**Files:**
- Modify: `web/index.html` (`playerIcon`, player CSS, the player loop in `render`)
- Create: `tools/perf/dungeon_check.mjs`

**Interfaces:**
- Consumes: `/state` players with `inDungeon` (Task 2).

- [ ] **Step 1: Write the failing check** `tools/perf/dungeon_check.mjs`, built on `tools/perf/players_check.mjs`:

```js
// Players in dungeon interiors: the server sends their last position outside and inDungeon.
//   node tools/perf/dungeon_check.mjs [screenshot.png]
// Passes when a player with inDungeon and a position has a marker with the dungeon icon and
// "in a dungeon" in the list and tooltip, a player with inDungeon and pos null is listed
// without a marker, a normal player is unchanged, and there are no page errors.
import { chromium } from "playwright-core";
import fs from "node:fs";
import http from "node:http";
import os from "node:os";
import path from "node:path";
import { fileURLToPath } from "node:url";

const shot = process.argv[2];
const web = path.join(path.resolve(path.dirname(fileURLToPath(import.meta.url)), "../.."), "web");
const players = [
  { entity: 2, name: "Walker", pos: [3753, 120, 1421], rot: [0, 0, 0, 1], ageMs: 10 },
  { entity: 3, name: "Delver", pos: [3800, 118, 1450], inDungeon: true, ageMs: 10 },
  { entity: 4, name: "Lost", pos: null, inDungeon: true, ageMs: 10 },
];
const state = () => JSON.stringify({ time: { raw: 52e12, dayStart: 216e11, dayEnd: 792e11, isDay: true, ageMs: 10 }, players, weather: null, findsVersion: 0, basesVersion: 0 });
const server = http.createServer((req, res) => {
  const u = new URL(req.url, "http://x");
  if (u.pathname === "/events") {
    res.writeHead(200, { "Content-Type": "text/event-stream" });
    const t = setInterval(() => res.write("data: " + state() + "\n\n"), 250);
    req.on("close", () => clearInterval(t));
    return;
  }
  const stub = { "/state": state(), "/finds": '{"version":0,"ore":[],"chests":[]}', "/bases": '{"version":0,"bases":[]}' }[u.pathname];
  if (stub) { res.writeHead(200, { "Content-Type": "application/json" }); res.end(stub); return; }
  fs.readFile(path.join(web, u.pathname === "/" ? "index.html" : decodeURIComponent(u.pathname)), (e, d) => { if (e) { res.writeHead(404); res.end(); } else { res.writeHead(200); res.end(d); } });
});
await new Promise(r => server.listen(0, "127.0.0.1", r));
const root = path.join(os.homedir(), "AppData", "Local", "ms-playwright");
const chrome = fs.readdirSync(root).filter(d => /^chromium-\d+$/.test(d)).sort().pop();
const browser = await chromium.launch({ executablePath: path.join(root, chrome, "chrome-win64", "chrome.exe") });
const page = await browser.newPage({ viewport: { width: 1600, height: 1000 } });
const errors = [];
page.on("pageerror", e => errors.push(e.message));
await page.goto("http://127.0.0.1:" + server.address().port + "/?key=x");
await page.waitForFunction(() => document.querySelectorAll("#playerList li:not(.empty):not(.placeholder)").length === 3, null, { timeout: 20000 }).catch(() => {});
await page.evaluate(() => window.livemap.map.setView([1430, 3770], 0, { animate: false }));
await page.waitForTimeout(1200);
const seen = await page.evaluate(() => {
  const rows = {};
  for (const li of document.querySelectorAll("#playerList li")) {
    const n = li.querySelector(".name"), c = li.querySelector(".coords");
    if (n) rows[n.textContent] = c ? c.textContent : "";
  }
  const icons = [...document.querySelectorAll(".player-icon")];
  const dungeonIcons = icons.filter(e => e.classList.contains("in-dungeon"));
  const img = dungeonIcons[0] && dungeonIcons[0].querySelector("img.dun");
  return {
    rows,
    markers: icons.length,
    dungeonMarkers: dungeonIcons.length,
    imgShown: !!img && getComputedStyle(img).display !== "none",
    arrowHidden: !!dungeonIcons[0] && getComputedStyle(dungeonIcons[0].querySelector(".arrow")).display === "none"
      && getComputedStyle(dungeonIcons[0].querySelector(".dot")).display === "none",
    labels: [...document.querySelectorAll(".player-label")].map(e => e.textContent),
  };
});
const results = [];
const check = (label, pass, detail) => { results.push(pass); console.log((pass ? "PASS " : "FAIL ") + label + " (" + detail + ")"); };
check("normal player keeps coordinates", /^3753, 1421/.test(seen.rows.Walker || ""), seen.rows.Walker);
check("player in a dungeon reads 'in a dungeon'", seen.rows.Delver === "in a dungeon", seen.rows.Delver);
check("player in a dungeon without position is listed", seen.rows.Lost === "in a dungeon", seen.rows.Lost);
check("two markers (none for pos null)", seen.markers === 2, String(seen.markers));
check("one dungeon marker", seen.dungeonMarkers === 1, String(seen.dungeonMarkers));
check("dungeon icon shown, arrow and dot hidden", seen.imgShown && seen.arrowHidden, `img ${seen.imgShown}, arrow hidden ${seen.arrowHidden}`);
check("tooltip says in a dungeon", seen.labels.includes("Delver · in a dungeon") && seen.labels.includes("Walker"), seen.labels.join(" | "));
if (shot) await page.screenshot({ path: shot });
check("no page errors", !errors.length, errors.join(" | ") || "none");
console.log(results.every(Boolean) ? "ALL PASS" : "SOME FAILED");
await browser.close();
server.close();
```

- [ ] **Step 2: Run it to see it fail.** `cd tools/perf && node dungeon_check.mjs` — expected: FAIL on "in a dungeon" rows, the dungeon marker and the tooltip.

- [ ] **Step 3: `playerIcon` in `web/index.html`** (around line 298) gets the dungeon image, hidden unless the marker has `in-dungeon`:

```js
  function playerIcon(color) {
    return L.divIcon({ className: "player-icon", iconSize: [28, 28], iconAnchor: [14, 14],
      html: '<div class="halo" style="--c:' + color + '"></div><div class="arrow" style="display:none"><i style="--c:' + color + '"></i></div>'
        + '<div class="dot" style="background:' + color + '"></div>'
        + '<img class="dun" src="icons/dungeon.png' + q + '" alt="" style="--c:' + color + '">' });
  }
```

- [ ] **Step 4: CSS**, next to the `.player-icon .dot` rule (around line 156):

```css
  .player-icon .dun { display: none; position: absolute; left: 1px; top: 1px; width: 26px; height: 26px; border-radius: 50%;
    border: 2px solid var(--c); box-sizing: border-box; background: #1b1622; filter: grayscale(0.35) brightness(0.9); }
  .player-icon.in-dungeon .dun { display: block; }
  .player-icon.in-dungeon .arrow, .player-icon.in-dungeon .dot { display: none !important; }
```

- [ ] **Step 5: List text.** In `render`, replace the `coords` line:

```js
      const coords = p.inDungeon ? "in a dungeon"
        : p.pos ? p.pos[0].toFixed(0) + ", " + p.pos[2].toFixed(0) + (w ? " · " + WEATHER_LABEL[w] : "") : "–";
```

- [ ] **Step 6: Marker and tooltip.** In the same loop, define `const label = p.inDungeon ? name + " · in a dungeon" : name;` right after `if (!p.pos) continue;`. Use `label` instead of `name` in `.bindTooltip(name, ...)` and set `m._name = label` when the marker is created; in the update branch use `if (m._name !== label) { m.setTooltipContent(label); m._name = label; }`. Then, at the start of the `if (el) {` block, add:

```js
        el.classList.toggle("in-dungeon", !!p.inDungeon);
        if (p.inDungeon) { m._track = null; continue; }   // no heading while inside; restart tracking outside
```

- [ ] **Step 7: Run the checks.** `cd tools/perf && node dungeon_check.mjs && node players_check.mjs && node follow_check.mjs && node fog_check.mjs && node explore_check.mjs` — expected: each ends with `ALL PASS`.

- [ ] **Step 8: Commit.**

```bash
git add web/index.html tools/perf/dungeon_check.mjs
git commit -m "Page: players in a dungeon show the dungeon icon at the entrance and 'in a dungeon'"
```

---

### Task 4: Game test on the test server (with Oggi)

**Files:** none in the repo. Scripts go to the session scratchpad.

- [ ] **Step 1: Ask Oggi for the OK** to restart `enshrouded-test` and for time to play.
- [ ] **Step 2: Deploy** like the explore-mode test (scratchpad `oggi_test_explore_deploy.sh` as the model): `scp` `build/iphlpapi.dll` and `web/index.html` to `/home/oggi/deploy-<date>/`, compare sha256, back up to `/mnt/hdd4t/enshrouded-test/pre-dungeon-<date>/`, `docker stop enshrouded-test`, put each file in place as `<file>.new` plus `mv -f`, `docker start enshrouded-test`. Read the port from `livemap.ini` (`Port=`), never from the log line (its time stamp also matches `:[0-9]*`). Do not use `set -o pipefail` around greps that may find nothing.
- [ ] **Step 3: Check the server:** `livemap.log` has the `livemap 1.x starting` line and all hooks; `/state` answers 200.
- [ ] **Step 4: Play-test with Oggi:** walk into a dungeon (Hollow Halls or any with a loading door) and out again. Expected: the marker stays at the entrance with the dungeon icon and the list says "in a dungeon"; `livemap.log` has `DUNGEON <name> in` and `DUNGEON <name> out`; no new fog clears in the top-left corner; after 30 s `livemap/outside.json` exists.
- [ ] **Step 5: Tick `CHECKLIST.md` and commit** (`git commit -m "Checklist: dungeon players tested on the test server"`).

---

### Task 5: Release 1.10.0

**Files:**
- Modify: `CMakeLists.txt` (`VERSION 1.9.0` → `VERSION 1.10.0`)
- Modify: `nexus/changelog.txt`, `package/README.txt` (title), `nexus/description.bbcode`

- [ ] **Step 1: Texts.** `nexus/changelog.txt`, new block on top:

```text
1.10.0
- Players in dungeons: the game keeps dungeon interiors like the Hollow Halls off the island in
  a corner of the world, so a player inside one used to show far out in the sea. The map now
  shows them where they went in, with the dungeon icon and "in a dungeon" in the player list.
  The server remembers each player's last position outside (livemap/outside.json), also across
  restarts. A dungeon visit no longer clears fog in that corner. Reported by Radianshot on Nexus.
```

`package/README.txt`: title `Enshrouded Live Map 1.10.0` with an `=` underline of the same length (26). `nexus/description.bbcode`: rename `New in 1.9.0` to `New in 1.10.0`, put first:

```text
[*][b]Players in dungeons[/b] show where they went in, with the dungeon icon, instead of far out in the sea.[/*]
```

and keep the explore mode bullet below it as `[*][b]1.9.0:[/b] explore mode, ...` in one line; drop the 1.8.0 line.

- [ ] **Step 2: Build, test and package.** `build.cmd` (all tests pass), `node tools/perf/dungeon_check.mjs` and `node tools/perf/players_check.mjs` (ALL PASS), `package.cmd` → `dist/EnshroudedLiveMap-1.10.0.zip` and `dist/EnshroudedLiveMap-HDMap-1.10.0.zip`; the zip's `iphlpapi.dll` hash equals `build/iphlpapi.dll`.
- [ ] **Step 3: Commit** (`git commit -m "1.10.0: players in dungeons at the entrance"`).
- [ ] **Step 4: Publish, only after Oggi's OK:** `git fetch && git log origin/main..HEAD` (only our commits), `git push`, `gh release create v1.10.0 <both zips> --title "Live Map 1.10.0" --notes-file <changelog block without the version line>`, Nexus main upload `--to 8210925 --version 1.10.0 --name "EnshroudedLiveMap 1.10.0" --archive-old --mod-version --changelog @<file> --yes`, HD upload `--to 8217075 --category optional --version 1.10.0 --name "HD map style 1.10.0" --archive-old --no-primary --yes`, `nexus check` until PASS, `nexus description enshrouded/209 --full nexus/description.bbcode --yes`.
- [ ] **Step 5: Reply** in bug report 1160538 with `nexus bug-reply` (body must not start with BBCode, or the CLI's check reports a false NOT FOUND), then verify the thread once with `nexus bugs enshrouded/209 --full`.
- [ ] **Step 6: Live server, only with Oggi's OK for the restart:** same file swap on `/mnt/hdd4t/enshrouded/server` with `docker stop enshrouded` / `docker start enshrouded`, abort if a player is online; check hooks, `/state` 200 and `verify-mods.sh`. Then update `CHECKLIST.md` and the brain note `C:\rudari\prodo\notes\enshrouded-livemap.md` (new value with date on top).
