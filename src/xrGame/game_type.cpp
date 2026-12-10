// #include "StdAfx.h"
#include "StdAfx_g.h"
#include "game_type.h"
// #include "Level.h"
#include "../xrGameWorld/Level.h"

bool OnServer() noexcept
{
    return g_pGameLevel != nullptr ? Level().IsServer() : false;
}

bool OnClient() noexcept
{
    return g_pGameLevel != nullptr ? Level().IsClient() : false;
}

bool IsGameTypeSingle() noexcept
{
    return g_pGamePersistent->GameType() == eGameIDSingle;
}
