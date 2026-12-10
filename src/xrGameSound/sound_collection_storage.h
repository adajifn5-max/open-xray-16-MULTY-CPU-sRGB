////////////////////////////////////////////////////////////////////////////
//	Module 		: sound_collection_storage.h
//	Created 	: 13.10.2005
//  Modified 	: 13.10.2005
//	Author		: Dmitriy Iassenev
//	Description : sound collection storage
////////////////////////////////////////////////////////////////////////////

#pragma once

#include "xrGameplay/xrGameplay.h"
#include "xrSound/SoundCollectionStorage.h"

extern XRGAMEPLAY_API CSoundCollectionStorage* g_sound_collection_storage;

void destroy_sound_collection_storage();

IC CSoundCollectionStorage& sound_collection_storage();

#include "sound_collection_storage_inline.h"
