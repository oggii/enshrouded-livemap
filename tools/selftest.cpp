// Offline check: maps an enshrouded_server.exe from disk (without running it) and runs the same
// build check and pattern search the DLL runs inside the server.
//
// Usage: livemap_selftest <path\to\enshrouded_server.exe>
// Exit code 0 = the mod would hook this build, 1 = it would stay inactive, 2 = usage/load error.
#include <windows.h>

#include <cstdio>
#include <cstring>
#include <string>

#include "scan.h"

int wmain(int argc, wchar_t** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: livemap_selftest <path\\to\\enshrouded_server.exe>\n");
        return 2;
    }
    HMODULE image = LoadLibraryExW(argv[1], nullptr, DONT_RESOLVE_DLL_REFERENCES);
    if (image == nullptr) {
        std::fprintf(stderr, "could not map %ls (error %lu)\n", argv[1], GetLastError());
        return 2;
    }
    auto base = reinterpret_cast<const uint8_t*>(image);
    livemap::Targets t;
    std::string error;
    if (!livemap::find_targets(base, t, error)) {
        std::printf("INACTIVE: %s\n", error.c_str());
        return 1;
    }
    // Expected per build. RVAs: player_table, movement, daytime, registry, mining, chest, bases,
    // chat_post, player_death (0 = the site does not exist in that build). Then the offsets the
    // DLL reads from the game's code: entity table, mining entity, knowledge keys and values.
    struct Known {
        const char* build;
        uintptr_t rva[9];
        uint32_t entity_table, mining_entity, knowledge_keys, knowledge_values;
    };
    constexpr Known kKnown[] = {
        {"25988414", {0x7b34c0, 0x90e7a, 0x95d1f2, 0x675e10, 0x2236f8, 0xa0c4a, 0xe91e0, 0x908ce0, 0x4dfc0}, 0x828, 0x14c, 0x5b68, 0x5b90},
        {"26083076", {0x7b5800, 0x91d2a, 0x95f842, 0x677240, 0x2245a8, 0xa1afa, 0xea090, 0x90b330, 0x4ee70}, 0x828, 0x14c, 0x5b78, 0x5ba0},
        {"26430253", {0x7bed90, 0x9581a, 0x969c62, 0x67e720, 0x22a034, 0xa578a, 0xee3f0, 0x9151f0, 0x52430}, 0x830, 0x14c, 0x5b78, 0x5ba0},
        {"27054986", {0x7c91d0, 0x9685a, 0x97b3d2, 0x682360, 0x22d8b4, 0, 0xf0310, 0x9264d0, 0x53290}, 0x838, 0x13c, 0x5ba0, 0x5bc8},
        {"27094742", {0x7c9760, 0x9685a, 0x97b962, 0x682500, 0x22d8b4, 0, 0xf0310, 0x926a60, 0x53290}, 0x838, 0x13c, 0x5ba0, 0x5bc8},
        {"27235125", {0x7c95f0, 0x9684a, 0x97b7f2, 0x682390, 0x22d8a4, 0, 0xf0300, 0x9268f0, 0x53240}, 0x838, 0x13c, 0x5ba0, 0x5bc8},
    };
    const Known* known = nullptr;
    for (const Known& k : kKnown) {
        if (std::strcmp(k.build, t.build) == 0) known = &k;
    }
    if (known == nullptr) {
        std::printf("server build %s: no expected addresses in the selftest\n", t.build);
        return 1;
    }
    std::printf("server build %s%s\n", t.build, t.mining_record ? " (mining via the stack entry)" : "");
    const char* names[] = {"player_table", "movement", "daytime", "registry", "mining",
                           "chest", "bases", "chat_post", "player_death"};
    const uintptr_t found[] = {t.player_table, t.movement, t.daytime, t.registry, t.mining,
                               t.chest, t.bases, t.chat_post, t.player_death};
    bool ok = true;
    for (int i = 0; i < 9; ++i) {
        const uintptr_t rva = found[i] == 0 ? 0 : found[i] - reinterpret_cast<uintptr_t>(base);
        const bool match = rva == known->rva[i];
        ok = ok && match;
        if (rva == 0) {
            std::printf("%-13s not in this build%s\n", names[i], match ? "" : "  (UNEXPECTED)");
        } else {
            std::printf("%-13s rva 0x%llx%s\n", names[i], static_cast<unsigned long long>(rva), match ? "" : "  (UNEXPECTED)");
        }
    }
    const struct { const char* name; uint32_t value, expected; } offsets[] = {
        {"entity_table", t.entity_table, known->entity_table},
        {"mining_entity", t.mining_entity, known->mining_entity},
        {"knowledge_keys", t.knowledge_keys, known->knowledge_keys},
        {"knowledge_vals", t.knowledge_values, known->knowledge_values},
    };
    for (const auto& o : offsets) {
        ok = ok && o.value == o.expected;
        std::printf("%-14s +0x%x%s\n", o.name, o.value, o.value == o.expected ? "" : "  (UNEXPECTED)");
    }
    ok = ok && t.knowledge_stride == 0x5620;
    std::printf(ok ? "OK: all hook sites found\n" : "FAIL: a hook site moved\n");
    return ok ? 0 : 1;
}
