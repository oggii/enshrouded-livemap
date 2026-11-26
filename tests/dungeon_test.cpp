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
