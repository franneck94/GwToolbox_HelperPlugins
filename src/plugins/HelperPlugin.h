#pragma once

#include "stl_includes.h"

// Order matters, PluginUtils.h relies on the includes of ToolboxUIPlugin.h
#include <ToolboxUIPlugin.h>

#include <PluginUtils.h>

#include <GWCA/Managers/ChatMgr.h>
#include <GWCA/Utilities/Hook.h>

#include "GameThreadQueue.h"

// Base class of all plugins in this repo, takes care of the load/unload sequence.
//
// gwca.dll is shared between GWToolbox and all plugins, and GWToolbox itself is updated from a GWCA hook. Therefore, a
// plugin must NEVER call GW::Initialize, GW::Terminate, GW::DisableHooks or GW::Hook::Deinitialize, and must not wait
// for GW::Hook::GetInHookCount() to be zero: This stops GWToolbox and freezes the game.
//
// Plugins have to remove all of their own callbacks in SignalTerminate.
class HelperPlugin : public ToolboxUIPlugin
{
public:
    void Initialize(ImGuiContext *ctx, const ImGuiAllocFns fns, const HMODULE toolbox_dll) override
    {
        // Skips ToolboxUIPlugin::Initialize on purpose: Its /tb handler reads missing arguments, "/tb" would crash
        ToolboxPlugin::Initialize(ctx, fns, toolbox_dll);
        GameThreadQueue::Start();
        GW::Chat::CreateCommand(&tb_command_entry, L"tb", OnTbCommand);
    }

    void SignalTerminate() override
    {
        GW::Chat::DeleteCommand(&tb_command_entry, L"tb");
        GameThreadQueue::Stop();
        ToolboxPlugin::SignalTerminate();
    }

    bool CanTerminate() override
    {
        return !GameThreadQueue::HasPendingCalls();
    }

private:
    // Handles: /tb <all|plugins|plugin name> <hide|show|toggle>
    static void __cdecl OnTbCommand(GW::HookStatus *status, const wchar_t *, const int argc, const LPWSTR *argv)
    {
        status->blocked = false;

        auto *instance = ToolboxPluginInstance();
        if (!instance || argc < 3)
            return;

        const auto target = PluginUtils::ToLower(std::wstring{argv[1]});
        const auto action = PluginUtils::ToLower(std::wstring{argv[2]});
        const auto name = PluginUtils::ToLower(PluginUtils::StringToWString(instance->Name()));
        if (target.empty() || (target != L"all" && target != L"plugins" && !name.starts_with(target)))
            return;

        auto *visible = instance->GetVisiblePtr();
        if (action == L"hide")
            *visible = false;
        else if (action == L"show")
            *visible = true;
        else if (action == L"toggle")
            *visible = !*visible;

        if (target == name)
            status->blocked = true;
    }

    GW::HookEntry tb_command_entry;
};
