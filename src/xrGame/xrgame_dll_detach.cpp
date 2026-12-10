#include "pch_script.h"
#include "xrGameAI/Core/ai_space.h"
#include "object_factory.h"
// #include "xrGameAI/Monsters/ai_monster_squad_manager.h"
#include "../xrGameMonsters/ai_monster_squad_manager.h"

// #include "entity_alive.h"
#include "../xrGameplay/entity_alive.h"
#include "xrGameUI/Inventory/UIInventoryUtilities.h"
#include "xrGameUI/Core/UIXmlInit.h"
#include "xrUICore/XML//UITextureMaster.h"

// #include "InfoPortion.h"
#include "../xrGameplay/InfoPortion.h"
// #include "PhraseDialog.h"
#include "../xrGameplay/PhraseDialog.h"
// #include "GameTask.h"
#include "../xrGameplay/GameTask.h"
// #include "encyclopedia_article.h"
#include "../xrGameplay/encyclopedia_article.h"

#include "character_info.h"
#include "specific_character.h"
#include "xrGameItems/Inventory/character_community.h"
#include "xrGameItems/Inventory/monster_community.h"
#include "xrGameItems/Inventory/character_rank.h"
#include "xrGameItems/Inventory/character_reputation.h"

#include "xrEngine/profiler.h"

#include "xrGameSound/sound_collection_storage.h"
#include "xrGameItems/Inventory/relation_registry.h"
#include "script_properties_list_helper.h"

extern CScriptPropertiesListHelper* g_property_list_helper;

typedef xr_vector<std::pair<shared_str, int>> STORY_PAIRS;
extern STORY_PAIRS story_ids;
extern STORY_PAIRS spawn_story_ids;

extern void release_smart_cast_stats();
extern void InitHudSoundSettings();

#include "xrEngine/IGame_Persistent.h"
void init_game_globals()
{
    ZoneScoped;

    InitHudSoundSettings();
    if (!GEnv.isDedicatedServer)
    {
        CInfoPortion::InitInternal(ShadowOfChernobylMode || ClearSkyMode, true);
        CEncyclopediaArticle::InitInternal(ShadowOfChernobylMode, true);
        CPhraseDialog::InitInternal();
    };
    CCharacterInfo::InitInternal();
    CSpecificCharacter::InitInternal();
    CHARACTER_COMMUNITY::InitInternal();
    CHARACTER_RANK::InitInternal();
    CHARACTER_REPUTATION::InitInternal();
    MONSTER_COMMUNITY::InitInternal();
}

void clean_game_globals()
{
    xr_delete(g_property_list_helper);

    // destroy ai space
    xr_delete(g_ai_space);
    // destroy object factory
    xr_delete(g_object_factory);
    // destroy monster squad global var
    xr_delete(g_monster_squad);

    story_ids.clear();
    spawn_story_ids.clear();

    if (!GEnv.isDedicatedServer)
    {
        CInfoPortion::DeleteSharedData();
        CInfoPortion::DeleteIdToIndexData();

        CEncyclopediaArticle::DeleteSharedData();
        CEncyclopediaArticle::DeleteIdToIndexData();

        CPhraseDialog::DeleteSharedData();
        CPhraseDialog::DeleteIdToIndexData();
    }
    CCharacterInfo::DeleteSharedData();
    CCharacterInfo::DeleteIdToIndexData();

    CSpecificCharacter::DeleteSharedData();
    CSpecificCharacter::DeleteIdToIndexData();

    CHARACTER_COMMUNITY::DeleteIdToIndexData();
    CHARACTER_RANK::DeleteIdToIndexData();
    CHARACTER_REPUTATION::DeleteIdToIndexData();
    MONSTER_COMMUNITY::DeleteIdToIndexData();

    // static shader for blood
    CEntityAlive::UnloadBloodyWallmarks();
    CEntityAlive::UnloadFireParticles();

    // Очищение таблицы идентификаторов рангов и отношений сталкеров
    InventoryUtilities::ClearCharacterInfoStrings();

    destroy_sound_collection_storage();

#ifdef DEBUG
    xr_delete(g_profiler);
    release_smart_cast_stats();
#endif

    RELATION_REGISTRY::clear_relation_registry();
}
