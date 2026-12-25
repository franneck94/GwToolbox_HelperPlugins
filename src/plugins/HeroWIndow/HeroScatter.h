#pragma once

#include "stl_includes.h"

#include <ctime>
#include <optional>

#include <GWCA/GameContainers/GamePos.h>

// Flags the heroes of the player to scattered positions during a fight, and unflags them afterwards
class HeroScatter
{
public:
    // Call every frame
    void Update(const bool allowed);

    // Unflag all heroes that were flagged by this class
    void Release();

    // Forget everything, e.g. after a map change
    void Reset();

private:
    struct ScatterFlag
    {
        uint32_t agent_id;
        GW::GamePos pos;
        clock_t set_ms;
    };

    void PlaceHeroes(const GW::GamePos &player_pos, const GW::GamePos &enemy_center);
    void CleanupReleasedFlags();
    bool IsFlaggedBySomeoneElse(const uint32_t agent_id) const;

    std::vector<ScatterFlag> flags;
    // SmartSoS and SmartST move heroes temporarily and restore our flag afterwards, so it might reappear
    std::vector<ScatterFlag> released_flags;

    bool active = false;
    GW::GamePos last_player_pos = {};
    GW::GamePos last_enemy_center = {};
    clock_t last_update_ms = 0;
    clock_t last_placed_ms = 0;
    clock_t last_enemy_ms = 0;
};
