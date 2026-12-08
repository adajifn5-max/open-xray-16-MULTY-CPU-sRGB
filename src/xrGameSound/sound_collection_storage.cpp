////////////////////////////////////////////////////////////////////////////
//	Module 		: sound_collection_storage.cpp
//	Created 	: 13.10.2005
//  Modified 	: 13.10.2005
//	Author		: Dmitriy Iassenev
//	Description : sound collection storage
////////////////////////////////////////////////////////////////////////////

// #include "StdAfx.h"
#include "StdAfx_g.h"
#include "sound_collection_storage.h"
#include "xrCore/SoundProfileLite.h"

CSoundCollectionStorage* g_sound_collection_storage = 0;

void destroy_sound_collection_storage()
{
    if (g_sound_collection_storage)
    {
        SoundProfileLite::PlayerAdd().Report("CSoundPlayer::add");
        SoundProfileLite::PlayerEntries().Report("NPC sound entries");
    }
    xr_delete(g_sound_collection_storage);
}
