// #include "stdafx.h"
#include "stdafx_e.h"
#include "xrCore/StutterProfile.h"
#include "IGame_Level.h"
#include "IGame_Persistent.h"

#include "xrSheduler.h"
#include "xr_object_list.h"

#include "xr_object.h"
#include "xrCore/net_utils.h"

#include "CustomHUD.h"
#include "GameFont.h"
#include "PerformanceAlert.hpp"

#include <xrCore/Threading/TaskManager.hpp>

class fClassEQ
{
    CLASS_ID cls;

public:
    fClassEQ(CLASS_ID C) : cls(C){};
    IC bool operator()(IGameObject* O) { return cls == O->GetClassId(); }
};
#ifdef DEBUG
ENGINE_API BOOL debug_destroy = true;
#endif

void CObjectList::DumpStatistics(IGameFont& font, IPerformanceAlert* alert)
{
    stats.FrameEnd();
    float engineTotal = Device.GetStats().EngineTotal.result;
    float percentage = 100.0f * stats.Update.result / engineTotal;
    font.OutNext("Objects:      %2.2fms, %2.1f%%", stats.Update.result, percentage);
    font.OutNext("- crow:       %d", stats.Crows);
    font.OutNext("- active:     %d", stats.Active);
    font.OutNext("- total:      %d", stats.Total);
    if (alert && stats.Update.result > 3.0f)
        alert->Print(font, "UpdateCL  > 3ms:  %3.1f", stats.Update.result);
}

CObjectList::CObjectList()
{
    statsFrame = u32(-1);
    ZeroMemory(map_NETID, 0xffff * sizeof(IGameObject*));
    m_secondary_crows.resize(TaskScheduler->GetWorkersCount());
}

CObjectList::~CObjectList()
{
    R_ASSERT(objects_active.empty());
    R_ASSERT(objects_sleeping.empty());
    R_ASSERT(destroy_queue.empty());
    //. R_ASSERT ( map_NETID.empty() );
}

IGameObject* CObjectList::FindObjectByName(shared_str name)
{
    for (auto& it : objects_active)
        if (it->cName().equal(name))
            return it;

    for (auto& it : objects_sleeping)
        if (it->cName().equal(name))
            return it;

    return nullptr;
}
IGameObject* CObjectList::FindObjectByName(pcstr name) { return FindObjectByName(shared_str(name)); }
IGameObject* CObjectList::FindObjectByCLS_ID(CLASS_ID cls)
{
    {
        Objects::iterator O = std::find_if(objects_active.begin(), objects_active.end(), fClassEQ(cls));
        if (O != objects_active.end())
            return *O;
    }
    {
        Objects::iterator O = std::find_if(objects_sleeping.begin(), objects_sleeping.end(), fClassEQ(cls));
        if (O != objects_sleeping.end())
            return *O;
    }

    return NULL;
}

void CObjectList::o_remove(Objects& v, IGameObject* O)
{
    //. if(O->ID()==1026)
    //. {
    //. Log("ahtung");
    //. }
    Objects::iterator _i = std::find(v.begin(), v.end(), O);
    VERIFY(_i != v.end());
    v.erase(_i);
    //. Msg("---o_remove[%s][%d]", O->cName().c_str(), O->ID() );
}

void CObjectList::o_activate(IGameObject* O)
{
    VERIFY(O && O->processing_enabled());
    o_remove(objects_sleeping, O);
    objects_active.push_back(O);
    O->MakeMeCrow();
}
void CObjectList::o_sleep(IGameObject* O)
{
    VERIFY(O && !O->processing_enabled());
    o_remove(objects_active, O);
    objects_sleeping.push_back(O);
    O->MakeMeCrow();
}

void CObjectList::SingleUpdate(IGameObject* O)
{
    if (Device.dwFrame == O->GetUpdateFrame())
    {
#ifdef DEBUG
// if (O->getDestroy())
// Msg ("- !!!processing_enabled ->destroy_queue.push_back %s[%d] frame [%d]",O->cName().c_str(), O->ID(),
// Device.dwFrame);
#endif // #ifdef DEBUG

        return;
    }

    if (!O->processing_enabled())
    {
#ifdef DEBUG
// if (O->getDestroy())
// Msg ("- !!!processing_enabled ->destroy_queue.push_back %s[%d] frame [%d]",O->cName().c_str(), O->ID(),
// Device.dwFrame);
#endif // #ifdef DEBUG

        return;
    }

    if (O->H_Parent())
        SingleUpdate(O->H_Parent());
    stats.Updated++;
    O->SetUpdateFrame(Device.dwFrame);

    // Msg ("[%d][0x%08x]IAmNotACrowAnyMore (CObjectList::SingleUpdate)", Device.dwFrame, dynamic_cast<void*>(O));

    O->UpdateCL();

    VERIFY3(O->GetDbgUpdateFrame() == Device.dwFrame, "Broken sequence of calls to 'UpdateCL'", O->cName().c_str());
#if 0 // ndef DEBUG
    __try
    {
#endif
    if (O->H_Parent() && (O->H_Parent()->getDestroy() || O->H_Root()->getDestroy()))
    {
        // Push to destroy-queue if it isn't here already
        Msg("! ERROR: incorrect destroy sequence for object[%d:%s], section[%s], parent[%d:%s]", O->ID(), O->cName().c_str(),
            O->cNameSect().c_str(), O->H_Parent()->ID(), O->H_Parent()->cName().c_str());
    }
#if 0 // ndef DEBUG
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        IGameObject* parent_obj = O->H_Parent();
        IGameObject* root_obj = O->H_Root();
        Msg ("! ERROR: going to crush: [%d:%s], section[%s], parent_obj_addr[0x%08x], root_obj_addr[0x%08x]",O->ID(),O->cName().c_str(),*O->cNameSect(), *((u32*)&parent_obj), *((u32*)&root_obj));
        if (parent_obj)
        {
            __try
            {
                Msg("! Parent object: [%d:%s], section[%s]",
                    parent_obj->ID(),
                    parent_obj->cName().c_str(),
                    parent_obj->cNameSect().c_str());

            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                Msg("! Failed to get parent object info.");
            }
        }
        if (root_obj)
        {
            __try
            {
                Msg("! Root object: [%d:%s], section[%s]",
                    root_obj->ID(),
                    root_obj->cName().c_str(),
                    root_obj->cNameSect().c_str());
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                Msg("! Failed to get root object info.");
            }
        }
        R_ASSERT(false);
    } //end of __except
#endif

#ifdef DEBUG
// if (O->getDestroy())
// Msg ("- !!!processing_enabled ->destroy_queue.push_back %s[%d] frame [%d]",O->cName().c_str(), O->ID(),
// Device.dwFrame);
#endif // #ifdef DEBUG
}

void CObjectList::clear_crow_vec(Objects& o)
{
    for (auto& it : o)
    {
        // Msg ("[%d][0x%08x]IAmNotACrowAnyMore (clear_crow_vec)", Device.dwFrame, dynamic_cast<void*>(it));
        it->IAmNotACrowAnyMore();
    }
    o.clear();
}

void CObjectList::Update(bool bForce)
{
    ZoneScoped;

    if (statsFrame != Device.dwFrame)
    {
        statsFrame = Device.dwFrame;
        stats.FrameStart();
    }

    for (auto& crows_list : m_secondary_crows)
    {
        m_primary_crows.insert(m_primary_crows.end(), crows_list.cbegin(), crows_list.cend());
        crows_list.clear();
    }

    if (!Device.Paused() || bForce)
    {
        ZoneScopedN("UpdateCL");

        // Clients
        if (Device.fTimeDelta > EPS_S || bForce)
        {
            // Select Crow-Mode
            stats.Updated = 0;

#if 0
            std::sort (m_own_crows.begin(), m_own_crows.end());
            m_own_crows.erase (
                std::unique(
                    m_own_crows.begin(),
                    m_own_crows.end()
                ),
                m_own_crows.end()
            );
#else
#ifdef DEBUG
           // std::sort(m_primary_crows.begin(), m_primary_crows.end());
         //   VERIFY(std::unique(m_primary_crows.begin(),
           //     m_primary_crows.end()) == m_primary_crows.end());
            auto debug_crows = m_primary_crows;

std::sort(debug_crows.begin(), debug_crows.end());

VERIFY(std::adjacent_find(debug_crows.begin(),
    debug_crows.end()) == debug_crows.end());
#endif // ifdef DEBUG
#endif

            stats.Crows = m_primary_crows.size();
            Objects* workload;
            if (!psDeviceFlags.test(rsDisableObjectsAsCrows))
                workload = &m_primary_crows;
            else
            {
                workload = &objects_active;
                clear_crow_vec(m_primary_crows);
            }

            stats.Update.Begin();
            stats.Active = objects_active.size();
            stats.Total = objects_active.size() + objects_sleeping.size();

            u32 const objects_count = workload->size();
            IGameObject** objects = (IGameObject**)xr_alloca(objects_count * sizeof(IGameObject*));
            std::copy(workload->begin(), workload->end(), objects);

            m_primary_crows.clear();

            IGameObject** b = objects;
            IGameObject** e = objects + objects_count;
            for (IGameObject** i = b; i != e; ++i)
            {
                (*i)->IAmNotACrowAnyMore();
                (*i)->SetCrowUpdateFrame(u32(-1));
            }

            for (IGameObject** i = b; i != e; ++i)
            {
                (*i)->PreUpdateCL();
                SingleUpdate(*i);
            }

            //--#SM+#-- PostUpdateCL для всех клиентских объектов [for crowed and non-crowed]
            for (auto& object : objects_active)
                object->PostUpdateCL(false);

            for (auto& object : objects_sleeping)
                object->PostUpdateCL(true);

            stats.Update.End();
        }
    }

    // Destroy

    if (!destroy_queue.empty())
{
    // The actual relcase/delete path, including the no-op filter, is enabled
    // in every configuration. Only diagnostic work is compiled under DEBUG.
    const size_t queueSize = destroy_queue.size();
#if defined(DEBUG) && XRAY_ENABLE_LEGACY_RELCASE_PROFILE
    ZoneScopedN("net_Relcase");
    CTimer tTotal, tPhase;
    tTotal.Start();
    const u32 callsPerReceiver = (u32)queueSize;

    // ---------------------------------------------------------
    // RELCASE PROFILING STRUCTURES
    // ---------------------------------------------------------

    struct RelcaseStat
    {
        u32 receivers;
        u32 calls;
        u32 skippedReceivers{};
        u32 skippedCalls{};

        u32 activeReceivers;
        u32 sleepingReceivers;

        u32 slowReceivers;

        float totalMs;
        float activeMs;
        float sleepingMs;

        float maxReceiverMs;
        u32 maxObjectId;
        xr_string maxObjectName;

        RelcaseStat()
            : receivers(0),
              calls(0),
              activeReceivers(0),
              sleepingReceivers(0),
              slowReceivers(0),
              totalMs(0.f),
              activeMs(0.f),
              sleepingMs(0.f),
              maxReceiverMs(0.f),
              maxObjectId(0)
        {}
    };

    struct RelcaseSlowInfo
    {
        u32 id;
        float timeMs;
        bool active;

        xr_string name;
        xr_string sect;

        RelcaseSlowInfo()
            : id(0),
              timeMs(0.f),
              active(false)
        {}
    };

    xr_map<xr_string, RelcaseStat> relStat;
    xr_vector<RelcaseSlowInfo> relcaseSlow;

    u32 relcaseReceivers = 0;
    u32 relcaseCalls = 0;
    u32 relcaseSkippedReceivers = 0;
    u32 relcaseSkippedCalls = 0;

    float relcaseCallTimeMs = 0.f;
#endif // DEBUG

    // ---------------------------------------------------------
    // RELCASE
    // ---------------------------------------------------------

    auto relcaseAll = [&](Objects& list, [[maybe_unused]] bool activeList)
    {
        for (auto oit = list.begin(); oit != list.end(); ++oit)
        {
            IGameObject* receiver = *oit;

            // Check once per receiver/batch, before touching any destroyed
            // object's Lua wrapper. Native cleanup and real Lua handlers keep
            // the original call order; only verified no-op receivers are skipped.
            if (receiver->can_skip_net_relcase())
            {
#if defined(DEBUG) && XRAY_ENABLE_LEGACY_RELCASE_PROFILE
                ++relcaseSkippedReceivers;
                relcaseSkippedCalls += callsPerReceiver;
                auto& skipped = relStat[receiver->cNameSect().c_str()];
                ++skipped.skippedReceivers;
                skipped.skippedCalls += callsPerReceiver;
#endif
                continue;
            }

#if defined(DEBUG) && XRAY_ENABLE_LEGACY_RELCASE_PROFILE
            // Measure only net_Relcase calls.
            CTimer tReceiver;
            tReceiver.Start();
#endif // DEBUG

            {
                // One timer per receiver batch, not per receiver/destroyed pair.
                XR_STUTTER_DISABLED_SCOPE(Relcase, "net_Relcase.receiver_batch",
                    receiver->cNameSect().c_str(), receiver->ID(), queueSize);
                for (size_t it = queueSize; it > 0; --it)
                {
                    receiver->net_Relcase(destroy_queue[it - 1]);
                }
            }

#if defined(DEBUG) && XRAY_ENABLE_LEGACY_RELCASE_PROFILE
            const float msReceiver =
                tReceiver.GetElapsed_sec() * 1000.f;

            // Total time of measured receiver loops.
            relcaseCallTimeMs += msReceiver;

            ++relcaseReceivers;
            relcaseCalls += callsPerReceiver;

            // -------------------------------------------------
            // SECTION STATISTICS
            // -------------------------------------------------

            const char* name = receiver->cName().c_str();
            const char* sect = receiver->cNameSect().c_str();

            auto& s = relStat[sect];

            ++s.receivers;
            s.calls += callsPerReceiver;
            s.totalMs += msReceiver;

            if (activeList)
            {
                ++s.activeReceivers;
                s.activeMs += msReceiver;
            }
            else
            {
                ++s.sleepingReceivers;
                s.sleepingMs += msReceiver;
            }

            // Find the slowest receiver in this section.
            if (msReceiver > s.maxReceiverMs)
            {
                s.maxReceiverMs = msReceiver;
                s.maxObjectId = receiver->ID();
                s.maxObjectName = name;
            }

            // -------------------------------------------------
            // SLOW RECEIVERS
            // -------------------------------------------------

            if (msReceiver > 1.f)
            {
                ++s.slowReceivers;

                // Defer Msg() until after timing the whole phase.
                RelcaseSlowInfo info;

                info.id = receiver->ID();
                info.name = name;
                info.sect = sect;
                info.timeMs = msReceiver;
                info.active = activeList;

                relcaseSlow.push_back(info);
            }
#endif // DEBUG
        }
    };

#if defined(DEBUG) && XRAY_ENABLE_LEGACY_RELCASE_PROFILE
    // Measure actual relcase phase wall time.
    CTimer tRelcaseWall;
    tRelcaseWall.Start();
#endif // DEBUG

    {
        XR_STUTTER_DISABLED_SCOPE(Relcase, "net_Relcase.all_receivers", "", 0, queueSize);
        relcaseAll(objects_active, true);
        relcaseAll(objects_sleeping, false);
    }

#if defined(DEBUG) && XRAY_ENABLE_LEGACY_RELCASE_PROFILE
    const float msObjRelcase =
        tRelcaseWall.GetElapsed_sec() * 1000.f;

    // Difference between wall time and measured receiver loops.
    float msRelcaseProfileExtra =
        msObjRelcase - relcaseCallTimeMs;

    if (msRelcaseProfileExtra < 0.f)
        msRelcaseProfileExtra = 0.f;

    // ---------------------------------------------------------
    // RELCASE SLOW LOG
    // ---------------------------------------------------------
    #if defined(DEBUG) && XRAY_ENABLE_LEGACY_RELCASE_PROFILE
    for (const auto& info : relcaseSlow)
  
    {
        Msg(
            "RELCASE_SLOW frame=%u list=%s "
            "id=%u name=%s sect=%s time=%.2f ms calls=%u",
            Device.dwFrame,
            info.active ? "active" : "sleeping",
            info.id,
            info.name.c_str(),
            info.sect.c_str(),
            info.timeMs,
            callsPerReceiver
        );
        
    }
    #endif // DEBUG


    // ---------------------------------------------------------
    // RELCASE SECTION STATISTICS
    // ---------------------------------------------------------

    // Emitted below after sampling total time, outside the measured phases.

#endif // DEBUG
    // ---------------------------------------------------------
    // SOUND RELCASE
    // ---------------------------------------------------------

#if defined(DEBUG) && XRAY_ENABLE_LEGACY_RELCASE_PROFILE
    tPhase.Start();
#endif // DEBUG

    for (size_t it = queueSize; it > 0; --it)
    {
        g_pGameLevel->Sound->object_relcase(destroy_queue[it - 1]);
    }

#if defined(DEBUG) && XRAY_ENABLE_LEGACY_RELCASE_PROFILE
    const float msSound =
        tPhase.GetElapsed_sec() * 1000.f;
#endif // DEBUG

    // ---------------------------------------------------------
    // RELCASE CALLBACKS
    // ---------------------------------------------------------

#if defined(DEBUG) && XRAY_ENABLE_LEGACY_RELCASE_PROFILE
    tPhase.Start();
#endif // DEBUG

    RELCASE_CALLBACK_VEC::iterator it =
        m_relcase_callbacks.begin();

    const RELCASE_CALLBACK_VEC::iterator ite =
        m_relcase_callbacks.end();

    for (; it != ite; ++it)
    {
        VERIFY(*(*it).m_ID == (it - m_relcase_callbacks.begin()));

        for (auto& dit : destroy_queue)
        {
            (*it).m_Callback(dit);
        }
    }

#if defined(DEBUG) && XRAY_ENABLE_LEGACY_RELCASE_PROFILE
    const float msCallbacks =
        tPhase.GetElapsed_sec() * 1000.f;
#endif // DEBUG

    // ---------------------------------------------------------
    // HUD RELCASE
    // ---------------------------------------------------------

#if defined(DEBUG) && XRAY_ENABLE_LEGACY_RELCASE_PROFILE
    tPhase.Start();
#endif // DEBUG

    for (auto& dit : destroy_queue)
    {
        g_pGameLevel->pHUD->net_Relcase(dit);
    }

#if defined(DEBUG) && XRAY_ENABLE_LEGACY_RELCASE_PROFILE
    const float msHud =
        tPhase.GetElapsed_sec() * 1000.f;
#endif // DEBUG

    // ---------------------------------------------------------
    // DESTROY OBJECTS
    // ---------------------------------------------------------

#if defined(DEBUG) && XRAY_ENABLE_LEGACY_RELCASE_PROFILE
    tPhase.Start();
#endif // DEBUG

#if defined(DEBUG) && XRAY_ENABLE_LEGACY_RELCASE_PROFILE
    float msDestroyObjects = 0.f;
    float msNetDestroyTotal = 0.f;
    float msDeleteTotal = 0.f;
#endif // DEBUG

    for (size_t it = queueSize; it > 0; --it)
    {
        IGameObject* O = destroy_queue[it - 1];

#if defined(DEBUG) && XRAY_ENABLE_LEGACY_RELCASE_PROFILE
        if (debug_destroy)
        {
            Msg(
                "Destroying object[%x][%x] [%d][%s] frame[%d]",
                dynamic_cast<void*>(O),
                O,
                O->ID(),
                O->cName().c_str(),
                Device.dwFrame
            );
        }
#endif // DEBUG

#if defined(DEBUG) && XRAY_ENABLE_LEGACY_RELCASE_PROFILE
        // Save information before destruction.
        string256 nm, sect;

        xr_strcpy(nm, O->cName().c_str());
        xr_strcpy(sect, O->cNameSect().c_str());

        const u32 id = O->ID();

        CTimer tObj;
        tObj.Start();

        CTimer tNet;
        tNet.Start();

#endif // DEBUG
        O->net_Destroy();

#if defined(DEBUG) && XRAY_ENABLE_LEGACY_RELCASE_PROFILE
        const float msNet =
            tNet.GetElapsed_sec() * 1000.f;

        CTimer tDel;
        tDel.Start();

#endif // DEBUG
        Destroy(O);

#if defined(DEBUG) && XRAY_ENABLE_LEGACY_RELCASE_PROFILE
        const float msDel =
            tDel.GetElapsed_sec() * 1000.f;

        const float msObj =
            tObj.GetElapsed_sec() * 1000.f;

        msNetDestroyTotal += msNet;
        msDeleteTotal += msDel;
        msDestroyObjects += msObj;

        if (msObj > 0.5f)
        {
            /*Msg(
                //"DESTROY_SLOW frame=%u "
                "id=%u name=%s sect=%s "
                "time=%.2f "
                "net_Destroy=%.2f "
                "Destroy=%.2f ms",

                Device.dwFrame,
                id,
                nm,
                sect,
                msObj,
                msNet,
                msDel
            );*/
        }
#endif // DEBUG
    }

#if defined(DEBUG) && XRAY_ENABLE_LEGACY_RELCASE_PROFILE
    const float msDestroy =
        tPhase.GetElapsed_sec() * 1000.f;

    float msDestroyProfileExtra =
        msDestroy - msDestroyObjects;

    if (msDestroyProfileExtra < 0.f)
        msDestroyProfileExtra = 0.f;

    // ---------------------------------------------------------
    // TOTAL STATISTICS
    // ---------------------------------------------------------

    const float msAll =
        tTotal.GetElapsed_sec() * 1000.f;
    #if defined(DEBUG) && XRAY_ENABLE_LEGACY_RELCASE_PROFILE
    // Report aggregate section costs after all timings have been captured.
    // Each row includes all receivers in that section, not only slow objects.
    for (const auto& kv : relStat)
    {
        const RelcaseStat& s = kv.second;
        if (s.totalMs <= 1.f && s.skippedReceivers == 0)
            continue;

        const float avgReceiverUs = s.receivers ? s.totalMs * 1000.f / s.receivers : 0.f;
        const float avgCallUs = s.calls ? s.totalMs * 1000.f / s.calls : 0.f;
        Msg(
            "RELCASE_SECT frame=%u sect=%s "
            "receivers=%u calls=%u skipped_receivers=%u skipped_calls=%u total=%.2f ms "
            "avg_receiver=%.1f us avg_call=%.2f us "
            "max=%.2f ms max_id=%u max_name=%s slow=%u "
            "active=%u/%.2fms sleeping=%u/%.2fms",
            Device.dwFrame,
            kv.first.c_str(),
            s.receivers,
            s.calls,
            s.skippedReceivers,
            s.skippedCalls,
            s.totalMs,
            avgReceiverUs,
            avgCallUs,
            s.maxReceiverMs,
            s.maxObjectId,
            s.maxObjectName.c_str(),
            s.slowReceivers,
            s.activeReceivers,
            s.activeMs,
            s.sleepingReceivers,
            s.sleepingMs
        );
    }

    if (msAll > 2.f)
    {
        Msg(
            "DESTROY_STAT frame=%u "
            "queue=%u active=%u sleeping=%u | "

            "total=%.2f "

            "objRelcase=%.2f "
            "relcaseCallTime=%.2f "
            "relcaseProfileExtra=%.2f "
            "relcaseReceivers=%u "
            "relcaseCalls=%u "
            "relcaseSkippedReceivers=%u relcaseSkippedCalls=%u "

            "sound=%.2f "
            "callbacks=%.2f "
            "hud=%.2f "

            "destroy=%.2f "
            "destroyObjects=%.2f "
            "net_Destroy=%.2f "
            "Destroy=%.2f "
            "destroyProfileExtra=%.2f ms",

            Device.dwFrame,

            (u32)queueSize,
            (u32)objects_active.size(),
            (u32)objects_sleeping.size(),

            msAll,

            msObjRelcase,
            relcaseCallTimeMs,
            msRelcaseProfileExtra,
            relcaseReceivers,
            relcaseCalls,
            relcaseSkippedReceivers,
            relcaseSkippedCalls,

            msSound,
            msCallbacks,
            msHud,

            msDestroy,
            msDestroyObjects,
            msNetDestroyTotal,
            msDeleteTotal,
            msDestroyProfileExtra
        );
    }
    #endif // DEBUG
#endif // DEBUG
    destroy_queue.clear();

     }
}

void CObjectList::net_Register(IGameObject* O)
{
    R_ASSERT(O);
    R_ASSERT(O->ID() < 0xffff);

    map_NETID[O->ID()] = O;
    //. map_NETID.insert(std::make_pair(O->ID(),O));
    // Msg ("-------------------------------- Register: %s",O->cName());
}

void CObjectList::net_Unregister(IGameObject* O)
{
    // R_ASSERT (O->ID() < 0xffff);
    if (O->ID() < 0xffff) // demo_spectator can have 0xffff
        map_NETID[O->ID()] = NULL;
    /*
     xr_map<u32,IGameObject*>::iterator it = map_NETID.find(O->ID());
     if ((it!=map_NETID.end()) && (it->second == O)) {
     // Msg ("-------------------------------- Unregster: %s",O->cName());
     map_NETID.erase(it);
     }
     */
}

int g_Dump_Export_Obj = 0;

u32 CObjectList::net_Export(NET_Packet* _Packet, u32 start, u32 max_object_size)
{
    if (g_Dump_Export_Obj)
        Msg("---- net_export --- ");

    NET_Packet& Packet = *_Packet;
    u32 position;
    for (; start < objects_active.size() + objects_sleeping.size(); start++)
    {
        IGameObject* P =
            (start < objects_active.size()) ? objects_active[start] : objects_sleeping[start - objects_active.size()];
        if (P->net_Relevant() && !P->getDestroy())
        {
            Packet.w_u16(u16(P->ID()));
            Packet.w_chunk_open8(position);
            // Msg ("cl_export: %d '%s'",P->ID(),*P->cName());
            P->net_Export(Packet);

#ifdef DEBUG
            {
                u32 size = u32(Packet.w_tell() - position) - sizeof(u8);
                if (size >= 256)
                {
                    xrDebug::Fatal(DEBUG_INFO, "Object [%s][%d] exceed network-data limit\n size=%d, Pend=%d, Pstart=%d",
                    P->cName().c_str(), P->ID(), size, Packet.w_tell(), position);
                }
            }
#endif
            if (g_Dump_Export_Obj)
            {
                u32 size = u32(Packet.w_tell() - position) - sizeof(u8);
                Msg("* %s : %d", P->cNameSect().c_str(), size);
            }
            Packet.w_chunk_close8(position);
            // if (0==(--count))
            // break;
            if (max_object_size >= (NET_PacketSizeLimit - Packet.w_tell()))
                break;
        }
    }
    if (g_Dump_Export_Obj)
        Msg("------------------- ");
    return start + 1;
}

int g_Dump_Import_Obj = 0;

void CObjectList::net_Import(NET_Packet* Packet)
{
    if (g_Dump_Import_Obj)
        Msg("---- net_import --- ");

    while (!Packet->r_eof())
    {
        u16 ID;
        Packet->r_u16(ID);
        u8 size;
        Packet->r_u8(size);
        IGameObject* P = net_Find(ID);
        if (P)
        {
            u32 rsize = Packet->r_tell();

            P->net_Import(*Packet);

            if (g_Dump_Import_Obj)
                Msg("* %s : %d - %d", P->cNameSect().c_str(), size, Packet->r_tell() - rsize);
        }
        else
            Packet->r_advance(size);
    }

    if (g_Dump_Import_Obj)
        Msg("------------------- ");
}

/*
IGameObject* CObjectList::net_Find(u16 ID)
{

xr_map<u32,IGameObject*>::iterator it = map_NETID.find(ID);
return (it==map_NETID.end())?0:it->second;
}
*/
void CObjectList::Load()
{
    R_ASSERT(/*map_NETID.empty() &&*/ objects_active.empty() && destroy_queue.empty() && objects_sleeping.empty());
}

void CObjectList::Unload()
{
    ZoneScoped;

    if (objects_sleeping.size() || objects_active.size())
        Msg("! objects-leaked: %d", objects_sleeping.size() + objects_active.size());

    // Destroy objects
    while (objects_sleeping.size())
    {
        IGameObject* O = objects_sleeping.back();
        Msg("! [%x] s[%4d]-[%s]-[%s]", O, O->ID(), O->cNameSect().c_str(), O->cName().c_str());
        O->setDestroy(true);

#ifdef DEBUG
        if (debug_destroy)
            Msg("Destroying object [%d][%s]", O->ID(), O->cName().c_str());
#endif
        O->net_Destroy();
        Destroy(O);
    }
    while (objects_active.size())
    {
        IGameObject* O = objects_active.back();
        Msg("! [%x] a[%4d]-[%s]-[%s]", O, O->ID(), O->cNameSect().c_str(), O->cName().c_str());
        O->setDestroy(true);

#ifdef DEBUG
        if (debug_destroy)
            Msg("Destroying object [%d][%s]", O->ID(), O->cName().c_str());
#endif
        O->net_Destroy();
        Destroy(O);
    }
}

IGameObject* CObjectList::Create(pcstr name)
{
    IGameObject* O = g_pGamePersistent->ObjectPool.create(name);
    // Msg("CObjectList::Create [%x]%s", O, name);
    objects_sleeping.push_back(O);
    return O;
}

void CObjectList::Destroy(IGameObject* game_obj)
{
    if (nullptr == game_obj)
        return;
    net_Unregister(game_obj);

    {
        // Always remove the object from list of own crows. The object may be not a crow.
        auto iter = std::find(m_primary_crows.begin(), m_primary_crows.end(), game_obj);
        if (iter != m_primary_crows.end())
            m_primary_crows.erase(iter);

        for (auto& crows_list : m_secondary_crows)
        {
            auto iter = std::find(crows_list.begin(), crows_list.end(), game_obj);
            if (iter != crows_list.end())
                crows_list.erase(iter);
        }
    }

    // Remove the object from list of active objects if the object is active,
    // either remove it from list of sleeping objects if it is sleeping
    // and throw fatal error if the object is neither active nor sleeping
    auto iter = std::find(objects_active.begin(), objects_active.end(), game_obj);
    if (iter != objects_active.end())
    {
        // this object is active, so remove it from the list
        objects_active.erase(iter);
        // check that the object does not belong to list of sleeping object too
        VERIFY(std::find(objects_sleeping.begin(), objects_sleeping.end(), game_obj) == objects_sleeping.end());
    }
    else
    {
        iter = std::find(objects_sleeping.begin(), objects_sleeping.end(), game_obj);
        if (iter == objects_sleeping.end())
          //  FATAL("! Unregistered object being destroyed");
            xrDebug::DoExit("! Unregistered object being destroyed");
        objects_sleeping.erase(iter);

    }

    g_pGamePersistent->ObjectPool.destroy(game_obj);
}

void CObjectList::relcase_register(RELCASE_CALLBACK cb, int* ID)
{
#ifdef DEBUG
    RELCASE_CALLBACK_VEC::iterator It = std::find(m_relcase_callbacks.begin(), m_relcase_callbacks.end(), cb);
    VERIFY(It == m_relcase_callbacks.end());
#endif
    *ID = m_relcase_callbacks.size();
    m_relcase_callbacks.push_back(SRelcasePair(ID, cb));
}

void CObjectList::relcase_unregister(int* ID)
{
    VERIFY(m_relcase_callbacks[*ID].m_ID == ID);
    m_relcase_callbacks[*ID] = m_relcase_callbacks.back();
    *m_relcase_callbacks.back().m_ID = *ID;
    m_relcase_callbacks.pop_back();
}

void CObjectList::dump_list(Objects& v, pcstr reason)
{
#ifdef DEBUG
    for (auto& it : v)
        Msg("%x - name [%s] ID[%d] parent[%s] getDestroy()=[%s]", it, it->cName().c_str(), it->ID(),
        it->H_Parent() ? it->H_Parent()->cName().c_str() : "", it->getDestroy() ? "yes" : "no");
#endif // #ifdef DEBUG
}

bool CObjectList::dump_all_objects()
{
    dump_list(destroy_queue, "destroy_queue");
    dump_list(objects_active, "objects_active");
    dump_list(objects_sleeping, "objects_sleeping");
    dump_list(m_primary_crows, "m_own_crows");
    for (auto& crows_list : m_secondary_crows)
    {
        dump_list(crows_list, "m_other_crows");
    }
    return false;
}

void CObjectList::register_object_to_destroy(IGameObject* object_to_destroy)
{
    VERIFY(!registered_object_to_destroy(object_to_destroy));
    // Msg("CObjectList::register_object_to_destroy [%x]", object_to_destroy);
    destroy_queue.push_back(object_to_destroy);

    for (auto& it : objects_active)
    {
        IGameObject* O = it;
        if (!O->getDestroy() && O->H_Parent() == object_to_destroy)
        {
            Msg("setDestroy called, but not-destroyed child found parent[%d] child[%d]", object_to_destroy->ID(),
                O->ID(), Device.dwFrame);
            O->setDestroy(true);
        }
    }

    for (auto& it : objects_sleeping)
    {
        IGameObject* O = it;
        if (!O->getDestroy() && O->H_Parent() == object_to_destroy)
        {
            Msg("setDestroy called, but not-destroyed child found parent[%d] child[%d]", object_to_destroy->ID(),
                O->ID(), Device.dwFrame);
            O->setDestroy(true);
        }
    }
}

IC CObjectList::Objects& CObjectList::get_crows()
{
    const size_t list_id = TaskScheduler->GetCurrentWorkerID();
    VERIFY(list_id < m_secondary_crows.size());
    return m_secondary_crows[list_id];
}

void CObjectList::o_crow(IGameObject* O)
{
    Objects& crows = get_crows();
    VERIFY(std::find(crows.begin(), crows.end(), O) == crows.end());
    crows.push_back(O);

    O->SetCrowUpdateFrame(Device.dwFrame);
}

#ifdef DEBUG
bool CObjectList::registered_object_to_destroy(const IGameObject* object_to_destroy) const
{
    return (std::find(destroy_queue.begin(), destroy_queue.end(), object_to_destroy) != destroy_queue.end());
}
#endif // DEBUG
