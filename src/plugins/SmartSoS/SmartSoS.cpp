#include "stl_includes.h"

#include <GWCA/Constants/Constants.h>
#include <GWCA/GameEntities/Agent.h>
#include <GWCA/GameEntities/Party.h>
#include <GWCA/Managers/AgentMgr.h>
#include <GWCA/Managers/PartyMgr.h>

#include "DataLivings.h"
#include "Helper.h"
#include "HelperAgents.h"
#include "HelperHeroFlags.h"
#include "HelperMaps.h"
#include "HelperPlayer.h"
#include "SmartSoS.h"
#include "SpiritPlacer.h"
#include "Utils.h"
#include "UtilsPositioning.h"

#include <imgui.h>

namespace
{
std::vector<GW::AgentLiving *> GetEnemiesInAggro()
{
    return Helper::Hero::LivingEnemiesInRange(GetPlayerPos(), GW::Constants::Range::Spellcast);
}

bool AreSpiritsNeeded()
{
    constexpr static auto SOS1_AGENT_ID = uint32_t{4229};
    constexpr static auto SOS2_AGENT_ID = uint32_t{4230};
    constexpr static auto SOS3_AGENT_ID = uint32_t{4231};

    if (!IsFighting() && !CanFight())
        return false;

    const auto num_enemies = GetEnemiesInAggro().size();
    if (num_enemies <= 2U)
        return false;

    const auto spirits_in_range = AgentLivingData::AgentsInRange(GetPlayerPos(),
                                                                 GW::Constants::Allegiance::Spirit_Pet,
                                                                 GW::Constants::Range::Spellcast + 200.0F);
    const auto num_sos_spirits_in_range = static_cast<uint32_t>(FoundSpirit(spirits_in_range, SOS1_AGENT_ID)) +
                                          static_cast<uint32_t>(FoundSpirit(spirits_in_range, SOS2_AGENT_ID)) +
                                          static_cast<uint32_t>(FoundSpirit(spirits_in_range, SOS3_AGENT_ID));

    if (num_enemies > 6U)
        return num_sos_spirits_in_range < 3U;
    if (num_enemies > 4U)
        return num_sos_spirits_in_range < 2U;
    return num_sos_spirits_in_range < 1U;
}

// The attack range of the spirits has to reach the center of the enemy group
std::optional<GW::GamePos> GetSosPosition(const GW::GamePos &hero_pos)
{
    const auto enemies = GetEnemiesInAggro();
    if (enemies.empty())
        return std::nullopt;

    auto center = AgentLivingData::ComputeCenterOfMass(enemies);
    center.zplane = GetPlayerPos().zplane;

    return Positioning::SpiritPosition(center, hero_pos, Positioning::SOS_ATTACK_RANGE);
}

SpiritPlacer &GetSpiritPlacer()
{
    static auto placer = SpiritPlacer{{
        SpiritPlacer::Request{
            .skill_id = GW::Constants::SkillID::Signet_of_Spirits,
            .name = "SoS",
            .is_needed = AreSpiritsNeeded,
            .can_hero_help =
                [](const GW::AgentLiving &hero) {
                    return GW::GetDistance(hero.pos, GetPlayerPos()) < GW::Constants::Range::Spellcast;
                },
            .get_position = GetSosPosition,
        },
    }};
    return placer;
}
} // namespace

DLLAPI ToolboxPlugin *ToolboxPluginInstance()
{
    static SmartSoS instance;
    return &instance;
}

void SmartSoS::SignalTerminate()
{
    GetSpiritPlacer().Abort();
    HelperPlugin::SignalTerminate();
}

void SmartSoS::Initialize(ImGuiContext *ctx, const ImGuiAllocFns fns, const HMODULE toolbox_dll)
{
    HelperPlugin::Initialize(ctx, fns, toolbox_dll);

    GW::Chat::WriteChat(GW::Chat::CHANNEL_GWCA1, L"Initialized", L"Smart SoS");
}

void SmartSoS::Update(float)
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

bool SmartSoS::HeroSmarterSkills_Main()
{
    if (!IsMapReady() || !IsExplorable())
        return false;

    GetSpiritPlacer().Update();

    return false;
}
