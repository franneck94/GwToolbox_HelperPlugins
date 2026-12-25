#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include <GWCA/GameContainers/GamePos.h>

// Pure geometry of the hero positioning, does not access the game
namespace Positioning
{
// Spirits have to be placed such that everyone within this range of the player is inside the spirit range
constexpr auto PROTECTED_RANGE_AROUND_PLAYER = 1248.0F + 500.0F; // Spellcast + 500
constexpr auto SPIRIT_RANGE = 2512.0F;
constexpr auto MAX_PROTECTION_SPIRIT_DISTANCE = SPIRIT_RANGE - PROTECTED_RANGE_AROUND_PLAYER;

// SoS spirits attack with longbow range (~1.35 x aggro range), stay a bit below that
constexpr auto SOS_ATTACK_RANGE = 1300.0F;

// The spirits do not spawn exactly at the position of the hero
constexpr auto SPAWN_TOLERANCE = 75.0F;
// Walk a bit further than needed, such that small movements of the player or enemies do not matter
constexpr auto WALK_TOLERANCE = 75.0F;

constexpr auto MIN_HERO_DISTANCE = 200.0F;
constexpr auto SCATTER_SPACING = 250.0F;

enum class Row
{
    None, // Not positioned, e.g. melee heroes
    Middle,
    Back,
};

inline float Distance(const GW::GamePos &a, const GW::GamePos &b)
{
    return std::hypot(a.x - b.x, a.y - b.y);
}

// Point with the given distance to "from", in the direction of "to"
inline GW::GamePos PointTowards(const GW::GamePos &from, const GW::GamePos &to, const float distance)
{
    const auto length = Distance(from, to);
    if (length < 1.0F)
        return GW::GamePos{from.x, from.y, from.zplane};

    const auto scale = distance / length;
    return GW::GamePos{from.x + (to.x - from.x) * scale, from.y + (to.y - from.y) * scale, from.zplane};
}

// Where a hero has to walk to, such that its spirit is not further away from the center than max_distance.
// Returns nothing if the hero is already close enough
inline std::optional<GW::GamePos> SpiritPosition(const GW::GamePos &center,
                                                 const GW::GamePos &hero_pos,
                                                 const float max_distance)
{
    if (Distance(center, hero_pos) <= max_distance - SPAWN_TOLERANCE)
        return std::nullopt;

    return PointTowards(center, hero_pos, max_distance - SPAWN_TOLERANCE - WALK_TOLERANCE);
}

// Two rows behind the player as seen from the enemies, but still within casting range of them.
// "behind" is any point behind the player, seen from the enemies. The result has the same order as "rows"
inline std::vector<GW::GamePos> ScatterPositions(const GW::GamePos &enemy_center,
                                                 const GW::GamePos &behind,
                                                 const float player_distance,
                                                 const uint32_t zplane,
                                                 const std::vector<Row> &rows)
{
    constexpr auto max_middle_distance = 1000.0F;
    constexpr auto max_back_distance = 1225.0F;

    const auto middle_distance = std::min(player_distance + 300.0F, max_middle_distance);
    const auto back_distance = std::min(middle_distance + 300.0F, max_back_distance);

    const auto unit = PointTowards(enemy_center, behind, 1.0F);
    const auto dir_x = unit.x - enemy_center.x;
    const auto dir_y = unit.y - enemy_center.y;

    const auto num_in_row = [&rows](const Row row) { return std::count(rows.begin(), rows.end(), row); };
    const auto num_middle = num_in_row(Row::Middle);
    const auto num_back = num_in_row(Row::Back);

    auto positions = std::vector<GW::GamePos>(rows.size());
    auto idx_middle = 0;
    auto idx_back = 0;
    for (size_t i = 0; i < rows.size(); ++i)
    {
        if (rows[i] == Row::None)
            continue;

        const auto is_back = rows[i] == Row::Back;
        const auto idx = is_back ? idx_back++ : idx_middle++;
        const auto num = is_back ? num_back : num_middle;
        const auto distance = is_back ? back_distance : middle_distance;
        const auto side = (static_cast<float>(idx) - static_cast<float>(num - 1) / 2.0F) * SCATTER_SPACING;

        positions[i] = GW::GamePos{enemy_center.x + dir_x * distance - dir_y * side,
                                   enemy_center.y + dir_y * distance + dir_x * side,
                                   zplane};
    }

    return positions;
}
} // namespace Positioning
