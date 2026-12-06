#include "StdAfx_g.h"

#if defined(XRAY_NO_GAMESPY)
// Local compatibility implementations for the existing UI/Lua interfaces.
// No GameSpy SDK calls, online authentication, or server discovery.
#include "xrGameSpy/GameSpy_Full.h"
#include "xrGameSpy/GameSpy_GP.h"
#include "xrGameSpy/GameSpy_ATLAS.h"
#include "xrGameSpy/GameSpy_HTTP.h"
#include "xrGameSpy/GameSpy_BrowsersWrapper.h"
#include "xrGameSpy/GameSpy_Browser.h"
#include "xrCore/Threading/ScopeLock.hpp"

CGameSpy_Full::CGameSpy_Full()
    : m_bServicesAlreadyChecked(true), m_pGSA(nullptr), m_pGS_HTTP(nullptr),
      m_pGS_SB(nullptr), m_pGS_GP(nullptr), m_pGS_ATLAS(nullptr)
{
    // Keep local objects alive for the existing menu and offline profile logic.
    // The HTTP object retains the local CD-key validation precondition only.
    m_pGS_HTTP = xr_new<CGameSpy_HTTP>();
    m_pGS_SB = xr_new<CGameSpy_BrowsersWrapper>();
    m_pGS_GP = xr_new<CGameSpy_GP>();
    m_pGS_ATLAS = xr_new<CGameSpy_ATLAS>();
    Msg("* GameSpy services disabled (single-player build)");
}

CGameSpy_Full::~CGameSpy_Full()
{
    xr_delete(m_pGS_HTTP);
    xr_delete(m_pGS_SB);
    xr_delete(m_pGS_GP);
    xr_delete(m_pGS_ATLAS);
}

GSUpdateStatus CGameSpy_Full::Update() { return GSUpdateStatus::OutOfService; }
void CGameSpy_Full::CoreThink(u32) {}

CGameSpy_GP::CGameSpy_GP() : m_GPConnection{} {}
CGameSpy_GP::~CGameSpy_GP() = default;
bool CGameSpy_GP::Init() { return false; }
void CGameSpy_GP::ShutDown() {}
void CGameSpy_GP::Think() {}
void CGameSpy_GP::Disconnect() {}

GPResult CGameSpy_GP::NewUser(shared_str const&, shared_str const&, shared_str const&, shared_str const&, GPCallback, void*)
{ return GP_NETWORK_ERROR; }
GPResult CGameSpy_GP::GetUserNicks(shared_str const&, shared_str const&, GPCallback, void*)
{ return GP_NETWORK_ERROR; }
GPResult CGameSpy_GP::Connect(shared_str const&, shared_str const&, shared_str const&, GPCallback, void*)
{ return GP_NETWORK_ERROR; }
GPResult CGameSpy_GP::ProfileSearch(shared_str const&, shared_str const&, shared_str const&, GPCallback, void*)
{ return GP_NETWORK_ERROR; }
GPResult CGameSpy_GP::SuggestUNicks(shared_str const&, GPCallback, void*)
{ return GP_NETWORK_ERROR; }
GPResult CGameSpy_GP::DeleteProfile(GPCallback, void*) { return GP_NETWORK_ERROR; }
GPResult CGameSpy_GP::GetLoginTicket(char loginTicket[GP_LOGIN_TICKET_LEN])
{
    if (loginTicket)
        loginTicket[0] = '\0';
    return GP_NETWORK_ERROR;
}
GPResult CGameSpy_GP::SetUniqueNick(shared_str const&, GPCallback, void*) { return GP_NETWORK_ERROR; }
shared_str CGameSpy_GP::TryToTranslate(GPResult const&) { return "mp_gp_network_error"; }

CGameSpy_ATLAS::CGameSpy_ATLAS() : m_interface{} {}
CGameSpy_ATLAS::~CGameSpy_ATLAS() = default;
void CGameSpy_ATLAS::Think() {}
u32 CGameSpy_ATLAS::WSLoginProfile(shared_str const&, shared_str const&, shared_str const&, WSLoginCallback callback, void* userData)
{
    if (callback)
        callback(GHTTPConnectFailed, nullptr, userData);
    return u32(-1);
}
shared_str const CGameSpy_ATLAS::TryToTranslate(GHTTPResult) { return "mp_gamespy_http_error"; }
shared_str const CGameSpy_ATLAS::TryToTranslate(WSLoginValue) { return "mp_gamespy_ws_login_error"; }
shared_str const CGameSpy_ATLAS::TryToTranslate(SCResult) { return "mp_gamespy_atlas_error"; }

CGameSpy_HTTP::CGameSpy_HTTP() : m_LastRequest(-1) {}
CGameSpy_HTTP::~CGameSpy_HTTP() = default;
void CGameSpy_HTTP::StartUp() {}
void CGameSpy_HTTP::CleanUp() {}
void CGameSpy_HTTP::Think() {}
void CGameSpy_HTTP::StopDownload() {}
void CGameSpy_HTTP::DownloadFile(LPCSTR, LPCSTR, CompletionCallback& completed, ProgressCallback&)
{
    if (completed)
        completed(false);
}

// No CGameSpy_Browser instances are created. Its destructor is needed by the
// wrapper's existing vector of unique_ptrs, which remains empty.
CGameSpy_Browser::~CGameSpy_Browser() = default;
CGameSpy_BrowsersWrapper::CGameSpy_BrowsersWrapper() = default;
CGameSpy_BrowsersWrapper::~CGameSpy_BrowsersWrapper() = default;

CGameSpy_BrowsersWrapper::SubscriberIdx CGameSpy_BrowsersWrapper::SubscribeUpdates(UpdateCallback updateCb)
{
    ScopeLock sl(&updates_subscriptions_lock);
    for (size_t i = 0; i < updates_subscriptions.size(); ++i)
    {
        if (updates_subscriptions[i].empty())
        {
            updates_subscriptions[i] = updateCb;
            return i;
        }
    }
    updates_subscriptions.push_back(updateCb);
    return updates_subscriptions.size() - 1;
}
bool CGameSpy_BrowsersWrapper::UnsubscribeUpdates(SubscriberIdx idx)
{
    ScopeLock sl(&updates_subscriptions_lock);
    if (idx >= updates_subscriptions.size() || updates_subscriptions[idx].empty())
        return false;
    updates_subscriptions[idx].clear();
    return true;
}
GSUpdateStatus CGameSpy_BrowsersWrapper::RefreshList_Full(bool, const char*) { return GSUpdateStatus::OutOfService; }
void CGameSpy_BrowsersWrapper::RefreshQuick(int) {}
bool CGameSpy_BrowsersWrapper::HasAllKeys(int) { return false; }
bool CGameSpy_BrowsersWrapper::CheckDirectConnection(int) { return false; }
int CGameSpy_BrowsersWrapper::GetServersCount() { return 0; }
void CGameSpy_BrowsersWrapper::GetServerInfoByIndex(ServerInfo*, int)
{
    // No valid server indices exist in this build.
    R_ASSERT2(false, "GameSpy server list is disabled");
}
void* CGameSpy_BrowsersWrapper::GetServerByIndex(int) { return nullptr; }
bool CGameSpy_BrowsersWrapper::GetBool(void*, int, bool defaultValue) { return defaultValue; }
int CGameSpy_BrowsersWrapper::GetInt(void*, int, int defaultValue) { return defaultValue; }
float CGameSpy_BrowsersWrapper::GetFloat(void*, int, float defaultValue) { return defaultValue; }
GSUpdateStatus CGameSpy_BrowsersWrapper::Update() { return GSUpdateStatus::OutOfService; }

// Original local version and game ID, without importing xrGameSpy.dll.
const char* GetGameVersion() { return GAME_VERSION; }
void GetGameID(int* GameID, int verID)
{
    *GameID = int(GAMESPY_GAMEID);
#ifdef DEMO_BUILD
    switch (verID)
    {
    case 1: *GameID = int(1067); break;
    case 2: *GameID = int(1576); break;
    case 3: *GameID = int(1620); break;
    default: *GameID = int(GAMESPY_GAMEID); break;
    }
#endif
}
#endif // XRAY_NO_GAMESPY
