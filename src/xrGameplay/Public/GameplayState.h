#pragma once

#include "xrGameplay/xrGameplay.h"

class CActor;
class CObjectFactory;
class player_hud;
class CSoundCollectionStorage;
class CStalkerAnimationDataStorage;
class CStalkerVelocityHolder;
class CUISequencer;

extern XRGAMEPLAY_API float g_cl_lvInterp;
extern XRGAMEPLAY_API int psLUA_GCSTEP;
extern XRGAMEPLAY_API int psLUA_GCTIMEOUT;
extern XRGAMEPLAY_API u32 ps_lua_gc_method;
extern XRGAMEPLAY_API int g_cl_save_demo;
extern XRGAMEPLAY_API s32 lag_simmulator_min_ping;
extern XRGAMEPLAY_API s32 lag_simmulator_max_ping;
extern XRGAMEPLAY_API bool g_bDisableAllInput;
extern XRGAMEPLAY_API CActor* g_actor;
extern XRGAMEPLAY_API CObjectFactory* g_object_factory;
extern XRGAMEPLAY_API player_hud* g_player_hud;
extern XRGAMEPLAY_API CSoundCollectionStorage* g_sound_collection_storage;
extern XRGAMEPLAY_API CStalkerAnimationDataStorage* g_stalker_animation_data_storage;
extern XRGAMEPLAY_API CStalkerVelocityHolder* g_stalker_velocity_holder;
extern XRGAMEPLAY_API CUISequencer* g_tutorial;
extern XRGAMEPLAY_API CUISequencer* g_tutorial2;
extern XRGAMEPLAY_API bool g_b_ClearGameCaptions;
extern XRGAMEPLAY_API bool g_block_pause;
extern XRGAMEPLAY_API int g_dwEventDelay;
extern XRGAMEPLAY_API float g_fTimeFactor;
extern XRGAMEPLAY_API int g_keypress_on_start;
extern XRGAMEPLAY_API Flags32 g_mt_config;
extern XRGAMEPLAY_API float g_separate_factor;
extern XRGAMEPLAY_API float g_separate_radius;
extern XRGAMEPLAY_API BOOL g_SV_Disable_Auth_Check;
extern XRGAMEPLAY_API pcstr map_ver_string;
extern XRGAMEPLAY_API Flags32 psActorFlags;
extern XRGAMEPLAY_API Flags32 psAI_Flags;

#ifdef DEBUG
extern XRGAMEPLAY_API Flags32 dbg_net_Draw_Flags;
#endif
