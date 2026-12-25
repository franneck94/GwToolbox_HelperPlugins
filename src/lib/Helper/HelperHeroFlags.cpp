#include "stl_includes.h"

#include <GWCA/Constants/Constants.h>
#include <GWCA/Context/GameContext.h>
#include <GWCA/Context/WorldContext.h>
#include <GWCA/GameEntities/Agent.h>
#include <GWCA/GameEntities/Hero.h>
#include <GWCA/GameEntities/Party.h>
#include <GWCA/GameEntities/Skill.h>
#include <GWCA/Managers/AgentMgr.h>
#include <GWCA/Managers/PartyMgr.h>
#include <GWCA/Managers/SkillbarMgr.h>
#include <GWCA/Managers/UIMgr.h>

#include "DataLivings.h"
#include "GameThreadQueue.h"
#include "HelperHeroFlags.h"
#include "HelperSkill.h"
#include "UtilsPositioning.h"

namespace
{
constexpr auto MAX_NUM_HEROES = 7U;

const GW::WorldContext *GetWorld()
{
    const auto *game = GW::GetGameContext();
    return game ? game->world : nullptr;
}

bool IsFlagSet(const float x, const float y)
{
    return std::isfinite(x) && std::isfinite(y) && (x != 0.0F || y != 0.0F);
}

// FlagHero expects the one based position in the party, not the agent id
uint32_t GetHeroNumber(const uint32_t agent_id)
{
    const auto *const party_info = GW::PartyMgr::GetPartyInfo();
    if (!agent_id || !party_info || !party_info->heroes.valid())
        return 0U;

    for (auto number = 1U; number <= party_info->heroes.size(); ++number)
    {
        if (GW::Agents::GetHeroAgentID(number) == agent_id)
            return number;
    }

    return 0U;
}
} // namespace

namespace Helper
{
namespace Hero
{
std::vector<OwnHero> GetOwnHeroes()
{
    const auto *me_living = GW::Agents::GetControlledCharacter();
    const auto *const party_info = GW::PartyMgr::GetPartyInfo();
    if (!me_living || !party_info || !party_info->heroes.valid())
        return {};

    auto heroes = std::vector<OwnHero>{};
    for (const auto &hero : party_info->heroes)
    {
        if (!hero.agent_id || hero.owner_player_id != me_living->login_number)
            continue;

        const auto *agent = GW::Agents::GetAgentByID(hero.agent_id);
        heroes.push_back(OwnHero{.agent_id = hero.agent_id,
                                 .hero_id = hero.hero_id,
                                 .hero_idx = static_cast<uint32_t>(heroes.size()),
                                 .living = agent ? agent->GetAsAgentLiving() : nullptr});
    }

    return heroes;
}

std::optional<uint32_t> GetSkillSlot(const uint32_t agent_id, const GW::Constants::SkillID skill_id)
{
    const auto *skillbar = GetAgentSkillbar(agent_id);
    if (!skillbar)
        return std::nullopt;

    for (auto slot = 0U; slot < std::size(skillbar->skills); ++slot)
    {
        if (skillbar->skills[slot].skill_id == skill_id)
            return slot;
    }

    return std::nullopt;
}

bool CanUseSkill(const OwnHero &hero, const GW::Constants::SkillID skill_id)
{
    if (!hero.living || hero.living->GetIsDead() || hero.living->GetIsKnockedDown())
        return false;

    const auto slot = GetSkillSlot(hero.agent_id, skill_id);
    const auto *skill_data = GW::SkillbarMgr::GetSkillConstantData(skill_id);
    if (!slot || !skill_data)
        return false;

    const auto energy = static_cast<uint32_t>(hero.living->energy * static_cast<float>(hero.living->max_energy));
    return GetAgentSkillbar(hero.agent_id)->skills[*slot].GetRecharge() == 0 && energy >= skill_data->GetEnergyCost();
}

bool UseSkillOnPlayer(const OwnHero &hero, const GW::Constants::SkillID skill_id)
{
    constexpr static auto first_skill_actions = std::array<GW::UI::ControlAction, MAX_NUM_HEROES>{
        GW::UI::ControlAction_Hero1Skill1,
        GW::UI::ControlAction_Hero2Skill1,
        GW::UI::ControlAction_Hero3Skill1,
        GW::UI::ControlAction_Hero4Skill1,
        GW::UI::ControlAction_Hero5Skill1,
        GW::UI::ControlAction_Hero6Skill1,
        GW::UI::ControlAction_Hero7Skill1,
    };

    const auto slot = GetSkillSlot(hero.agent_id, skill_id);
    if (!slot || hero.hero_idx >= first_skill_actions.size())
        return false;

    const auto action =
        static_cast<GW::UI::ControlAction>(static_cast<uint32_t>(first_skill_actions.at(hero.hero_idx)) + *slot);

    GameThreadQueue::Enqueue([action]() {
        const auto player_id = GW::Agents::GetControlledCharacterId();
        const auto target_id = GW::Agents::GetTargetId();
        const auto change_target = player_id && target_id != player_id;

        if (change_target)
            GW::Agents::ChangeTarget(player_id);
        GW::UI::Keypress(action);
        if (change_target && target_id)
            GW::Agents::ChangeTarget(target_id);
    });

    return true;
}

bool IsSameFlag(const GW::GamePos &a, const GW::GamePos &b)
{
    return Positioning::Distance(a, b) < 10.0F;
}

std::optional<GW::GamePos> GetFlag(const uint32_t agent_id)
{
    const auto *world = GetWorld();
    if (!world || !world->hero_flags.valid())
        return std::nullopt;

    for (const auto &hero_flag : world->hero_flags)
    {
        if (hero_flag.agent_id == agent_id && IsFlagSet(hero_flag.flag.x, hero_flag.flag.y))
            return GW::GamePos{hero_flag.flag};
    }

    return std::nullopt;
}

bool AllHeroesFlagged()
{
    const auto *world = GetWorld();
    return world && IsFlagSet(world->all_flag.x, world->all_flag.y);
}

void SetFlag(const uint32_t agent_id, const GW::GamePos &pos)
{
    GameThreadQueue::EnqueueCleanup([agent_id, pos]() {
        if (const auto number = GetHeroNumber(agent_id))
            GW::PartyMgr::FlagHero(number, pos);
    });
}

void RemoveFlag(const uint32_t agent_id)
{
    GameThreadQueue::EnqueueCleanup([agent_id]() {
        if (const auto number = GetHeroNumber(agent_id))
            GW::PartyMgr::UnflagHero(number);
    });
}

std::vector<GW::AgentLiving *> LivingEnemiesInRange(const GW::GamePos &pos, const float range)
{
    auto enemies = AgentLivingData::AgentsInRange(pos, GW::Constants::Allegiance::Enemy, range);
    std::erase_if(enemies, [](const GW::AgentLiving *enemy) { return enemy->GetIsDead(); });
    return enemies;
}
} // namespace Hero
} // namespace Helper
