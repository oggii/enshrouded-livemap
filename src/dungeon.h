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
