////////////////////////////////////////////////////////////////////////////
//	Module 		: sound_collection_storage.cpp
//	Created 	: 13.10.2005
//  Modified 	: 13.10.2005
//	Author		: Dmitriy Iassenev
//	Description : sound collection storage
////////////////////////////////////////////////////////////////////////////

// #include "StdAfx.h"
#include "stdafx_s.h"
#include "xrCore/StutterProfile.h"
#include "SoundCollectionStorage.h"
#include "xrSound/SoundCatalog.h"
#include "Common/object_broker.h"
#include "xrCore/SoundProfileLite.h"

/*class collection_predicate
{
private:
    typedef CSoundCollectionStorage::CSoundCollectionParams CSoundCollectionParams;
    typedef CSoundCollectionStorage::SOUND_COLLECTION_PAIR SOUND_COLLECTION_PAIR;

private:
    const CSoundCollectionParams* m_params;

public:
    IC collection_predicate(const CSoundCollectionParams& params) { m_params = &params; }
    IC bool operator()(const SOUND_COLLECTION_PAIR& pair) const { return (*m_params == pair.first); }
};*/

//CSoundCollectionStorage::~CSoundCollectionStorage() { delete_data(m_objects); }
CSoundCollectionStorage::~CSoundCollectionStorage()
{
    SoundProfileLite::Collections().Report("Sound collections");

    //delete_data(m_objects);
    m_pending.clear();
    m_objects.clear();
}

CollectionHandle
CSoundCollectionStorage::object(const CSoundCollectionParams& params)
{
    VERIFY(std::this_thread::get_id() == m_ownerThreadId);

    XR_STUTTER_DISABLED_SCOPE(Phase, "SoundCollections::lookup", params.m_sound_prefix.c_str(), m_objects.size());
    const auto found = m_objects.find(params);
    if (found != m_objects.end())
    {
        SoundProfileLite::Collections().Hit();
        return found->second;
    }

    SoundProfileLite::Collections().Miss();

    auto entry = std::make_shared<CSoundCollectionEntry>(params);
    {
        XR_STUTTER_DISABLED_SCOPE(Phase, "SoundCollections::variants", params.m_sound_prefix.c_str(), params.m_max_count);
        SoundCatalogCollectVariants(params.m_sound_player_prefix.c_str(), params.m_sound_prefix.c_str(),
            params.m_max_count, entry->files);
    }

    m_objects.emplace(params, entry);
    m_pending.push_back(entry);

    return entry;

/*const CSoundCollectionStorage::SOUND_COLLECTION_PAIR& CSoundCollectionStorage::object(
    const CSoundCollectionParams& params)
{
    #ifdef DEBUG
VERIFY(std::this_thread::get_id() == m_ownerThreadId);
#endif
    OBJECTS::const_iterator I =
        std::find_if(
            m_objects.begin(),
            m_objects.end(),
            collection_predicate(params));

    if (I != m_objects.end())
    {
        SoundProfileLite::Collections().Hit();
        return *I;
    }

    SoundProfileLite::Collections().Miss();

    return m_objects.emplace_back(
        params,
        xr_new<CSoundCollection>(params));*/



    /*OBJECTS::const_iterator I = std::find_if(m_objects.begin(), m_objects.end(), collection_predicate(params));
    if (I != m_objects.end())
        return (*I);

    return m_objects.emplace_back(params, xr_new<CSoundCollection>(params));*/
}
void CSoundCollectionStorage::update(u32 frame)
{

    // Відкладаємо створення звукових колекцій,
// якщо в цьому або попередньому кадрі був Spawn.
if (m_lastSpawnFrame != u32(-1) &&
    frame - m_lastSpawnFrame <= 1)
{
    return;
}


    VERIFY(std::this_thread::get_id() == m_ownerThreadId);

    constexpr u32 frameInterval = 2;
    if (m_hasProcessedFrame && u32(frame - m_lastProcessedFrame) < frameInterval)
        {
        return;
        }
    m_hasProcessedFrame = true;
    m_lastProcessedFrame = frame;

    constexpr u32 limit = 40; // розподілення навантаження
    u32 created = 0;

    while (!m_pending.empty() && created < limit)
    {
        auto entry = m_pending.front();

        entry->collection =
            xr_new<CSoundCollection>(entry->params, entry->files);

        m_pending.pop_front();
        ++created;
    }

#if XRAY_SOUND_DIAGNOSTICS
    if (created)
    {
        Msg("[SOUND_QUEUE] frame=%u created=%u pending=%u",
            frame,
            created,
            static_cast<u32>(m_pending.size()));
    }
#endif
}

CSoundCollectionEntry::~CSoundCollectionEntry()
{
    xr_delete(collection);
}

ref_sound* CSoundCollection::add(ESoundTypes type, LPCSTR name) const
{
    ref_sound* temp = xr_new<ref_sound>();
    temp->create(name, st_Effect, type);
    if (!temp)
    {
        xr_delete(temp);
        return nullptr;
    }
    return temp;
}

CSoundCollection::CSoundCollection(
    const CSoundCollectionParams& params, const xr_vector<shared_str>& files)
    : m_last_sound_id(u32(-1))
{
    seed(u32(CPU::QPC() & 0xffffffff));
    m_sounds.reserve(files.size());
    for (const auto& name : files)
    {
        // Metadata was validated before spawn. Preserve all declared indices.
        ref_sound* sound = add(params.m_type, name.c_str());
        R_ASSERT3(sound, "Catalog sound could not be instantiated", name.c_str());
        m_sounds.push_back(sound);
    }
}

/*CSoundCollection::CSoundCollection(const CSoundCollectionParams& params)
    : m_last_sound_id(u32(-1))
{
    seed(u32(CPU::QPC() & 0xffffffff));
    m_sounds.clear();
    for (int j = 0, N = _GetItemCount(params.m_sound_prefix.c_str()); j < N; ++j)
    {
        string_path fn, s, temp;
        pstr S = (pstr)&s;
        _GetItem(params.m_sound_prefix.c_str(), j, temp);
        strconcat(sizeof(s), S, params.m_sound_player_prefix.c_str(), temp);
        if (FS.exist(fn, "$game_sounds$", S, ".ogg"))
        {
            ref_sound* temp = add(params.m_type, S);
            if (temp)
                m_sounds.push_back(temp);
        }
        for (u32 i = 0; i < params.m_max_count; ++i)
        {
            string256 name;
            xr_sprintf(name, "%s%d", S, i);
            if (FS.exist(fn, "$game_sounds$", name, ".ogg"))
            {
                ref_sound* temp = add(params.m_type, name);
                if (temp)
                    m_sounds.push_back(temp);
            }
        }
    }
#ifdef DEBUG
    if (m_sounds.empty())
        Msg("- There are no sounds with prefix %s", params.m_sound_prefix.c_str());
#endif
}*/

CSoundCollection::~CSoundCollection()
{
#ifdef DEBUG

    xr_vector<ref_sound*>::iterator I = m_sounds.begin();
    xr_vector<ref_sound*>::iterator E = m_sounds.end();
    for (; I != E; ++I)
    {
        VERIFY(*I);
        VERIFY(!(*I)->_feedback());
    }
#endif
    delete_data(m_sounds);
}

const ref_sound& CSoundCollection::random(u32 id)
{

    VERIFY(!m_sounds.empty());

    if (id != u32(-1) && id < m_sounds.size())
    {
        m_last_sound_id = id;
        return (*m_sounds[id]);
    }

    if (m_sounds.size() <= 2)
    {
        m_last_sound_id = CRandom32::random(m_sounds.size());
        return (*m_sounds[m_last_sound_id]);
    }

    u32 result;
    do
    {
        result = CRandom32::random(m_sounds.size());
    } while (result == m_last_sound_id);

    m_last_sound_id = result;
    return *m_sounds[result];
}
