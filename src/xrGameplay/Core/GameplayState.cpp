#include "StdAfx_g.h"
#include "xrGameplay/Public/GameplayState.h"
// #include "game_cl_base.h"
#include "../game_cl_base.h"

float g_cl_lvInterp = 0.1;
int psLUA_GCSTEP = 100; // 10
int psLUA_GCTIMEOUT = 1000;
u32 ps_lua_gc_method = 1;
int g_cl_save_demo = 0;
s32 lag_simmulator_min_ping = 0;
s32 lag_simmulator_max_ping = 0;
bool g_bDisableAllInput = false;

u32 GameID() { return Game().Type(); }

LPCSTR GameTypeToString(EGameIDs gt, bool bShort)
{
    switch (gt)
    {
    case eGameIDSingle:             return "single";
    case eGameIDDeathmatch:         return (bShort) ? "dm"  : "deathmatch";
    case eGameIDTeamDeathmatch:     return (bShort) ? "tdm" : "teamdeathmatch";
    case eGameIDArtefactHunt:       return (bShort) ? "ah"  : "artefacthunt";
    case eGameIDCaptureTheArtefact: return (bShort) ? "cta" : "capturetheartefact";
    case eGameIDDominationZone:     return (bShort) ? "dz"  : "dominationzone";
    case eGameIDTeamDominationZone: return (bShort) ? "tdz" : "teamdominationzone";
    default: return "---";
    }
}

LPCSTR GameTypeToStringEx(u32 gt, bool bShort)
{
    switch (gt)
    {
    case eGameIDTeamDeathmatch_SoC: gt = eGameIDTeamDeathmatch; break;
    case eGameIDArtefactHunt_SoC: gt = eGameIDArtefactHunt; break;
    }
    return GameTypeToString(static_cast<EGameIDs>(gt), bShort);
}

