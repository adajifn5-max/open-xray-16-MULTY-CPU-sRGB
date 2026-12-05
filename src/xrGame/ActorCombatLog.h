#pragma once

#include "xrCore/xrCore.h"

inline bool ActorCombatLogEnabled()
{
    static const bool enabled =
        strstr(Core.Params, "-actor_combat_log") != nullptr;

    return enabled;
}
