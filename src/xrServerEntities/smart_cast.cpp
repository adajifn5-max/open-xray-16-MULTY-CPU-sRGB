////////////////////////////////////////////////////////////////////////////
//	Module 		: smart_cast.cpp
//	Created 	: 17.09.2004
//  Modified 	: 17.09.2004
//	Author		: Dmitriy Iassenev
//	Description : Smart dynamic cast
////////////////////////////////////////////////////////////////////////////

// #include "StdAfx.h"
#include "StdAfx_g.h"

#ifndef PURE_DYNAMIC_CAST
#if defined(XRGAME_EXPORTS) || defined(XRGAMEPLAY_EXPORTS)
#include "Include/xrRender/rendervisual.h"
#include "alife_space.h"
// #include "hit.h"
#include "../xrGamePhysics/Hit.h"
#include "actor.h"
// #include "xrGameAI/Monsters/CustomMonster.h"
#include "../xrGameMonsters/CustomMonster.h"
// #include "xrGameAI/Monsters/ai_stalker.h"
#include "../xrGameNPC/ai_stalker.h"
#include "xrUICore/Windows/UIWindow.h"
// #include "customzone.h"
#include "../xrGameWorld/CustomZone.h"
#include "xrGameItems/Weapons/Weapon.h"
#include "cameraeffector.h"
#endif
#include "xrServer_Objects_ALife_Monsters.h"
#endif

#undef SMART_CAST_H
#include "smart_cast.h"
