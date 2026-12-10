////////////////////////////////////////////////////////////////////////////
//	Module 		: object_factory_register.cpp
//	Created 	: 27.05.2004
//  Modified 	: 27.05.2004
//	Author		: Dmitriy Iassenev
//	Description : Object factory
////////////////////////////////////////////////////////////////////////////

#include "pch_script.h"
#pragma hdrstop

#include "object_factory_impl.h"

// server entities includes
#include "xrServer_Objects_ALife_All.h"
#include "xrServer_Objects_Alife_Smartcovers.h"
#include "clsid_game.h"

// client entities includes
// #include "Actor.h"
#include "../xrGame/Actor.h"
#include "Spectator.h"

// #include "xrGameAI/Monsters/flesh.h"
#include "../xrGameMonsters/flesh.h"
// #include "xrGameAI/Monsters/chimera.h"
#include "../xrGameMonsters/chimera.h"
// #include "xrGameAI/Monsters/dog.h"
#include "../xrGameMonsters/dog.h"
// #include "xrGameAI/Monsters/ai_stalker.h"
#include "../xrGameNPC/ai_stalker.h"
// #include "xrGameAI/Monsters/bloodsucker.h"
#include "../xrGameMonsters/bloodsucker.h"
// #include "xrGameAI/Monsters/boar.h"
#include "../xrGameMonsters/boar.h"
// #include "xrGameAI/Monsters/pseudodog.h"
#include "../xrGameMonsters/pseudodog.h"
// #include "xrGameAI/Monsters/psy_dog.h"
#include "../xrGameMonsters/psy_dog.h"
// #include "xrGameAI/Monsters/burer.h"
#include "../xrGameMonsters/burer.h"
// #include "xrGameAI/Monsters/pseudo_gigant.h"
#include "../xrGameMonsters/pseudo_gigant.h"
// #include "xrGameAI/Monsters/controller.h"
#include "../xrGameMonsters/controller.h"
// #include "xrGameAI/Monsters/poltergeist.h"
#include "../xrGameMonsters/poltergeist.h"
// #include "xrGameAI/Monsters/zombie.h"
#include "../xrGameMonsters/zombie.h"
// #include "xrGameAI/Monsters/fracture.h"
#include "../xrGameMonsters/fracture.h"
// #include "xrGameAI/Monsters/snork.h"
#include "../xrGameMonsters/snork.h"
// #include "xrGameAI/Monsters/cat.h"
#include "../xrGameMonsters/cat.h"
// #include "xrGameAI/Monsters/tushkano.h"
#include "../xrGameMonsters/tushkano.h"
// #include "xrGameAI/Monsters/ai_rat.h"
#include "../xrGameMonsters/ai_rat.h"

// #include "xrGameAI/Monsters/phantom.h"
#include "../xrGameMonsters/phantom.h"

// #include "xrGameAI/Monsters/ai_trader.h"
#include "../xrGameNPC/ai_trader.h"

// #include "xrGameAI/Monsters/ai_crow.h"
#include "../xrGameMonsters/ai_crow.h"

#ifdef DEBUG
#include "xrEngine/StatGraph.h"
// #include "PHDebug.h"
#include "../xrGamePhysics/PHDebug.h"
#endif // DEBUG

// #include "Hit.h"
#include "../xrGamePhysics/Hit.h"
#include "xrGamePhysics/PHDestroyable.h"
// #include "Car.h"
#include "../xrGameWorld/Car.h"

// #include "helicopter.h"
#include "../xrGameWorld/helicopter.h"

#include "xrGameItems/Inventory/MercuryBall.h"
#include "xrGameItems/Inventory/BlackDrops.h"
#include "xrGameItems/Inventory/BlackGraviArtifact.h"
#include "xrGameItems/Inventory/BastArtifact.h"
#include "xrGameItems/Inventory/DummyArtifact.h"
#include "xrGameItems/Inventory/ZudaArtifact.h"
#include "xrGameItems/Inventory/ThornArtifact.h"
#include "xrGameItems/Inventory/FadedBall.h"
#include "xrGameItems/Inventory/ElectricBall.h"
#include "xrGameItems/Inventory/RustyHairArtifact.h"
#include "xrGameItems/Inventory/GalantineArtifact.h"
#include "xrGameItems/Inventory/GraviArtifact.h"
#include "xrGameItems/Inventory/cta_game_artefact.h"

#include "xrGameItems/Weapons/WeaponFN2000.h"
#include "xrGameItems/Weapons/WeaponAK74.h"
#include "xrGameItems/Weapons/WeaponLR300.h"
#include "xrGameItems/Weapons/WeaponHPSA.h"
#include "xrGameItems/Weapons/WeaponPM.h"
#include "xrGameItems/Weapons/WeaponAmmo.h"
#include "xrGameItems/Weapons/WeaponFORT.h"
#include "xrGameItems/Weapons/WeaponBinoculars.h"
#include "xrGameItems/Weapons/WeaponShotgun.h"
#include "xrGameItems/Weapons/WeaponSVD.h"
#include "xrGameItems/Weapons/WeaponSVU.h"
#include "xrGameItems/Weapons/WeaponRPG7.h"
#include "xrGameItems/Weapons/WeaponVal.h"
#include "xrGameItems/Weapons/WeaponVintorez.h"
#include "xrGameItems/Weapons/WeaponWalther.h"
#include "xrGameItems/Weapons/WeaponUSP45.h"
#include "xrGameItems/Weapons/WeaponGroza.h"
#include "xrGameItems/Weapons/WeaponKnife.h"
#include "xrGameItems/Weapons/weaponBM16.h"
#include "xrGameItems/Weapons/WeaponRG6.h"
#include "xrGameItems/Weapons/WeaponStatMgun.h"

#include "xrGameItems/Weapons/Scope.h"
#include "xrGameItems/Weapons/Silencer.h"
#include "xrGameItems/Weapons/GrenadeLauncher.h"

#include "xrGameItems/Weapons/Bolt.h"
#include "xrGameItems/Consumables/medkit.h"
#include "xrGameItems/Consumables/antirad.h"
#include "xrGameItems/Consumables/FoodItem.h"
#include "xrGameItems/Consumables/BottleItem.h"
#include "xrGameItems/Equipment/ExplosiveItem.h"

#include "xrGameItems/Inventory/InfoDocument.h"
#include "xrGameItems/Inventory/attachable_item.h"

#include "xrGameItems/Equipment/ScientificOutfit.h"
#include "xrGameItems/Equipment/StalkerOutfit.h"
#include "xrGameItems/Equipment/MilitaryOutfit.h"
#include "xrGameItems/Equipment/ExoOutfit.h"
#include "xrGameItems/Equipment/ActorHelmet.h"
#include "xrGameItems/Equipment/ActorBackpack.h"

#include "xrGameItems/Weapons/F1.h"
#include "xrGameItems/Weapons/RGD5.h"

#include "xrGameItems/Weapons/ExplosiveRocket.h"

// #include "MPPlayersBag.h"
#include "../xrGameItems/MPPlayersBag.h"

// #include "CustomZone.h"
#include "../xrGameWorld/CustomZone.h"
// #include "MosquitoBald.h"
#include "../xrGameWorld/MosquitoBald.h"
// #include "Mincer.h"
#include "../xrGameWorld/Mincer.h"
// #include "GraviZone.h"
#include "../xrGameWorld/GraviZone.h"
// #include "RadioactiveZone.h"
#include "../xrGameWorld/RadioactiveZone.h"
// #include "level_changer.h"
#include "../xrGameWorld/level_changer.h"
// #include "script_zone.h"
#include "../xrGame/script_zone.h"
// #include "team_base_zone.h"
#include "../xrGameNetwork/team_base_zone.h"
// #include "TorridZone.h"
#include "../xrGameWorld/TorridZone.h"
// #include "ZoneVisual.h"
#include "../xrGameWorld/ZoneVisual.h"
// #include "HairsZone.h"
#include "../xrGameWorld/HairsZone.h"
// #include "AmebaZone.h"
#include "../xrGameWorld/AmebaZone.h"
// #include "NoGravityZone.h"
#include "../xrGameWorld/NoGravityZone.h"
#include "xrGameItems/Detectors/SimpleDetector.h"
#include "xrGameItems/Detectors/EliteDetector.h"
#include "xrGameItems/Detectors/AdvancedDetector.h"
// #include "ZoneCampfire.h"
#include "../xrGameWorld/ZoneCampfire.h"

#include "xrGameItems/Detectors/Torch.h"
#include "xrGameItems/Equipment/PDA.h"
#include "xrGameItems/Detectors/flare.h"

// #include "searchlight.h"
#include "../xrGameWorld/searchlight.h"

// #include "HangingLamp.h"
#include "../xrGameWorld/HangingLamp.h"
// #include "PhysicObject.h"
#include "../xrGamePhysics/PhysicObject.h"
// #include "xrGameAI/Monsters/script_object.h"
#include "../xrGameMonsters/script_object.h"
// #include "BreakableObject.h"
#include "../xrGamePhysics/BreakableObject.h"
#include "xrGamePhysics/PhysicsSkeletonObject.h"
// #include "DestroyablePhysicsObject.h"
#include "../xrGamePhysics/DestroyablePhysicsObject.h"
#include "HolderEntityObject.h"

#include "game_sv_single.h"
// #include "game_sv_deathmatch.h"
#include "../xrGameNetwork/game_sv_deathmatch.h"
// #include "game_sv_teamdeathmatch.h"
#include "../xrGameNetwork/game_sv_teamdeathmatch.h"
// #include "game_sv_artefacthunt.h"
#include "../xrGameNetwork/game_sv_artefacthunt.h"
// #include "game_sv_capture_the_artefact.h"
#include "../xrGameNetwork/game_sv_capture_the_artefact.h"

#include "game_cl_single.h"
// #include "game_cl_deathmatch.h"
#include "../xrGameNetwork/game_cl_deathmatch.h"
// #include "game_cl_teamdeathmatch.h"
#include "../xrGameNetwork/game_cl_teamdeathmatch.h"
// #include "game_cl_artefacthunt.h"
#include "../xrGameNetwork/game_cl_artefacthunt.h"
// #include "game_cl_capture_the_artefact.h"
#include "../xrGameNetwork/game_cl_capture_the_artefact.h"

#include "xrGameUI/Core/UIGameSP.h"
// #include "UIGameAHunt.h"
#include "../xrGameUI/UIGameAHunt.h"
// #include "UIGameCTA.h"
#include "../xrGameUI/UIGameCTA.h"
// #include "ClimableObject.h"
#include "../xrGamePhysics/ClimableObject.h"
#include "xrGameAI/Restrictions/space_restrictor.h"
// #include "smart_zone.h"
#include "../xrGameWorld/smart_zone.h"
#include "xrGameItems/Inventory/InventoryBox.h"

// #include "actor_mp_server.h"
#include "../xrGame/actor_mp_server.h"
// #include "actor_mp_client.h"
#include "../xrGame/actor_mp_client.h"
#include "xrGameAI/Cover/smart_cover_object.h"

#define ADD(a, b, c, d) add<a, b>(c, d)
#define ADD_MP(a, b, c, d, e, f) add(xr_new<CObjectItemClientServerSingleMp<a, b, c, d>>(e, f))

void CObjectFactory::register_classes()
{
    using namespace xray;

    ZoneScoped;

    // Server Game type
    add<game_sv_Single>(CLSID_SV_GAME_SINGLE, "game_sv_single");
    add<game_sv_Deathmatch>(CLSID_SV_GAME_DEATHMATCH, "game_sv_deathmatch");
    add<game_sv_TeamDeathmatch>(CLSID_SV_GAME_TEAMDEATHMATCH, "game_sv_team_deathmatch");
    add<game_sv_ArtefactHunt>(CLSID_SV_GAME_ARTEFACTHUNT, "game_sv_artefact_hunt");
    add<game_sv_CaptureTheArtefact>(CLSID_SV_GAME_CAPTURETHEARTEFACT, "game_sv_capture_the_artefact");
    // Client Game type
    add<game_cl_Single>(CLSID_CL_GAME_SINGLE, "game_cl_single");
    add<game_cl_Deathmatch>(CLSID_CL_GAME_DEATHMATCH, "game_cl_deathmatch");
    add<game_cl_TeamDeathmatch>(CLSID_CL_GAME_TEAMDEATHMATCH, "game_cl_team_deathmatch");
    add<game_cl_ArtefactHunt>(CLSID_CL_GAME_ARTEFACTHUNT, "game_cl_artefact_hunt");
    add<game_cl_CaptureTheArtefact>(CLSID_CL_GAME_CAPTURETHEARTEFACT, "game_cl_capture_the_artefact");

    add<CUIGameSP>(CLSID_GAME_UI_SINGLE, "game_ui_single");
    add<CUIGameDM>(CLSID_GAME_UI_DEATHMATCH, "game_ui_deathmatch");
    add<CUIGameTDM>(CLSID_GAME_UI_TEAMDEATHMATCH, "game_ui_team_deathmatch");
    add<CUIGameAHunt>(CLSID_GAME_UI_ARTEFACTHUNT, "game_ui_artefact_hunt");
    add<CUIGameCTA>(CLSID_GAME_UI_CAPTURETHEARTEFACT, "game_ui_capture_the_artefact");

    if (ShadowOfChernobylMode)
        ADD(CActor, CSE_ALifeCreatureActor, CLSID_OBJECT_ACTOR, "actor");
    else
        ADD_MP(CActor, CActorMP, CSE_ALifeCreatureActor, CSE_ActorMP, CLSID_OBJECT_ACTOR, "actor");

    // server entities
    add<CSE_ALifeGroupTemplate<CSE_ALifeMonsterBase>>(CLSID_AI_FLESH_GROUP, "flesh_group");
    //	add<CSE_SpawnGroup>											(CLSID_AI_SPAWN_GROUP			,"spawn_group");
    add<CSE_ALifeGraphPoint>(CLSID_AI_GRAPH, "graph_point");
    add<CSE_ALifeOnlineOfflineGroup>(CLSID_ONLINE_OFFLINE_GROUP, "online_offline_group");
    // client and server entities
    ADD(CSpectator, CSE_Spectator, CLSID_SPECTATOR, "spectator");
    ADD(CAI_Flesh, CSE_ALifeMonsterBase, CLSID_AI_FLESH, "flesh");
    ADD(CChimera, CSE_ALifeMonsterBase, CLSID_AI_CHIMERA, "chimera");
    ADD(CAI_Dog, CSE_ALifeMonsterBase, CLSID_AI_DOG_RED, "dog_red");
    ADD(CAI_Stalker, CSE_ALifeHumanStalker, CLSID_AI_STALKER, "stalker");
    ADD(CAI_Bloodsucker, CSE_ALifeMonsterBase, CLSID_AI_BLOODSUCKER, "bloodsucker");
    ADD(CAI_Boar, CSE_ALifeMonsterBase, CLSID_AI_BOAR, "boar");
    ADD(CAI_PseudoDog, CSE_ALifeMonsterBase, CLSID_AI_DOG_BLACK, "dog_black");
    ADD(CPsyDog, CSE_ALifeMonsterBase, CLSID_AI_DOG_PSY, "psy_dog");
    ADD(CPsyDogPhantom, CSE_ALifePsyDogPhantom, CLSID_AI_DOG_PSY_PHANTOM, "psy_dog_phantom");
    ADD(CBurer, CSE_ALifeMonsterBase, CLSID_AI_BURER, "burer");
    ADD(CPseudoGigant, CSE_ALifeMonsterBase, CLSID_AI_GIANT, "pseudo_gigant");
    ADD(CController, CSE_ALifeMonsterBase, CLSID_AI_CONTROLLER, "controller");
    ADD(CPoltergeist, CSE_ALifeMonsterBase, CLSID_AI_POLTERGEIST, "poltergeist");
    ADD(CZombie, CSE_ALifeMonsterBase, CLSID_AI_ZOMBIE, "zombie");
    ADD(CFracture, CSE_ALifeMonsterBase, CLSID_AI_FRACTURE, "fracture");
    ADD(CSnork, CSE_ALifeMonsterBase, CLSID_AI_SNORK, "snork");
    ADD(CCat, CSE_ALifeMonsterBase, CLSID_AI_CAT, "cat");
    ADD(CTushkano, CSE_ALifeMonsterBase, CLSID_AI_TUSHKANO, "tushkano");

    ADD(CPhantom, CSE_ALifeCreaturePhantom, CLSID_AI_PHANTOM, "phantom");

    // Trader
    ADD(CAI_Trader, CSE_ALifeTrader, CLSID_AI_TRADER, "trader");

    ADD(CAI_Crow, CSE_ALifeCreatureCrow, CLSID_AI_CROW, "crow");
    ADD(CAI_Rat, CSE_ALifeMonsterRat, CLSID_AI_RAT, "rat");
    ADD(CCar, CSE_ALifeCar, CLSID_CAR, "car");

    ADD(CHelicopter, CSE_ALifeHelicopter, CLSID_VEHICLE_HELICOPTER, "helicopter");
    // Artefacts
    ADD(CMercuryBall, CSE_ALifeItemArtefact, CLSID_AF_MERCURY_BALL, "art_mercury_ball");
    ADD(CBlackDrops, CSE_ALifeItemArtefact, CLSID_AF_BLACKDROPS, "art_black_drops");
    ADD(CBlackGraviArtefact, CSE_ALifeItemArtefact, CLSID_AF_NEEDLES, "art_needles");
    ADD(CBastArtefact, CSE_ALifeItemArtefact, CLSID_AF_BAST, "art_bast_artefact");
    ADD(CBlackGraviArtefact, CSE_ALifeItemArtefact, CLSID_AF_BLACK_GRAVI, "art_gravi_black");
    ADD(CDummyArtefact, CSE_ALifeItemArtefact, CLSID_AF_DUMMY, "art_dummy");
    ADD(CZudaArtefact, CSE_ALifeItemArtefact, CLSID_AF_ZUDA, "art_zuda");
    ADD(CThornArtefact, CSE_ALifeItemArtefact, CLSID_AF_THORN, "art_thorn");
    ADD(CFadedBall, CSE_ALifeItemArtefact, CLSID_AF_FADED_BALL, "art_faded_ball");
    ADD(CElectricBall, CSE_ALifeItemArtefact, CLSID_AF_ELECTRIC_BALL, "art_electric_ball");
    ADD(CRustyHairArtefact, CSE_ALifeItemArtefact, CLSID_AF_RUSTY_HAIR, "art_rusty_hair");
    ADD(CGalantineArtefact, CSE_ALifeItemArtefact, CLSID_AF_GALANTINE, "art_galantine");
    ADD(CGraviArtefact, CSE_ALifeItemArtefact, CLSID_AF_GRAVI, "art_gravi");
    ADD(CGraviArtefact, CSE_ALifeItemArtefact, CLSID_ARTEFACT, "artefact");
    ADD(CtaGameArtefact, CSE_ALifeItemArtefact, CLSID_AF_CTA, "art_cta");

    //  [8/15/2006]
    ADD(CWeaponMagazined, CSE_ALifeItemWeaponMagazined, CLSID_OBJECT_W_MAGAZINED, "wpn_wmagaz");
    //  [8/15/2006]
    //  [8/17/2006]
    ADD(CWeaponMagazinedWGrenade, CSE_ALifeItemWeaponMagazinedWGL, CLSID_OBJECT_W_MAGAZWGL, "wpn_wmaggl");
    //  [8/17/2006]
    ADD(CWeaponFN2000, CSE_ALifeItemWeaponMagazinedWGL, CLSID_OBJECT_W_FN2000, "wpn_fn2000");
    ADD(CWeaponAK74, CSE_ALifeItemWeaponMagazinedWGL, CLSID_OBJECT_W_AK74, "wpn_ak74");
    ADD(CWeaponLR300, CSE_ALifeItemWeaponMagazined, CLSID_OBJECT_W_LR300, "wpn_lr300");
    ADD(CWeaponHPSA, CSE_ALifeItemWeaponMagazined, CLSID_OBJECT_W_HPSA, "wpn_hpsa");
    ADD(CWeaponPM, CSE_ALifeItemWeaponMagazined, CLSID_OBJECT_W_PM, "wpn_pm");
    ADD(CWeaponFORT, CSE_ALifeItemWeaponMagazined, CLSID_OBJECT_W_FORT, "wpn_fort");
    ADD(CWeaponBinoculars, CSE_ALifeItemWeaponMagazined, CLSID_OBJECT_W_BINOCULAR, "wpn_binocular");
    ADD(CWeaponShotgun, CSE_ALifeItemWeaponShotGun, CLSID_OBJECT_W_SHOTGUN, "wpn_shotgun");
    ADD(CWeaponSVD, CSE_ALifeItemWeaponMagazined, CLSID_OBJECT_W_SVD, "wpn_svd");
    ADD(CWeaponSVU, CSE_ALifeItemWeaponMagazined, CLSID_OBJECT_W_SVU, "wpn_svu");
    ADD(CWeaponRPG7, CSE_ALifeItemWeaponMagazined, CLSID_OBJECT_W_RPG7, "wpn_rpg7");
    ADD(CWeaponVal, CSE_ALifeItemWeaponMagazined, CLSID_OBJECT_W_VAL, "wpn_val");
    ADD(CWeaponVintorez, CSE_ALifeItemWeaponMagazined, CLSID_OBJECT_W_VINTOREZ, "wpn_vintorez");
    ADD(CWeaponWalther, CSE_ALifeItemWeaponMagazined, CLSID_OBJECT_W_WALTHER, "wpn_walther");
    ADD(CWeaponUSP45, CSE_ALifeItemWeaponMagazined, CLSID_OBJECT_W_USP45, "wpn_usp45");
    ADD(CWeaponGroza, CSE_ALifeItemWeaponMagazinedWGL, CLSID_OBJECT_W_GROZA, "wpn_groza");
    ADD(CWeaponKnife, CSE_ALifeItemWeapon, CLSID_OBJECT_W_KNIFE, "wpn_knife");
    ADD(CWeaponBM16, CSE_ALifeItemWeaponShotGun, CLSID_OBJECT_W_BM16, "wpn_bm16");
    ADD(CWeaponRG6, CSE_ALifeItemWeaponShotGun, CLSID_OBJECT_W_RG6, "wpn_rg6");
    //-----------------------------------------------------------------------------------------------------
    ADD(CWeaponAmmo, CSE_ALifeItemAmmo, CLSID_OBJECT_AMMO, "wpn_ammo");
    ADD(CWeaponAmmo, CSE_ALifeItemAmmo, CLSID_OBJECT_A_VOG25, "wpn_ammo_vog25");
    ADD(CWeaponAmmo, CSE_ALifeItemAmmo, CLSID_OBJECT_A_OG7B, "wpn_ammo_og7b");
    ADD(CWeaponAmmo, CSE_ALifeItemAmmo, CLSID_OBJECT_A_M209, "wpn_ammo_m209");
    //-----------------------------------------------------------------------------------------------------

    // Weapons Add-on
    ADD(CScope, CSE_ALifeItem, CLSID_OBJECT_W_SCOPE, "wpn_scope");
    ADD(CSilencer, CSE_ALifeItem, CLSID_OBJECT_W_SILENCER, "wpn_silencer");
    ADD(CGrenadeLauncher, CSE_ALifeItem, CLSID_OBJECT_W_GLAUNCHER, "wpn_grenade_launcher");

    // Inventory
    ADD(CBolt, CSE_ALifeItemBolt, CLSID_IITEM_BOLT, "obj_bolt");
    ADD(CMedkit, CSE_ALifeItem, CLSID_IITEM_MEDKIT, "obj_medkit");
    ADD(CMedkit, CSE_ALifeItem, CLSID_IITEM_BANDAGE, "obj_bandage");
    ADD(CAntirad, CSE_ALifeItem, CLSID_IITEM_ANTIRAD, "obj_antirad");
    ADD(CFoodItem, CSE_ALifeItem, CLSID_IITEM_FOOD, "obj_food");
    ADD(CBottleItem, CSE_ALifeItem, CLSID_IITEM_BOTTLE, "obj_bottle");
    ADD(CExplosiveItem, CSE_ALifeItemExplosive, CLSID_IITEM_EXPLOSIVE, "obj_explosive");

    // Info Document
    ADD(CInfoDocument, CSE_ALifeItemDocument, CLSID_IITEM_DOCUMENT, "obj_document");
    ADD(CInventoryItemObject, CSE_ALifeItem, CLSID_IITEM_ATTACH, "obj_attachable");

    // Equipment outfit
    ADD(CScientificOutfit, CSE_ALifeItemCustomOutfit, CLSID_EQUIPMENT_SCIENTIFIC, "equ_scientific");
    ADD(CStalkerOutfit, CSE_ALifeItemCustomOutfit, CLSID_EQUIPMENT_STALKER, "equ_stalker");
    ADD(CMilitaryOutfit, CSE_ALifeItemCustomOutfit, CLSID_EQUIPMENT_MILITARY, "equ_military");
    ADD(CExoOutfit, CSE_ALifeItemCustomOutfit, CLSID_EQUIPMENT_EXO, "equ_exo");
    ADD(CHelmet, CSE_ALifeItem, CLSID_EQUIPMENT_HELMET, "helmet");
    ADD(CBackpack, CSE_ALifeItem, CLSID_EQUIPMENT_BACKPACK, "equ_backpack");

    // Grenades
    ADD(CF1, CSE_ALifeItemGrenade, CLSID_GRENADE_F1, "wpn_grenade_f1");
    ADD(CRGD5, CSE_ALifeItemGrenade, CLSID_GRENADE_RGD5, "wpn_grenade_rgd5");

    // Rockets
    ADD(CExplosiveRocket, CSE_Temporary, CLSID_OBJECT_G_RPG7, "wpn_grenade_rpg7");
    ADD(CExplosiveRocket, CSE_Temporary, CLSID_OBJECT_G_FAKE, "wpn_grenade_fake");

    //-----------------------------------------------------------------------------------------------------------------
    ADD(CMPPlayersBag, CSE_ALifeItem, CLSID_OBJECT_PLAYERS_BAG, "mp_players_bag");
    //-----------------------------------------------------------------------------------------------------------------

    // Zones
    ADD(CCustomZone, CSE_ALifeCustomZone, CLSID_ZONE, "zone");
    ADD(CMosquitoBald, CSE_ALifeAnomalousZone, CLSID_Z_MBALD, "zone_mosquito_bald");
    ADD(CMincer, CSE_ALifeAnomalousZone, CLSID_Z_MINCER, "zone_mincer");
    ADD(CMosquitoBald, CSE_ALifeAnomalousZone, CLSID_Z_ACIDF, "zone_acid_fog");
    ADD(CMincer, CSE_ALifeAnomalousZone, CLSID_Z_GALANT, "zone_galantine");
    ADD(CRadioactiveZone, CSE_ALifeAnomalousZone, CLSID_Z_RADIO, "zone_radioactive");
    ADD(CHairsZone, CSE_ALifeZoneVisual, CLSID_Z_BFUZZ, "zone_bfuzz");
    ADD(CHairsZone, CSE_ALifeZoneVisual, CLSID_Z_RUSTYH, "zone_rusty_hair");
    ADD(CMosquitoBald, CSE_ALifeAnomalousZone, CLSID_Z_DEAD, "zone_dead");

    // We can't register both, since CLSID_LEVEL_CHANGER_S is created in COP scripts as "level_changer_s"
    // But in SOC scripts CLSID_LEVEL_CHANGER_S may be used as "level_changer"
    if (ShadowOfChernobylMode)
        ADD(CLevelChanger, CSE_ALifeLevelChanger, CLSID_LEVEL_CHANGER_S, "level_changer");
    else
        ADD(CLevelChanger, CSE_ALifeLevelChanger, CLSID_LEVEL_CHANGER, "level_changer");

    ADD(CScriptZone, CSE_ALifeSpaceRestrictor, CLSID_SCRIPT_ZONE, "script_zone");
    ADD(CSmartZone, CSE_ALifeSmartZone, CLSID_SMART_ZONE, "smart_zone");
    ADD(CTeamBaseZone, CSE_ALifeTeamBaseZone, CLSID_Z_TEAM_BASE, "team_base_zone");
    ADD(CTorridZone, CSE_ALifeTorridZone, CLSID_Z_TORRID, "torrid_zone");
    ADD(CSpaceRestrictor, CSE_ALifeSpaceRestrictor, CLSID_SPACE_RESTRICTOR, "space_restrictor");
    ADD(CAmebaZone, CSE_ALifeZoneVisual, CLSID_Z_AMEBA, "ameba_zone");
    ADD(CNoGravityZone, CSE_ALifeAnomalousZone, CLSID_Z_NOGRAVITY, "nogravity_zone");
    ADD(CZoneCampfire, CSE_ALifeAnomalousZone, CLSID_Z_CAMPFIRE, "zone_campfire");
    // Detectors
    ADD(CSimpleDetector, CSE_ALifeItemDetector, CLSID_DETECTOR_SIMPLE, "device_detector_simple");
    ADD(CAdvancedDetector, CSE_ALifeItemDetector, CLSID_DETECTOR_ADVANCED, "device_detector_advanced");
    ADD(CEliteDetector, CSE_ALifeItemDetector, CLSID_DETECTOR_ELITE, "device_detector_elite");
    ADD(CScientificDetector, CSE_ALifeItemDetector, CLSID_DETECTOR_SCIENTIFIC, "device_detector_scientific");

    // Devices
    ADD(CTorch, CSE_ALifeItemTorch, CLSID_DEVICE_TORCH, "device_torch");
    ADD(CPda, CSE_ALifeItemPDA, CLSID_DEVICE_PDA, "device_pda");
    ADD(CFlare, CSE_ALifeItem, CLSID_DEVICE_FLARE, "device_flare");

    // objects
    ADD(CProjector, CSE_ALifeObjectProjector, CLSID_OBJECT_PROJECTOR, "projector");
    ADD(CWeaponStatMgun, CSE_ALifeStationaryMgun, CLSID_OBJECT_W_STATMGUN, "wpn_stat_mgun");
    //	ADD(CTrigger				,CSE_Trigger					,CLSID_OBJECT_TRIGGER			,"trigger");

    // entity
    ADD(CHangingLamp, CSE_ALifeObjectHangingLamp, CLSID_OBJECT_HLAMP, "hanging_lamp");
    ADD(CPhysicObject, CSE_ALifeObjectPhysic, CLSID_OBJECT_PHYSIC, "obj_physic");
    ADD(CScriptObject, CSE_ALifeDynamicObjectVisual, CLSID_SCRIPT_OBJECT, "script_object");
    ADD(CBreakableObject, CSE_ALifeObjectBreakable, CLSID_OBJECT_BREAKABLE, "obj_breakable");
    ADD(CClimableObject, CSE_ALifeObjectClimable, CLSID_OBJECT_CLIMABLE, "obj_climable");
    ADD(CPhysicsSkeletonObject, CSE_ALifePHSkeletonObject, CLSID_PH_SKELETON_OBJECT, "obj_phskeleton");
    ADD(CDestroyablePhysicsObject, CSE_ALifeObjectPhysic, CLSID_PHYSICS_DESTROYABLE, "obj_phys_destroyable");
    ADD(CHolderEntityObject, CSE_ALifeDynamicObjectVisual, CLSID_OBJECT_HOLDER_ENT, "obj_holder_ent");

    ADD(CInventoryBox, CSE_ALifeInventoryBox, CLSID_INVENTORY_BOX, "inventory_box");
    ADD(smart_cover::object, CSE_SmartCover, make_clsid("SMRTCOVR"), "smart_cover");

    // hack, for dedicated server only
    // because we do not have scripts
    // and script functionality is not
    // needed here
    if (!GEnv.isDedicatedServer)
        return;

    ADD(CElectricBall, CSE_ALifeItemArtefact, make_clsid("SCRPTART"), "artefact_s");
    // ADD(CtaGameArtefact, CSE_ALifeItemArtefact, make_clsid("AF_CTA  "), "ctaartefact_s");
    ADD(CTorch, CSE_ALifeItemTorch, make_clsid("TORCH_S "), "device_torch_s");
    ADD(CHangingLamp, CSE_ALifeObjectHangingLamp, make_clsid("SO_HLAMP"), "hlamp_s");
    ADD(CStalkerOutfit, CSE_ALifeItemCustomOutfit, make_clsid("E_STLK  "), "equ_stalker_s");
    ADD(CScope, CSE_ALifeItem, make_clsid("WP_SCOPE"), "wpn_scope_s");
    ADD(CWeaponAK74, CSE_ALifeItemWeaponMagazinedWGL, make_clsid("WP_AK74 "), "wpn_ak74_s");
    ADD(CWeaponLR300, CSE_ALifeItemWeaponMagazined, make_clsid("WP_LR300"), "wpn_lr300_s");
    ADD(CWeaponBinoculars, CSE_ALifeItemWeaponMagazined, make_clsid("WP_BINOC"), "wpn_binocular_s");
    ADD(CWeaponBM16, CSE_ALifeItemWeaponShotGun, make_clsid("WP_BM16 "), "wpn_bm16_s");
    ADD(CWeaponGroza, CSE_ALifeItemWeaponMagazinedWGL, make_clsid("WP_GROZA"), "wpn_groza_s");
    ADD(CWeaponSVD, CSE_ALifeItemWeaponMagazined, make_clsid("WP_SVD  "), "wpn_svd_s");
    ADD(CWeaponHPSA, CSE_ALifeItemWeaponMagazined, make_clsid("WP_HPSA "), "wpn_hpsa_s");
    ADD(CWeaponKnife, CSE_ALifeItemWeapon, make_clsid("WP_KNIFE"), "wpn_knife_s");
    ADD(CWeaponPM, CSE_ALifeItemWeaponMagazined, make_clsid("WP_PM   "), "wpn_pm_s");
    ADD(CWeaponRG6, CSE_ALifeItemWeaponShotGun, make_clsid("WP_RG6  "), "wpn_rg6_s");
    ADD(CWeaponRPG7, CSE_ALifeItemWeaponMagazined, make_clsid("WP_RPG7 "), "wpn_rpg7_s");
    ADD(CWeaponShotgun, CSE_ALifeItemWeaponShotGun, make_clsid("WP_SHOTG"), "wpn_shotgun_s");
    ADD(CWeaponSVU, CSE_ALifeItemWeaponMagazined, make_clsid("WP_SVU  "), "wpn_svu_s");
    ADD(CWeaponUSP45, CSE_ALifeItemWeaponMagazined, make_clsid("WP_USP45"), "wpn_usp45_s");
    ADD(CWeaponVal, CSE_ALifeItemWeaponMagazined, make_clsid("WP_VAL  "), "wpn_val_s");
    ADD(CWeaponVintorez, CSE_ALifeItemWeaponMagazined, make_clsid("WP_VINT "), "wpn_vintorez_s");
    ADD(CWeaponWalther, CSE_ALifeItemWeaponMagazined, make_clsid("WP_WALTH"), "wpn_walther_s");
    ADD(CHairsZone, CSE_ALifeZoneVisual, make_clsid("ZS_BFUZZ"), "zone_bfuzz_s");
    ADD(CMosquitoBald, CSE_ALifeAnomalousZone, make_clsid("ZS_MBALD"), "zone_mbald_s");
    ADD(CMincer, CSE_ALifeAnomalousZone, make_clsid("ZS_GALAN"), "zone_galant_s");
    ADD(CMincer, CSE_ALifeAnomalousZone, make_clsid("ZS_MINCE"), "zone_mincer_s");
    ADD(CAmebaZone, CSE_ALifeZoneVisual	, make_clsid("ZS_AMEBA"), "zone_ameba_s");
    ADD(CRadioactiveZone, CSE_ALifeAnomalousZone, make_clsid("ZS_RADIO"), "zone_radio_s");
    ADD(CNoGravityZone, CSE_ALifeAnomalousZone, make_clsid("ZS_NGRAV"), "zone_nograv_s");
    ADD(CSpaceRestrictor, CSE_ALifeSpaceRestrictor, make_clsid("SPC_RS_S"), "script_restr");
}
