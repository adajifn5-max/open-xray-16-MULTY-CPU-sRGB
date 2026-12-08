////////////////////////////////////////////////////////////////////////////
//	Module 		: sound_collection_storage.h
//	Created 	: 13.10.2005
//  Modified 	: 13.10.2005
//	Author		: Dmitriy Iassenev
//	Description : sound collection storage
////////////////////////////////////////////////////////////////////////////

#pragma once

#include "xrCore/Math/Random32.hpp"
#include "Sound.h"

#include <deque>
#include <memory>
#include <thread>
#include <unordered_map>

enum ESoundTypes : u32;

struct CSoundCollectionParams
{
    shared_str m_sound_prefix;
    shared_str m_sound_player_prefix;
    u32 m_max_count;
    ESoundTypes m_type;

    IC bool operator==(const CSoundCollectionParams& object) const
    {
        if (m_sound_prefix != object.m_sound_prefix)
            return (false);

        if (m_sound_player_prefix != object.m_sound_player_prefix)
            return (false);

        if (m_max_count != object.m_max_count)
            return (false);

        if (m_type != object.m_type)
            return (false);

        return (true);
    }
};

struct CSoundCollection : public CRandom32
{
    xr_vector<ref_sound*> m_sounds;
    u32 m_last_sound_id;

    CSoundCollection(const CSoundCollectionParams& params, const xr_vector<shared_str>& files);


    ~CSoundCollection();
    ref_sound* add(ESoundTypes type, LPCSTR name) const;
    XRSOUND_API const ref_sound& random(u32 id);
};

struct CSoundCollectionEntry
{
    CSoundCollectionParams params;
    xr_vector<shared_str> files; // Names in the existing sound index order; built once.
    CSoundCollection* collection = nullptr;

    explicit CSoundCollectionEntry(const CSoundCollectionParams& value)
        : params(value)
    {}

    ~CSoundCollectionEntry();

    bool ready() const { return collection != nullptr; }

    CSoundCollectionEntry(const CSoundCollectionEntry&) = delete;
    CSoundCollectionEntry& operator=(const CSoundCollectionEntry&) = delete;
};

using CollectionHandle = std::shared_ptr<CSoundCollectionEntry>;

class CSoundCollectionStorage
{
public:
    std::thread::id m_ownerThreadId = std::this_thread::get_id();

private:
    u32 m_lastSpawnFrame = u32(-1);
    struct CollectionKeyHash
    {
        size_t operator()(const CSoundCollectionParams& p) const noexcept
        {
            size_t hash = std::hash<shared_str>{}(p.m_sound_prefix);
            auto mix = [&hash](size_t value) { hash ^= value + 0x9e3779b9u + (hash << 6) + (hash >> 2); };
            mix(std::hash<shared_str>{}(p.m_sound_player_prefix));
            mix(p.m_max_count);
            mix(static_cast<size_t>(p.m_type));
            return hash;
        }
    };
    std::unordered_map<CSoundCollectionParams, CollectionHandle, CollectionKeyHash> m_objects;
    std::deque<CollectionHandle> m_pending;
    bool m_hasProcessedFrame = false;
    u32 m_lastProcessedFrame = 0;

public:
    void notify_object_spawn(u32 frame)
    {
        m_lastSpawnFrame = frame;
    }

    XRSOUND_API virtual ~CSoundCollectionStorage();

    XRSOUND_API CollectionHandle object(const CSoundCollectionParams& params);
    XRSOUND_API void update(u32 frame);

    //const SOUND_COLLECTION_PAIR& object(const CSoundCollectionParams& params);
};
