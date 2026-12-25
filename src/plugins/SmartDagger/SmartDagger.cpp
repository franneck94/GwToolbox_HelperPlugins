#include "stl_includes.h"

#include <GWCA/Constants/Constants.h>
#include <GWCA/GameEntities/Agent.h>
#include <GWCA/GameEntities/Skill.h>
#include <GWCA/Managers/AgentMgr.h>
#include <GWCA/Managers/SkillbarMgr.h>
#include <GWCA/Managers/UIMgr.h>

#include "DaggerCombo.h"
#include "Helper.h"
#include "HelperAgents.h"
#include "HelperMaps.h"
#include "HelperPlayer.h"
#include "SmartDagger.h"
#include "Utils.h"

#include <imgui.h>

namespace
{
// Time between the start of an attack and the update of the combo state of the target
constexpr auto MAX_ATTACK_MS = 1'500L;

const GW::Skill *GetDaggerAttack(const GW::Constants::SkillID skill_id)
{
    if (skill_id == GW::Constants::SkillID::No_Skill)
        return nullptr;

    const auto *skill = GW::SkillbarMgr::GetSkillConstantData(skill_id);
    return skill && skill->combo != DaggerCombo::None ? skill : nullptr;
}

void OnKeyDown(GW::HookStatus *status, const GW::UI::Frame *, GW::UI::UIMessage, void *wparam, void *)
{
    const auto *key_action = static_cast<GW::UI::UIPacket::kKeyAction *>(wparam);
    if (!key_action || key_action->gw_key < GW::UI::ControlAction_UseSkill1 ||
        key_action->gw_key > GW::UI::ControlAction_UseSkill8)
        return;

    auto *instance = static_cast<SmartDagger *>(ToolboxPluginInstance());
    if (instance->IsIncorrectCombo(key_action->gw_key - GW::UI::ControlAction_UseSkill1))
        status->blocked = true;
}
} // namespace

DLLAPI ToolboxPlugin *ToolboxPluginInstance()
{
    static SmartDagger instance;
    return &instance;
}

void SmartDagger::Initialize(ImGuiContext *ctx, const ImGuiAllocFns fns, const HMODULE toolbox_dll)
{
    HelperPlugin::Initialize(ctx, fns, toolbox_dll);

    GW::UI::RegisterFrameUIMessageCallback(&KeyDown_Entry, GW::UI::UIMessage::kKeyDown, OnKeyDown);

    GW::Chat::WriteChat(GW::Chat::CHANNEL_GWCA1, L"Initialized", L"SmartDagger");
}

void SmartDagger::SignalTerminate()
{
    GW::UI::RemoveFrameUIMessageCallback(&KeyDown_Entry);
    HelperPlugin::SignalTerminate();
}

void SmartDagger::Update(float)
{
    if (!ValidateData(HelperActivationConditions, true) || !IsExplorable())
        return;

    const auto *me_living = GW::Agents::GetControlledCharacter();
    if (!me_living || !me_living->skill)
        return;

    if (const auto *attack = GetDaggerAttack(static_cast<GW::Constants::SkillID>(me_living->skill)))
        started_attack = {.stage = attack->combo, .target_id = GW::Agents::GetTargetId(), .time_ms = clock()};
}

bool SmartDagger::IsIncorrectCombo(const uint32_t slot)
{
    if (!IsMapReady() || !IsExplorable())
        return false;

    const auto *skillbar = GW::SkillbarMgr::GetPlayerSkillbar();
    const auto *target = GetTargetAsLiving();
    // Without an enemy as target the game selects one by itself, so there is nothing to compare with
    if (!skillbar || slot >= std::size(skillbar->skills) || !target ||
        target->allegiance != GW::Constants::Allegiance::Enemy)
        return false;

    const auto &skillbar_skill = skillbar->skills[slot];
    if (skillbar_skill.skill_id == GW::Constants::SkillID::No_Skill)
        return false;
    const auto *skill = GW::SkillbarMgr::GetSkillConstantData(skillbar_skill.skill_id);
    if (!skill)
        return false;

    const auto attack_is_running =
        started_attack.target_id == target->agent_id && TIMER_DIFF(started_attack.time_ms) < MAX_ATTACK_MS;
    const auto upcoming_stage = attack_is_running ? started_attack.stage : uint32_t{DaggerCombo::None};

    if (!DaggerCombo::CanFollow(skill->combo_req, target->dagger_status, upcoming_stage))
        return true;

    // Allows to queue the next attack before this one hits. Not for an attack that is only queued itself, otherwise the
    // attack after that would replace it in the queue
    const auto starts_now = DaggerCombo::CanFollow(skill->combo_req, target->dagger_status, DaggerCombo::None);
    if (skill->combo != DaggerCombo::None && starts_now && !attack_is_running && skillbar_skill.GetRecharge() == 0)
        started_attack = {.stage = skill->combo, .target_id = target->agent_id, .time_ms = clock()};

    return false;
}
