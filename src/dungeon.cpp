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
