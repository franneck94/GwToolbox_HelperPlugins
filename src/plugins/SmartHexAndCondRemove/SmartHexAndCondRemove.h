#pragma once

#include "stl_includes.h"

#include "HelperPlugin.h"

#include <IconsFontAwesome5.h>

class SmartHexAndCondRemove : public HelperPlugin
{
public:
    SmartHexAndCondRemove() {};
    ~SmartHexAndCondRemove() {};

    const char *Name() const override
    {
        return "Smart Cond and Hex Remove";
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

    /* MAIN CYCLE FUNCTIONS */

    bool HeroSmarterSkills_Main();
};
