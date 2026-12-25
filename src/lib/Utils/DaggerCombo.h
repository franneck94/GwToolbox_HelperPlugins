#pragma once

#include <cstdint>

// Rules of the dagger attack chain, does not access the game
namespace DaggerCombo
{
// Values of GW::Skill::combo and GW::AgentLiving::dagger_status
enum Stage : uint32_t
{
    None = 0,
    Lead = 1,
    OffHand = 2,
    Dual = 3,
};

// Bits of GW::Skill::combo_req. Other bits are no combo requirements, e.g. 16 = the target has to be hexed
enum Requirement : uint32_t
{
    FollowsDual = 1,
    FollowsLead = 2,
    FollowsOffHand = 4,
    AnyRequirement = FollowsDual | FollowsLead | FollowsOffHand,
};

constexpr uint32_t RequirementFulfilledBy(const uint32_t stage)
{
    switch (stage)
    {
    case Lead:
        return FollowsLead;
    case OffHand:
        return FollowsOffHand;
    case Dual:
        return FollowsDual;
    default:
        return 0U;
    }
}

// target_stage: Last attack that hit the target
// upcoming_stage: Attack that is executed right now and will hit before the next skill gets used, None if there is none
constexpr bool CanFollow(const uint32_t combo_req, const uint32_t target_stage, const uint32_t upcoming_stage)
{
    const auto required = combo_req & AnyRequirement;
    if (!required)
        return true;

    return (required & (RequirementFulfilledBy(target_stage) | RequirementFulfilledBy(upcoming_stage))) != 0U;
}
} // namespace DaggerCombo
