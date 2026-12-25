#pragma once

#include "stl_includes.h"

#include <optional>

#include <GWCA/GameContainers/GamePos.h>
#include <GWCA/GameEntities/Agent.h>
#include <GWCA/GameEntities/Skill.h>

namespace GW::Constants
{
enum HeroID : uint32_t;
}

namespace Helper
{
namespace Hero
{
struct OwnHero
{
    uint32_t agent_id = 0U;
    GW::Constants::HeroID hero_id = {};
    uint32_t hero_idx = 0U;                 // Zero based, only counts the heroes of the player
    const GW::AgentLiving *living = nullptr; // Null if not in compass range
};

// All heroes of the player, including those that are not in compass range
std::vector<OwnHero> GetOwnHeroes();

// Slot of the skill, or nothing if the hero does not have it
std::optional<uint32_t> GetSkillSlot(const uint32_t agent_id, const GW::Constants::SkillID skill_id);

bool CanUseSkill(const OwnHero &hero, const GW::Constants::SkillID skill_id);

// The hero uses the skill on the player (or itself, if the skill has no target)
bool UseSkillOnPlayer(const OwnHero &hero, const GW::Constants::SkillID skill_id);

bool IsSameFlag(const GW::GamePos &a, const GW::GamePos &b);

// Nothing if the hero is not flagged individually
std::optional<GW::GamePos> GetFlag(const uint32_t agent_id);

// All heroes are flagged with the common flag
bool AllHeroesFlagged();

void SetFlag(const uint32_t agent_id, const GW::GamePos &pos);

void RemoveFlag(const uint32_t agent_id);

std::vector<GW::AgentLiving *> LivingEnemiesInRange(const GW::GamePos &pos, const float range);
} // namespace Hero
} // namespace Helper
