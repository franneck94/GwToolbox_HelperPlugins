#include "stl_includes.h"

#include <GWCA/Constants/Constants.h>
#include <GWCA/Managers/SkillbarMgr.h>

#include "GameThreadQueue.h"
#include "Logger.h"
#include "SpiritPlacer.h"
#include "Utils.h"
#include "UtilsPositioning.h"

namespace
{
constexpr auto UPDATE_INTERVAL_MS = 100L;
constexpr auto MAX_WALKING_MS = 5'000L;
// The player is not attacking or casting in every single frame of a fight
constexpr auto NOT_NEEDED_GRACE_MS = 1'500L;
constexpr auto MIN_FLAG_INTERVAL_MS = 750L;
constexpr auto FLAG_LATENCY_MS = 1'000L;
constexpr auto CAST_LATENCY_MS = 750L;
constexpr auto RETRY_MS = 1'500L;
constexpr auto MAX_POSITION_DRIFT = 250.0F;
} // namespace

void SpiritPlacer::Reset()
{
    state = State::Idle;
    hero_agent_id = 0U;
    own_flag = std::nullopt;
    previous_flag = std::nullopt;
    blocked_until.clear();
}

void SpiritPlacer::Abort()
{
    if (own_flag)
    {
        const auto current_flag = Helper::Hero::GetFlag(hero_agent_id);
        const auto is_own_flag = current_flag && Helper::Hero::IsSameFlag(*current_flag, *own_flag);
        const auto flag_may_be_delayed = TIMER_DIFF(last_flag_ms) < FLAG_LATENCY_MS;

        // Otherwise, someone else changed the flag in the meantime, so leave it alone
        if (is_own_flag || flag_may_be_delayed)
        {
            if (previous_flag)
                Helper::Hero::SetFlag(hero_agent_id, *previous_flag);
            else
                Helper::Hero::RemoveFlag(hero_agent_id);
        }
    }

    state = State::Idle;
    hero_agent_id = 0U;
    own_flag = std::nullopt;
    previous_flag = std::nullopt;
}

void SpiritPlacer::Update()
{
    if (TIMER_DIFF(last_update_ms) < UPDATE_INTERVAL_MS)
        return;
    last_update_ms = clock();

    switch (state)
    {
    case State::Idle:
        StartNextRequest();
        break;
    case State::Walking:
        ContinueWalking();
        break;
    case State::Casting:
        if (clock() >= cast_done_ms)
            Abort();
        break;
    }
}

void SpiritPlacer::StartNextRequest()
{
    const auto heroes = Helper::Hero::GetOwnHeroes();

    for (size_t idx = 0; idx < requests.size(); ++idx)
    {
        const auto &request = requests.at(idx);
        if (clock() < blocked_until[request.skill_id] || !request.is_needed())
            continue;

        for (const auto &hero : heroes)
        {
            if (!Helper::Hero::CanUseSkill(hero, request.skill_id) || !request.can_hero_help(*hero.living))
                continue;

            request_idx = idx;
            hero_agent_id = hero.agent_id;

            const auto position = request.get_position(hero.living->pos);
            // The common flag means that the player wants the heroes to stay there
            if (!position || Helper::Hero::AllHeroesFlagged())
            {
                Cast(hero);
                return;
            }

            previous_flag = Helper::Hero::GetFlag(hero.agent_id);
            started_walking_ms = clock();
            last_needed_ms = clock();
            state = State::Walking;
            WalkTo(*position);
            return;
        }
    }
}

void SpiritPlacer::ContinueWalking()
{
    const auto &request = requests.at(request_idx);

    if (request.is_needed())
        last_needed_ms = clock();

    const auto heroes = Helper::Hero::GetOwnHeroes();
    const auto hero = std::ranges::find(heroes, hero_agent_id, &Helper::Hero::OwnHero::agent_id);
    if (hero == heroes.end() || !Helper::Hero::CanUseSkill(*hero, request.skill_id) ||
        TIMER_DIFF(last_needed_ms) > NOT_NEEDED_GRACE_MS)
    {
        blocked_until[request.skill_id] = clock() + RETRY_MS;
        Abort();
        return;
    }

    const auto position = request.get_position(hero->living->pos);
    if (!position || TIMER_DIFF(started_walking_ms) > MAX_WALKING_MS)
    {
        Cast(*hero);
        return;
    }

    if (own_flag && Positioning::Distance(*position, *own_flag) > MAX_POSITION_DRIFT &&
        TIMER_DIFF(last_flag_ms) > MIN_FLAG_INTERVAL_MS)
        WalkTo(*position);
}

void SpiritPlacer::WalkTo(const GW::GamePos &pos)
{
    own_flag = pos;
    last_flag_ms = clock();
    Helper::Hero::SetFlag(hero_agent_id, pos);
}

void SpiritPlacer::Cast(const Helper::Hero::OwnHero &hero)
{
    const auto &request = requests.at(request_idx);

    if (Helper::Hero::UseSkillOnPlayer(hero, request.skill_id))
        Log::Info("Casted %s.", request.name);

    const auto *skill_data = GW::SkillbarMgr::GetSkillConstantData(request.skill_id);
    const auto activation_ms = skill_data ? static_cast<long>(skill_data->activation * 1'000.0F) : 0L;

    // The hero has to stay at the flag until the spirits are there
    cast_done_ms = clock() + activation_ms + CAST_LATENCY_MS;
    blocked_until[request.skill_id] = cast_done_ms + RETRY_MS;
    state = State::Casting;
}
