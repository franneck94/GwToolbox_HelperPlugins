#pragma once

#include "stl_includes.h"

#include "HelperPlugin.h"

#include <IconsFontAwesome5.h>

#include <GWCA/Constants/Constants.h>
#include <GWCA/Constants/Skills.h>

class SmartSplinter : public HelperPlugin
{
public:
    SmartSplinter() {};
    ~SmartSplinter() {};

    const char *Name() const override
    {
        return "SmartSplinter";
    }

    const char *Icon() const override
    {
        return ICON_FA_CROWN;
    }

    void Initialize(ImGuiContext *, ImGuiAllocFns, HMODULE) override;
    void SignalTerminate() override;
    bool HasSettings() const override
    {
        return true;
    }
    void LoadSettings(const wchar_t *folder) override;
    void SaveSettings(const wchar_t *folder) override;
    void DrawSettings() override;

    void Draw(IDirect3DDevice9 *) override {};
    void Update(float delta) override;

    /* MAIN CYCLE FUNCTIONS */

    bool HeroSmarterSkills_Main();

private:
    struct DisabledSkill
    {
        GW::Constants::HeroID hero_id;
        GW::Constants::SkillID skill_id;
        uint32_t slot;

        bool operator==(const DisabledSkill &) const = default;
    };

    /* INTERNAL FUNCTIONS PROTECTION */

    void ProtectSplinter();
    void DisableWeaponSpells();
    void EnableWeaponSpells();

    bool protect_splinter = true;
    // Skills that were disabled by this plugin and have to be enabled again
    std::vector<DisabledSkill> disabled_skills;
    long last_protect_ms = 0;
};
