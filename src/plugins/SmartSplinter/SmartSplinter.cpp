#include "stl_includes.h"

#include <GWCA/Constants/Constants.h>
#include <GWCA/GameEntities/Agent.h>
#include <GWCA/GameEntities/Party.h>
#include <GWCA/Managers/AgentMgr.h>
#include <GWCA/Managers/PartyMgr.h>
#include <GWCA/Managers/SkillbarMgr.h>

#include "DataLivings.h"
#include "Helper.h"
#include "GameThreadQueue.h"
#include "HelperHero.h"
#include "HelperHeroFlags.h"
#include "HelperMaps.h"
#include "HelperPlayer.h"
#include "HelperSkill.h"
#include "SmartSplinter.h"
#include "Utils.h"

#include <imgui.h>

namespace
{
// Below that, any other weapon spell (e.g. a healing one) is more important than splinter weapon
constexpr auto MIN_PLAYER_HP = 0.15F;

bool PlayerIsLow()
{
    const auto *me_living = GW::Agents::GetControlledCharacter();
    return me_living && me_living->hp < MIN_PLAYER_HP;
}

// The effect only appears after the cast. Without this check, the next hero would start to cast in the meantime
bool SplinterIsBeingCasted()
{
    constexpr static auto effect_latency_ms = 1'000L;
    static auto last_cast_ms = clock() - effect_latency_ms;

    for (const auto &hero : Helper::Hero::GetOwnHeroes())
    {
        if (hero.living && hero.living->skill == static_cast<uint16_t>(GW::Constants::SkillID::Splinter_Weapon))
        {
            last_cast_ms = clock();
            break;
        }
    }

    return TIMER_DIFF(last_cast_ms) < effect_latency_ms;
}

bool UseSplinterOnPlayer()
{
    constexpr static auto skill_id = GW::Constants::SkillID::Splinter_Weapon;
    constexpr static auto skill_class = GW::Constants::Profession::Ritualist;
    constexpr static auto wait_ms = 1000UL;
    constexpr static auto target_logic = Helper::Hero::TargetLogic::NO_TARGET;
    constexpr static auto ignore_effect_agent_id = true;
    constexpr static auto check_for_effect = true;

    // Has to be checked every frame, to not miss the end of the cast
    if (SplinterIsBeingCasted() || PlayerIsLow())
        return false;

    auto player_conditions = []() {
        const auto player_pos = GetPlayerPos();
        const auto num_enemies_at_player = AgentLivingData::NumAgentsInRange(player_pos,
                                                                             GW::Constants::Allegiance::Enemy,
                                                                             GW::Constants::Range::Nearby);

        const auto player_is_melee_attacking = HoldsMeleeWeapon();
        const auto player_is_melee_class = IsMeleeClass;

        return num_enemies_at_player >= 2 && player_is_melee_attacking && player_is_melee_class;
    };

    const auto hero_conditions = [](const GW::AgentLiving *hero_living) {
        if (!hero_living)
            return false;

        const auto player_pos = GetPlayerPos();
        const auto dist = GW::GetDistance(hero_living->pos, player_pos);

        return dist < GW::Constants::Range::Spellcast && hero_living->energy > 0.25F;
    };

    return Helper::Hero::HeroUseSkill_Main(skill_id,
                                           skill_class,
                                           "Splinter",
                                           player_conditions,
                                           hero_conditions,
                                           wait_ms,
                                           target_logic,
                                           ignore_effect_agent_id,
                                           check_for_effect);
}

bool IsWeaponSpell(const GW::Constants::SkillID skill_id)
{
    if (skill_id == GW::Constants::SkillID::No_Skill)
        return false;

    const auto *skill_data = GW::SkillbarMgr::GetSkillConstantData(skill_id);
    return skill_data && skill_data->type == GW::Constants::SkillType::WeaponSpell;
}
} // namespace

DLLAPI ToolboxPlugin *ToolboxPluginInstance()
{
    static SmartSplinter instance;
    return &instance;
}

void SmartSplinter::SignalTerminate()
{
    EnableWeaponSpells();
    HelperPlugin::SignalTerminate();
}

void SmartSplinter::Initialize(ImGuiContext *ctx, const ImGuiAllocFns fns, const HMODULE toolbox_dll)
{
    HelperPlugin::Initialize(ctx, fns, toolbox_dll);

    GW::Chat::WriteChat(GW::Chat::CHANNEL_GWCA1, L"Initialized", L"SmartSplinter");
}

void SmartSplinter::LoadSettings(const wchar_t *folder)
{
    HelperPlugin::LoadSettings(folder);
    LoadSetting(VAR_NAME(protect_splinter), protect_splinter);
}

void SmartSplinter::SaveSettings(const wchar_t *folder)
{
    SaveSetting(VAR_NAME(protect_splinter), protect_splinter);
    HelperPlugin::SaveSettings(folder);
}

void SmartSplinter::DrawSettings()
{
    ImGui::Checkbox("Protect splinter weapon on the player", &protect_splinter);
    ImGui::TextWrapped("While you have splinter weapon and at least 15%% health, all weapon spells of your ritualist "
                       "heroes are disabled in the hero window, such that they do not replace it. "
                       "They also will not use them on other party members during that time.");
}

void SmartSplinter::ProtectSplinter()
{
    constexpr static auto interval_ms = 250L;

    if (TIMER_DIFF(last_protect_ms) < interval_ms)
        return;
    last_protect_ms = clock();

    const auto has_splinter = PlayerHasEffect(GW::Constants::SkillID::Splinter_Weapon, true);
    if (protect_splinter && IsExplorable() && has_splinter && !PlayerIsLow())
        DisableWeaponSpells();
    else
        EnableWeaponSpells();
}

void SmartSplinter::DisableWeaponSpells()
{
    for (const auto &hero : Helper::Hero::GetOwnHeroes())
    {
        const auto *skillbar = GetAgentSkillbar(hero.agent_id);
        if (!skillbar)
            continue;

        for (auto slot = 0U; slot < std::size(skillbar->skills); ++slot)
        {
            const auto skill_id = skillbar->skills[slot].skill_id;
            const auto disabled_by_player = ((skillbar->disabled >> slot) & 1U) != 0U;
            const auto entry = DisabledSkill{.hero_id = hero.hero_id, .skill_id = skill_id, .slot = slot};
            if (disabled_by_player || !IsWeaponSpell(skill_id) ||
                std::ranges::find(disabled_skills, entry) != disabled_skills.end())
                continue;

            disabled_skills.push_back(entry);
            GameThreadQueue::EnqueueCleanup([agent_id = hero.agent_id, slot]() {
                GW::PartyMgr::SetHeroSkillDisabled(agent_id, slot, true);
            });
        }
    }
}

void SmartSplinter::EnableWeaponSpells()
{
    if (disabled_skills.empty())
        return;

    // The agent ids change with the map, therefore find the heroes by their hero id.
    // Skills of heroes that are not in the party right now are enabled as soon as they are back
    for (const auto &hero : Helper::Hero::GetOwnHeroes())
    {
        const auto *skillbar = GetAgentSkillbar(hero.agent_id);
        if (!skillbar)
            continue;

        std::erase_if(disabled_skills, [&hero, skillbar](const DisabledSkill &entry) {
            if (entry.hero_id != hero.hero_id)
                return false;

            // Otherwise, the player changed the build in the meantime
            if (skillbar->skills[entry.slot].skill_id == entry.skill_id)
            {
                GameThreadQueue::EnqueueCleanup([agent_id = hero.agent_id, slot = entry.slot]() {
                    GW::PartyMgr::SetHeroSkillDisabled(agent_id, slot, false);
                });
            }
            return true;
        });
    }
}

void SmartSplinter::Update(float)
{
    if (!ValidateData(HelperActivationConditions, true))
        return;

    const auto *party_info = GW::PartyMgr::GetPartyInfo();
    if (!party_info || party_info->heroes.size() == 0)
        return;

    ProtectSplinter();
    HeroSmarterSkills_Main();
}

bool SmartSplinter::HeroSmarterSkills_Main()
{
    if (!IsMapReady() || !IsExplorable())
        return false;

    UseSplinterOnPlayer();

    return false;
}
