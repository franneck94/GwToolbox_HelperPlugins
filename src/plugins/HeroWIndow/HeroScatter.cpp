#include "stl_includes.h"

#include <GWCA/Constants/Constants.h>
#include <GWCA/Constants/Skills.h>
#include <GWCA/GameEntities/Agent.h>
#include <GWCA/Managers/AgentMgr.h>

#include "DataLivings.h"
#include "HelperHeroFlags.h"
#include "HelperPlayer.h"
#include "HeroScatter.h"
#include "Utils.h"
#include "UtilsPositioning.h"

namespace
{
constexpr auto UPDATE_INTERVAL_MS = 250L;
constexpr auto MIN_PLACE_INTERVAL_MS = 3'000L;
constexpr auto FIGHT_OVER_MS = 2'000L;
constexpr auto FLAG_LATENCY_MS = 1'000L;
constexpr auto RELEASE_WATCH_MS = 10'000L;
constexpr auto MAX_PLAYER_MOVEMENT = 600.0F;
constexpr auto MAX_ENEMY_MOVEMENT = 800.0F;
// If the player stands inside the enemy group, it does not tell from which side the party came
constexpr auto MIN_DIRECTION_DISTANCE = 300.0F;

Positioning::Row GetRow(const Helper::Hero::OwnHero &hero)
{
    constexpr static auto backline_skills = std::array{
        GW::Constants::SkillID::Blood_is_Power,
        GW::Constants::SkillID::Signet_of_Spirits,
        GW::Constants::SkillID::Shelter,
        GW::Constants::SkillID::Union,
    };

    for (const auto skill_id : backline_skills)
    {
        if (Helper::Hero::GetSkillSlot(hero.agent_id, skill_id))
            return Positioning::Row::Back;
    }

    switch (static_cast<GW::Constants::Profession>(hero.living->primary))
    {
    case GW::Constants::Profession::Monk:
        return Positioning::Row::Back;
    case GW::Constants::Profession::Mesmer:
    case GW::Constants::Profession::Necromancer:
    case GW::Constants::Profession::Elementalist:
    case GW::Constants::Profession::Ritualist:
        return Positioning::Row::Middle;
    default:
        // Flagged heroes do not leave their position, melee heroes would not attack anymore
        return Positioning::Row::None;
    }
}

GW::GamePos GetCenterOfHeroes(const std::vector<Helper::Hero::OwnHero> &heroes)
{
    auto center = GW::GamePos{};
    for (const auto &hero : heroes)
    {
        center.x += hero.living->pos.x / static_cast<float>(heroes.size());
        center.y += hero.living->pos.y / static_cast<float>(heroes.size());
    }
    return center;
}
} // namespace

void HeroScatter::Reset()
{
    active = false;
    flags.clear();
    released_flags.clear();
}

void HeroScatter::Release()
{
    active = false;

    for (auto &flag : flags)
    {
        if (!IsFlaggedBySomeoneElse(flag.agent_id))
            Helper::Hero::RemoveFlag(flag.agent_id);

        flag.set_ms = clock();
        released_flags.push_back(flag);
    }
    flags.clear();
}

void HeroScatter::CleanupReleasedFlags()
{
    std::erase_if(released_flags, [](const ScatterFlag &flag) {
        const auto released_since_ms = TIMER_DIFF(flag.set_ms);
        if (released_since_ms < FLAG_LATENCY_MS)
            return false;

        const auto current_flag = Helper::Hero::GetFlag(flag.agent_id);
        if (current_flag && Helper::Hero::IsSameFlag(*current_flag, flag.pos))
        {
            Helper::Hero::RemoveFlag(flag.agent_id);
            return true;
        }

        return released_since_ms > RELEASE_WATCH_MS;
    });
}

bool HeroScatter::IsFlaggedBySomeoneElse(const uint32_t agent_id) const
{
    const auto current_flag = Helper::Hero::GetFlag(agent_id);
    if (!current_flag)
        return false;

    const auto own_flag = std::ranges::find(flags, agent_id, &ScatterFlag::agent_id);
    if (own_flag == flags.end())
        return true;

    return !Helper::Hero::IsSameFlag(*current_flag, own_flag->pos) && TIMER_DIFF(own_flag->set_ms) > FLAG_LATENCY_MS;
}

void HeroScatter::Update(const bool allowed)
{
    if (TIMER_DIFF(last_update_ms) < UPDATE_INTERVAL_MS)
        return;
    last_update_ms = clock();

    CleanupReleasedFlags();

    const auto *me_living = GW::Agents::GetControlledCharacter();
    if (!allowed || !me_living || me_living->GetIsDead() || Helper::Hero::AllHeroesFlagged())
    {
        Release();
        return;
    }

    const auto player_pos = me_living->pos;
    const auto enemies = Helper::Hero::LivingEnemiesInRange(player_pos, GW::Constants::Range::Spellcast);
    if (enemies.empty())
    {
        if (active && TIMER_DIFF(last_enemy_ms) > FIGHT_OVER_MS)
            Release();
        return;
    }
    last_enemy_ms = clock();

    const auto enemy_center = AgentLivingData::ComputeCenterOfMass(enemies);
    if (!active)
    {
        if (!IsFighting())
            return;

        active = true;
        PlaceHeroes(player_pos, enemy_center);
        return;
    }

    const auto fight_moved = Positioning::Distance(player_pos, last_player_pos) > MAX_PLAYER_MOVEMENT ||
                             Positioning::Distance(enemy_center, last_enemy_center) > MAX_ENEMY_MOVEMENT;
    if (fight_moved && TIMER_DIFF(last_placed_ms) > MIN_PLACE_INTERVAL_MS)
        PlaceHeroes(player_pos, enemy_center);
}

void HeroScatter::PlaceHeroes(const GW::GamePos &player_pos, const GW::GamePos &enemy_center)
{
    last_player_pos = player_pos;
    last_enemy_center = enemy_center;
    last_placed_ms = clock();

    auto heroes = Helper::Hero::GetOwnHeroes();
    std::erase_if(heroes, [this](const Helper::Hero::OwnHero &hero) {
        return !hero.living || hero.living->GetIsDead() || GetRow(hero) == Positioning::Row::None ||
               IsFlaggedBySomeoneElse(hero.agent_id);
    });
    if (heroes.empty())
        return;

    const auto player_distance = Positioning::Distance(player_pos, enemy_center);
    const auto behind = player_distance > MIN_DIRECTION_DISTANCE ? player_pos : GetCenterOfHeroes(heroes);
    if (Positioning::Distance(behind, enemy_center) < 1.0F)
        return;

    auto rows = std::vector<Positioning::Row>{};
    for (const auto &hero : heroes)
        rows.push_back(GetRow(hero));

    const auto positions =
        Positioning::ScatterPositions(enemy_center, behind, player_distance, player_pos.zplane, rows);

    for (size_t i = 0; i < heroes.size(); ++i)
    {
        const auto agent_id = heroes.at(i).agent_id;
        const auto is_same_hero = [agent_id](const ScatterFlag &flag) { return flag.agent_id == agent_id; };
        std::erase_if(flags, is_same_hero);
        std::erase_if(released_flags, is_same_hero);

        flags.push_back(ScatterFlag{.agent_id = agent_id, .pos = positions.at(i), .set_ms = clock()});
        Helper::Hero::SetFlag(agent_id, positions.at(i));
    }
}
