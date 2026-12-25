#pragma once

#include "stl_includes.h"

#include <ctime>
#include <optional>

#include <GWCA/GameEntities/Agent.h>
#include <GWCA/GameEntities/Skill.h>

#include "HelperHeroFlags.h"

// Lets a hero walk to a good position before it creates its spirits, and sends it back afterwards.
// Works on one skill at a time. If the hero cannot reach the position in time, the skill is used anyway
class SpiritPlacer
{
public:
    struct Request
    {
        GW::Constants::SkillID skill_id;
        const char *name;
        std::function<bool()> is_needed;
        std::function<bool(const GW::AgentLiving &hero)> can_hero_help;
        // Where the hero has to go to, nothing if it is already at a good position
        std::function<std::optional<GW::GamePos>(const GW::GamePos &hero_pos)> get_position;
    };

    explicit SpiritPlacer(std::vector<Request> _requests) : requests(std::move(_requests)) {};

    // Call every frame
    void Update();

    // Stop and send the hero back
    void Abort();

    // Forget everything, e.g. after a map change
    void Reset();

private:
    enum class State
    {
        Idle,
        Walking,
        Casting,
    };

    void StartNextRequest();
    void ContinueWalking();
    void WalkTo(const GW::GamePos &pos);
    void Cast(const Helper::Hero::OwnHero &hero);

    std::vector<Request> requests;
    std::map<GW::Constants::SkillID, clock_t> blocked_until = {};

    State state = State::Idle;
    size_t request_idx = 0U;
    uint32_t hero_agent_id = 0U;
    std::optional<GW::GamePos> own_flag = std::nullopt;
    std::optional<GW::GamePos> previous_flag = std::nullopt;
    clock_t last_update_ms = 0;
    clock_t started_walking_ms = 0;
    clock_t last_flag_ms = 0;
    clock_t last_needed_ms = 0;
    clock_t cast_done_ms = 0;
};
