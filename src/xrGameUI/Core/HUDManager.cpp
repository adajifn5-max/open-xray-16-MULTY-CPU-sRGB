// #include "StdAfx.h"
#include "StdAfx_g.h"
#include "HUDManager.h"
#include "HUDTarget.h"
#include "Actor.h"
#include "xrEngine/IGame_Level.h"
#include "xrEngine/xr_input.h"
#include "GamePersistent.h"
#include "xrGameUI/Menu/MainMenu.h"
#include "xrGameItems/Weapons/Grenade.h"
// #include "Spectator.h"
#include "../../xrGameplay/Spectator.h"
// #include "Car.h"
#include "../../xrGameWorld/Car.h"
#include "UIGameCustom.h"
#include "xrUICore/Cursor/UICursor.h"
// #include "game_cl_base.h"
#include "../../xrGameplay/game_cl_base.h"
// #include "xrGameAI/Monsters/CustomMonster.h"
#include "../../xrGameMonsters/CustomMonster.h"
#include "xrEngine/GameFont.h"
#include "xrUICore/ui_base.h"
#ifdef DEBUG
// #include "PHDebug.h"
#include "../../xrGamePhysics/PHDebug.h"
#endif

Flags32 g_ai_show_health = {0};
extern CUIGameCustom* CurrentGameUI() { return HUD().GetGameUI(); }

//--------------------------------------------------------------------
//CHUDManager::CHUDManager() : m_pHUDTarget(xr_new<CHUDTarget>()) {}
//--------------------------------------------------------------------
CHUDManager::CHUDManager()
    : m_pHUDTarget(xr_new<CHUDTarget>())
{
    m_npc_health_shader->create(
        "hud" DELIMITER "crosshair");
}
CHUDManager::~CHUDManager()
{
    OnDisconnected();

    if (pUIGame)
        pUIGame->UnLoad();

    xr_delete(m_npc_health_font);
    xr_delete(pUIGame);
    xr_delete(m_pHUDTarget);
}

//--------------------------------------------------------------------
void CHUDManager::OnFrame()
{
    ZoneScoped;

    if (!psHUD_Flags.is(HUD_DRAW_RT2))
        return;

    if (!b_online)
        return;

    if (pUIGame)
        pUIGame->OnFrame();

    m_pHUDTarget->CursorOnFrame();
}
//--------------------------------------------------------------------

void CHUDManager::Render_First(u32 context_id)
{
    ZoneScoped;

    if (!psHUD_Flags.is(HUD_WEAPON | HUD_WEAPON_RT | HUD_WEAPON_RT2 | HUD_DRAW_RT2))
        return;
    if (0 == pUIGame)
        return;
    IGameObject* O = g_pGameLevel->CurrentViewEntity();
    if (0 == O)
        return;
    CActor* A = smart_cast<CActor*>(O);
    if (!A || !A->HUDview())
        return;

    // On R1 render only shadow
    // On R2+ render everything
    {
        const auto root = O->H_Root();
        ScopeLock lock{ &render_lock };
        root->renderable_Invisible(GEnv.Render->GenerationIsR1());
        O->renderable_Render(context_id, root);
        root->renderable_Invisible(false);
    }
}

bool need_render_hud()
{
    if (Device.IsAnselActive)
        return false;

    IGameObject* O = g_pGameLevel ? g_pGameLevel->CurrentViewEntity() : NULL;
    if (0 == O)
        return false;

    CActor* A = smart_cast<CActor*>(O);
    if (A && (!A->HUDview() || !A->g_Alive()))
        return false;

    if (smart_cast<CCar*>(O) || smart_cast<CSpectator*>(O))
        return false;

    return true;
}

void CHUDManager::Render_Last(u32 context_id)
{
    ZoneScoped;

    if (!psHUD_Flags.is(HUD_WEAPON | HUD_WEAPON_RT | HUD_WEAPON_RT2 | HUD_DRAW_RT2))
        return;
    if (0 == pUIGame)
        return;

    if (!need_render_hud())
        return;

    IGameObject* O = g_pGameLevel->CurrentViewEntity();
    // hud itself
    {
        const auto root = O->H_Root();
        ScopeLock lock{ &render_lock };
        root->renderable_HUD(true);
        O->OnHUDDraw(context_id, this, root);
        root->renderable_HUD(false);
    }
}

#include "xrGameItems/Weapons/player_hud.h"
bool CHUDManager::RenderActiveItemUIQuery()
{
    if (!psHUD_Flags.is(HUD_DRAW_RT2))
        return false;

    if (!psHUD_Flags.is(HUD_WEAPON | HUD_WEAPON_RT | HUD_WEAPON_RT2))
        return false;

    if (!need_render_hud())
        return false;

    return (g_player_hud && g_player_hud->render_item_ui_query());
}

void CHUDManager::RenderActiveItemUI()
{
    if (!psHUD_Flags.is(HUD_DRAW_RT2))
        return;

    g_player_hud->render_item_ui();
}

void CHUDManager::RenderNpcHealth()
{
    constexpr float bar_width = 60.0f;
    constexpr float bar_height = 5.0f;
    constexpr float text_offset = 2.0f;
    constexpr float world_offset = 0.35f;

    constexpr u32 background_color = 0xFF404040;
    constexpr u32 health_color = 0xFFFFFFFF;
    constexpr u32 batch_size = 64;

    if (!g_pGameLevel)
        return;

    if (!m_npc_health_font)
    {
        m_npc_health_font =
            xr_new<CGameFont>("ui_font_arial_14");

        m_npc_health_font->SetAligment(
            CGameFont::alCenter);

        m_npc_health_font->SetColor(
            health_color);
    }

    auto* render = GEnv.UIRender;
    auto* font = m_npc_health_font;

    const float screen_width = float(Device.dwWidth);
    const float screen_height = float(Device.dwHeight);

    auto draw_rect = [&](float x1, float y1,
                         float x2, float y2,
                         u32 color)
    {
        render->PushPoint(x1, y2, 0, color, 0, 0);
        render->PushPoint(x1, y1, 0, color, 0, 0);
        render->PushPoint(x2, y2, 0, color, 0, 0);

        render->PushPoint(x2, y2, 0, color, 0, 0);
        render->PushPoint(x1, y1, 0, color, 0, 0);
        render->PushPoint(x2, y1, 0, color, 0, 0);
    };

    auto& objects = g_pGameLevel->Objects;

    const u32 object_count = objects.o_count();

    u32 batch_count = 0;

    for (u32 i = 0; i < object_count; ++i)
    {
        auto* object = objects.o_get_by_iterator(i);

        if (!object)
            continue;

        auto* npc = smart_cast<CCustomMonster*>(object);

        if (!npc ||
            npc->getDestroy() ||
            !npc->getReady() ||
            !npc->g_Alive() ||
            !npc->Visual())
        {
            continue;
        }

        const float max_health = npc->GetMaxHealth();

        if (max_health <= 0.0f)
            continue;

        float hp = npc->GetfHealth() / max_health;
        clamp(hp, 0.0f, 1.0f);

        // Position above NPC bounding box.
        const Fbox& bounds = npc->BoundingBox();

        Fvector position;
        bounds.getcenter(position);
        position.y = bounds.vMax.y;

        npc->XFORM().transform_tiny(position);
        position.y += world_offset;

        // World position to clip space.
        Fvector4 world;
        world.set(position.x, position.y,
                  position.z, 1.0f);

        Fvector4 clip;
        Device.mFullTransform.transform(clip, world);

        // Reject objects outside the camera frustum.
        if (!(clip.w > 0.001f &&
              clip.z >= 0.0f &&
              clip.z <= clip.w &&
              clip.x >= -clip.w &&
              clip.x <= clip.w &&
              clip.y >= -clip.w &&
              clip.y <= clip.w))
        {
            continue;
        }

        const float inv_w = 1.0f / clip.w;

        const float screen_x =
            (clip.x * inv_w + 1.0f) *
            screen_width * 0.5f;

        const float screen_y =
            (1.0f - clip.y * inv_w) *
            screen_height * 0.5f;

        const float left =
            screen_x - bar_width * 0.5f;

        const float right = left + bar_width;
        const float bottom = screen_y + bar_height;

        // Start geometry batch.
        if (batch_count == 0)
        {
            render->StartPrimitive(
                batch_size * 12,
                IUIRender::ptTriList,
                UI().m_currentPointType);
        }

        // Background.
        draw_rect(
            left, screen_y,
            right, bottom,
            background_color);

        // Current health.
        draw_rect(
            left, screen_y,
            left + bar_width * hp,
            bottom,
            health_color);

        // Health percentage.
        font->Out(
            screen_x,
            bottom + text_offset,
            "%d%%",
            iFloor(hp * 100.0f + 0.5f));

        ++batch_count;

        if (batch_count == batch_size)
        {
            render->SetShader(*m_npc_health_shader);
            render->FlushPrimitive();

            batch_count = 0;
        }
    }

    // Render remaining bars.
    if (batch_count != 0)
    {
        render->SetShader(*m_npc_health_shader);
        render->FlushPrimitive();
    }

    // Render centered percentage values.
    font->OnRender();
}

extern ENGINE_API bool bShowPauseString;
//отрисовка элементов интерфейса
void CHUDManager::RenderUI()
{
    ZoneScoped;

    if (!psHUD_Flags.is(HUD_DRAW_RT2))
        return;

    if (!b_online)
        return;

    if (true /*|| psHUD_Flags.is(HUD_DRAW | HUD_DRAW_RT)*/)
    {
        HitMarker.Render();
        if (pUIGame)
            pUIGame->Render();

        UI().RenderFont();
    }
    if (g_ai_show_health.test(1u))
        RenderNpcHealth();
    m_pHUDTarget->Render();



    if (Device.Paused() && bShowPauseString)
    {
        CGameFont* pFont = UI().Font().pFontGraffiti50Russian;
        pFont->SetColor(0x80FF0000);
        LPCSTR _str = StringTable().translate("st_game_paused").c_str();

        Fvector2 _pos;
        _pos.set(UI_BASE_WIDTH / 2.0f, UI_BASE_HEIGHT / 2.0f);
        UI().ClientToScreenScaled(_pos);
        pFont->SetAligment(CGameFont::alCenter);
        pFont->Out(_pos.x, _pos.y, _str);
        pFont->OnRender();
    }
}

void CHUDManager::OnEvent(EVENT E, u64 P1, u64 P2) {}
collide::rq_result& CHUDManager::GetCurrentRayQuery() { return m_pHUDTarget->GetRQ(); }
void CHUDManager::SetCrosshairDisp(float dispf, float disps)
{
    m_pHUDTarget->GetHUDCrosshair().SetDispersion(psHUD_Flags.test(HUD_CROSSHAIR_DYNAMIC) ? dispf : disps);
}

#ifdef DEBUG
void CHUDManager::SetFirstBulletCrosshairDisp(float fbdispf)
{
    m_pHUDTarget->GetHUDCrosshair().SetFirstBulletDispertion(fbdispf);
}
#endif

void CHUDManager::ShowCrosshair(bool show) { m_pHUDTarget->ShowCrosshair(show); }
void CHUDManager::HitMarked(const Fvector& dir)
{
    HitMarker.Hit(dir);
}

bool CHUDManager::AddGrenade_ForMark(CGrenade* grn) { return HitMarker.AddGrenade_ForMark(grn); }
void CHUDManager::Update_GrenadeView(Fvector& pos_actor) { HitMarker.Update_GrenadeView(pos_actor); }
void CHUDManager::SetHitmarkType(LPCSTR tex_name) { HitMarker.InitShader(tex_name); }
void CHUDManager::SetGrenadeMarkType(LPCSTR tex_name) { HitMarker.InitShader_Grenade(tex_name); }
// ------------------------------------------------------------------------------------

void CHUDManager::Load()
{
    ZoneScoped;

    if (!pUIGame)
    {
        pUIGame = Game().createGameUI();
    }
    else
    {
        pUIGame->SetClGame(&Game());
    }
}

void CHUDManager::OnUIReset()
{
    ZoneScoped;

    xr_delete(m_npc_health_font);

    pUIGame->HideShownDialogs();

    pUIGame->UnLoad();
    pUIGame->Load();

    pUIGame->OnConnected();
}

void CHUDManager::OnDisconnected()
{
    ZoneScoped;

    b_online = false;
    if (pUIGame)
        Device.seqFrame.Remove(pUIGame);
}

void CHUDManager::OnConnected()
{
    if (b_online)
        return;

    ZoneScoped;

    b_online = true;
    if (pUIGame)
        Device.seqFrame.Add(pUIGame, REG_PRIORITY_LOW - 1000);
}

void CHUDManager::net_Relcase(IGameObject* obj)
{
    ZoneScoped;

    HitMarker.net_Relcase(obj);

    VERIFY(m_pHUDTarget);
    m_pHUDTarget->net_Relcase(obj);
#ifdef DEBUG
    DBG_PH_NetRelcase(obj);
#endif
}

CDialogHolder* CurrentDialogHolder()
{
    if (MainMenu()->IsActive())
        return MainMenu();
    else
        return HUD().GetGameUI();
}
