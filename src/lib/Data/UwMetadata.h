#pragma once

#include "stl_includes.h"

#include <GWCA/GameEntities/Agent.h>
#include <GWCA/Packets/StoC.h>
#include <GWCA/Utilities/Hook.h>

#include "ActionsBase.h"
#include "HelperPlayer.h"

class UwMetadata
{
public:
    UwMetadata() {};
    ~UwMetadata() {};

    void Initialize();
    void Terminate();

    GW::HookEntry MapLoaded_Entry;
    bool load_cb_triggered = false;

    GW::HookEntry ObjectiveDone_Entry;
    uint32_t num_finished_objectives = 0U;

    GW::HookEntry SendChat_Entry;
    bool lt_is_ready = false;
    bool emo_is_ready = false;
    bool db_is_ready = false;
};
