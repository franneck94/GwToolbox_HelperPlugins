#include "stl_includes.h"

#include <GWCA/Constants/Constants.h>
#include <GWCA/GameEntities/Agent.h>
#include <GWCA/GameEntities/Party.h>
#include <GWCA/Managers/AgentMgr.h>
#include <GWCA/Managers/PartyMgr.h>

#include "DataLivings.h"
#include "Helper.h"
#include "HelperHeroFlags.h"
#include "HelperMaps.h"
#include "HelperPlayer.h"
#include "SmartST.h"
#include "SpiritPlacer.h"
#include "Utils.h"
#include "UtilsPositioning.h"

#include <imgui.h>

namespace
{
bool IsSpiritNeeded(const GW::Constants::SkillID skill_id)
{
    const auto num_enemies =
        Helper::Hero::LivingEnemiesInRange(GetPlayerPos(), GW::Constants::Range::Spellcast + 200.0F).size();

    return num_enemies >= 3 && IsFighting() && !PlayerHasEffect(skill_id);
}

SpiritPlacer::Request CreateRequest(const GW::Constants::SkillID skill_id, const char *name)
{
    return SpiritPlacer::Request{
        .skill_id = skill_id,
        .name = name,
        .is_needed = [skill_id]() { return IsSpiritNeeded(skill_id); },
        .can_hero_help =
            [](const GW::AgentLiving &hero) {
                return GW::GetDistance(hero.pos, GetPlayerPos()) < GW::Constants::Range::Spirit - 100.0F;
            },
        // Everyone within spellcast range + 500 of the player should be inside the spirit range
        .get_position =
            [](const GW::GamePos &hero_pos) {
                return Positioning::SpiritPosition(GetPlayerPos(),
                                                   hero_pos,
                                                   Positioning::MAX_PROTECTION_SPIRIT_DISTANCE);
            },
    };
}

SpiritPlacer &GetSpiritPlacer()
{
    static auto placer = SpiritPlacer{{
        CreateRequest(GW::Constants::SkillID::Shelter, "Shelter"),
        CreateRequest(GW::Constants::SkillID::Union, "Union"),
    }};
    return placer;
}
} // namespace

DLLAPI ToolboxPlugin *ToolboxPluginInstance()
{
    static SmartST instance;
    return &instance;
}

void SmartST::SignalTerminate()
{
    GetSpiritPlacer().Abort();
    HelperPlugin::SignalTerminate();
}

void SmartST::Initialize(ImGuiContext *ctx, const ImGuiAllocFns fns, const HMODULE toolbox_dll)
{
    HelperPlugin::Initialize(ctx, fns, toolbox_dll);

    GW::Chat::WriteChat(GW::Chat::CHANNEL_GWCA1, L"Initialized", L"Smart ST");
}

void SmartST::Update(float)
{
    if (!ValidateData(HelperActivationConditions, true))
    {
        GetSpiritPlacer().Reset();
        return;
    }

    const auto *party_info = GW::PartyMgr::GetPartyInfo();
    if (!party_info || party_info->heroes.size() == 0)
        return;

    HeroSmarterSkills_Main();
}

bool SmartST::HeroSmarterSkills_Main()
{
    if (!IsMapReady() || !IsExplorable())
        return false;

    GetSpiritPlacer().Update();

    return false;
}
