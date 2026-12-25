#pragma once

#include "stl_includes.h"

#include "HelperPlugin.h"

#include <IconsFontAwesome5.h>

#include <GWCA/Utilities/Hook.h>

class SmartDagger : public HelperPlugin
{
public:
    SmartDagger() {};
    ~SmartDagger() {};

    const char *Name() const override
    {
        return "SmartDagger";
    }

    const char *Icon() const override
    {
        return ICON_FA_CROWN;
    }

    void Initialize(ImGuiContext *, ImGuiAllocFns, HMODULE) override;
    void SignalTerminate() override;
    bool HasSettings() const override
    {
        return false;
    }
    void LoadSettings(const wchar_t *) override {}
    void SaveSettings(const wchar_t *) override {}

    void Draw(IDirect3DDevice9 *) override {};
    void Update(float delta) override;

    // Returns true if the skill in the slot cannot follow the last dagger attack on the target
    bool IsIncorrectCombo(const uint32_t slot);

private:
    struct StartedAttack
    {
        uint32_t stage = 0U;
        uint32_t target_id = 0U;
        long time_ms = 0;
    };

    // Last dagger attack that was started by the player, it might not have hit yet
    StartedAttack started_attack;

    GW::HookEntry KeyDown_Entry;
};
