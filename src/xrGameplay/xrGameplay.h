#pragma once

#include "Common/Platform.hpp"

#ifdef XRAY_STATIC_BUILD
#    define XRGAMEPLAY_API
#else
#    ifdef XRGAMEPLAY_EXPORTS
#        define XRGAMEPLAY_API XR_EXPORT
#    else
#        define XRGAMEPLAY_API XR_IMPORT
#    endif
#endif

namespace Gameplay
{
XRGAMEPLAY_API void InitializeImGuiContext();
}

XRGAMEPLAY_API void init_game_globals();
XRGAMEPLAY_API void clean_game_globals();
