// #include "stdafx.h"
#include "stdafx_e.h"
#include "EventAPI.h"
#include "XR_IOConsole.h"
#include "xrCore/Threading/ScopeLock.hpp"
extern void msRead();
extern void msCreate(pcstr name);

//---------------------------------------------------------------------
class ENGINE_API CEvent
{
    friend class CEventAPI;

private:
    char* Name;
    xr_vector<IEventReceiver*> Handlers;
    u32 dwRefCount;
    size_t m_signalDepth = 0;
public:
    CEvent(const char* S);
    ~CEvent();

    pcstr GetFull() { return Name; }
    u32 RefCount() { return dwRefCount; }
    bool Equal(CEvent& E) { return xr_stricmp(Name, E.Name) == 0; }
    void Attach(IEventReceiver* H)
    {
        if (std::find(Handlers.begin(), Handlers.end(), H) == Handlers.end())
            Handlers.push_back(H);
    }
    /*void Detach(IEventReceiver* H)
    {
        xr_vector<IEventReceiver*>::iterator I = std::find(Handlers.begin(), Handlers.end(), H);
        if (I != Handlers.end())
            Handlers.erase(I);
    }
    void Signal(u64 P1, u64 P2)
    {
        for (u32 I = 0; I < Handlers.size(); I++)
            Handlers[I]->OnEvent(this, P1, P2);
    }*/
    void Detach(IEventReceiver* H)
{
    auto I = std::find(
        Handlers.begin(), Handlers.end(), H);

    if (I == Handlers.end())
        return;

    if (m_signalDepth != 0)
        *I = nullptr;
    else
        Handlers.erase(I);
}

void Signal(u64 P1, u64 P2)
{
    ++m_signalDepth;

    struct SignalGuard
    {
        CEvent& event;

        ~SignalGuard()
        {
            if (--event.m_signalDepth == 0)
            {
                auto& handlers = event.Handlers;

                handlers.erase(
                    std::remove(
                        handlers.begin(),
                        handlers.end(),
                        nullptr),
                    handlers.end());
            }
        }
    } guard{ *this };

    const size_t count = Handlers.size();

    for (size_t i = 0; i < count; ++i)
    {
        auto* handler = Handlers[i];

        if (handler)
            handler->OnEvent(this, P1, P2);
    }
}
};
namespace
{
struct EventReference
{
    CEventAPI& api;
    EVENT event;

    ~EventReference()
    {
        api.Destroy(event);
    }
};
}
//-----------------------------------------
CEvent::CEvent(const char* S)
{
    Name = xr_strdup(S);
    xr_strupr(Name);
    dwRefCount = 1;
}
CEvent::~CEvent() { xr_free(Name); }
//-----------------------------------------
IC bool ev_sort(CEvent* E1, CEvent* E2) { return E1->GetFull() < E2->GetFull(); }
void CEventAPI::Dump()
{
    std::sort(Events.begin(), Events.end(), ev_sort);
    for (u32 i = 0; i < Events.size(); i++)
        Msg("* [%d] %s", Events[i]->RefCount(), Events[i]->GetFull());
}

EVENT CEventAPI::Create(const char* N)
{
    CS.Enter();
    CEvent E(N);
    for (xr_vector<CEvent*>::iterator I = Events.begin(); I != Events.end(); ++I)
    {
        if ((*I)->Equal(E))
        {
            EVENT F = *I;
            F->dwRefCount++;
            CS.Leave();
            return F;
        }
    }

    EVENT X = xr_new<CEvent>(N);
    Events.push_back(X);
    CS.Leave();
    return X;
}
//void CEventAPI::Destroy(EVENT& E)
//{
//    CS.Enter();
//    E->dwRefCount--;
//    if (E->dwRefCount == 0)
//    {
//        xr_vector<CEvent*>::iterator I = std::find(Events.begin(), Events.end(), E);
//        R_ASSERT(I != Events.end());
//        Events.erase(I);
//        xr_delete(E);
//    }
//    CS.Leave();
//}
void CEventAPI::Destroy(EVENT& E)
{
    ScopeLock lock(&CS);

    if (!E)
        return;

    EVENT event = E;
    E = nullptr;

    if (--event->dwRefCount == 0)
    {
        auto I = std::find(
            Events.begin(), Events.end(), event);

        R_ASSERT(I != Events.end());

        Events.erase(I);

        xr_delete(event);
    }
}
EVENT CEventAPI::Handler_Attach(const char* N, IEventReceiver* H)
{
    CS.Enter();
    EVENT E = Create(N);
    E->Attach(H);
    CS.Leave();
    return E;
}

void CEventAPI::Handler_Detach(EVENT& E, IEventReceiver* H)
{
    if (0 == E)
        return;
    CS.Enter();
    E->Detach(H);
    Destroy(E);
    CS.Leave();
}
//void CEventAPI::Signal(EVENT E, u64 P1, u64 P2)
//{
//    CS.Enter();
//    E->Signal(P1, P2);
//    CS.Leave();
//}
void CEventAPI::Signal(EVENT E, u64 P1, u64 P2)
{
    ScopeLock lock(&CS);

    if (!E)
        return;

    ++E->dwRefCount;

    EventReference reference{ *this, E };

    E->Signal(P1, P2);
}
//void CEventAPI::Signal(pcstr N, u64 P1, u64 P2)
//{
//    CS.Enter();
//    EVENT E = Create(N);
//    Signal(E, P1, P2);
//    Destroy(E);
//    CS.Leave();
//}
void CEventAPI::Signal(pcstr N, u64 P1, u64 P2)
{
    ScopeLock lock(&CS);

    EventReference reference{ *this, Create(N) };

    Signal(reference.event, P1, P2);
}
void CEventAPI::Defer(EVENT E, u64 P1, u64 P2)
{
    CS.Enter();
    E->dwRefCount++;
    Events_Deferred.push_back(Deferred());
    Events_Deferred.back().E = E;
    Events_Deferred.back().P1 = P1;
    Events_Deferred.back().P2 = P2;
    CS.Leave();
}
void CEventAPI::Defer(pcstr N, u64 P1, u64 P2)
{
    CS.Enter();
    EVENT E = Create(N);
    Defer(E, P1, P2);
    Destroy(E);
    CS.Leave();
}

#ifdef DEBUG
void msParse(pcstr c)
{
    if (0 == xr_stricmp(c, "exit"))
    {
        Console->Execute("quit");
    }
    if (0 == xr_stricmp(c, "quit"))
    {
#ifdef XR_PLATFORM_WINDOWS // XXX: fix
        TerminateProcess(GetCurrentProcess(), 0);
        Console->Execute("quit");
#endif
    }
}
#endif

void CEventAPI::OnFrame()
{
    ZoneScoped;

#ifdef DEBUG
    msRead();
#endif
   /* CS.Enter();
    if (Events_Deferred.empty())
    {
        CS.Leave();
        return;
    }
    for (u32 I = 0; I < Events_Deferred.size(); I++)
    {
        Deferred& DEF = Events_Deferred[I];
        Signal(DEF.E, DEF.P1, DEF.P2);
        Destroy(Events_Deferred[I].E);
    }
    Events_Deferred.clear();
    CS.Leave();*/
    ScopeLock lock(&CS);

if (m_processingDeferred)
    return;

m_processingDeferred = true;

struct ProcessingGuard
{
    bool& active;

    ~ProcessingGuard()
    {
        active = false;
    }
} processing{ m_processingDeferred };

struct DeferredCompletion
{
    CEventAPI& api;
    size_t index;

    ~DeferredCompletion()
    {
        api.Destroy(api.Events_Deferred[index].E);
    }
};

for (size_t i = 0; i < Events_Deferred.size(); ++i)
{
    const Deferred def = Events_Deferred[i];

    if (!def.E)
        continue;

    DeferredCompletion completion{ *this, i };

    Signal(def.E, def.P1, def.P2);
}

Events_Deferred.clear();
}

bool CEventAPI::Peek(pcstr EName)
{
    CS.Enter();
    if (Events_Deferred.empty())
    {
        CS.Leave();
        return false;
    }
    for (u32 I = 0; I < Events_Deferred.size(); I++)
    {
        Deferred& DEF = Events_Deferred[I];
     //   if (xr_stricmp(DEF.E->GetFull(), EName) == 0)
        if (DEF.E && xr_stricmp(DEF.E->GetFull(), EName) == 0)
        {
            CS.Leave();
            return true;
        }
    }
    CS.Leave();
    return false;
}

void CEventAPI::_destroy()
{
    Dump();
    if (Events.empty())
        Events.clear();
    if (Events_Deferred.empty())
        Events_Deferred.clear();
}
