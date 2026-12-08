#include "stdafx.h"
#pragma hdrstop

#include "LightTrack.h"
#include "xrEngine/IRenderable.h"

// #if defined(USE_DX11)
#include <DirectXMath.h>
#include <intrin.h>
// #endif

namespace xray::render::RENDER_NAMESPACE
{
void CBackend::OnFrameEnd()
{
    if (!GEnv.isDedicatedServer)
    {
// #if defined(USE_DX11)
        HW.get_context(CHW::IMM_CTX_ID)->ClearState();
// #endif
        Invalidate();
    }
}

void CBackend::OnFrameBegin()
{
    if (!GEnv.isDedicatedServer)
    {
        PGO(Msg("PGO:*****frame[%d]*****", Device.dwFrame));

// #ifndef USE_DX9
        Invalidate();
        // DX9 sets base rt and base zb by default
// #ifndef USE_OGL
        // XXX: Getting broken HUD hands for OpenGL after calling rmNormal()
        RImplementation.rmNormal(*this);
// #else
        // set_FB(HW.pFB);
// #endif
        set_RT(RImplementation.Target->get_base_rt());
        set_ZB(RImplementation.Target->get_base_zb());
// #endif

        ZeroMemory(&stat, sizeof(stat));
        set_Stencil(FALSE);
    }
}

void CBackend::Invalidate()
{
    pRT[0] = 0;
    pRT[1] = 0;
    pRT[2] = 0;
    pRT[3] = 0;
    pZB = 0;
// #if defined(USE_OGL)
    // pFB = 0;
    // pp = 0;
// #endif

    decl = nullptr;
    vb = 0;
    ib = 0;
    ib_stride = sizeof(u16);
    vb_stride = 0;

    state = nullptr;
    ps = 0;
    vs = 0;
    DX11_ONLY(gs = NULL);
// #ifdef USE_DX11
    hs = 0;
    ds = 0;
    cs = 0;
// #endif
    ctable = nullptr;

    T = nullptr;
    M = nullptr;
    C = nullptr;

    alpha_ref = u32(-1);
#ifndef XR_PLATFORM_WEB
    stencil_enable = u32(-1);
    stencil_func = u32(-1);
    stencil_ref = u32(-1);
    stencil_mask = u32(-1);
    stencil_writemask = u32(-1);
    stencil_fail = u32(-1);
    stencil_pass = u32(-1);
    stencil_zfail = u32(-1);
    cull_mode = u32(-1);
    fill_mode = u32(-1);
    z_enable = u32(-1);
    z_func = u32(-1);
    colorwrite_mask = u32(-1);
#endif

    // Since constant buffers are unmapped (for DirecX 10)
    // transform setting handlers should be unmapped too.
    xforms.unmap();

// #if defined(USE_DX11)
    m_pInputLayout = NULL;
    m_PrimitiveTopology = D3D_PRIMITIVE_TOPOLOGY_UNDEFINED;
    m_bChangedRTorZB = false;
    m_pInputSignature = NULL;
    for (int i = 0; i < MaxCBuffers; ++i)
    {
        m_aPixelConstants[i] = 0;
        m_aVertexConstants[i] = 0;
        m_aGeometryConstants[i] = 0;
        m_aHullConstants[i] = 0;
        m_aDomainConstants[i] = 0;
        m_aComputeConstants[i] = 0;
    }
    StateManager.Reset();
    // Redundant call. Just no note that we need to unmap const
    // if we create dedicated class.
    StateManager.UnmapConstants();
    SRVSManager.ResetDeviceState();
     ZeroMemory(m_srvOccupied, sizeof(m_srvOccupied));
    for (u32 gs_it = 0; gs_it < CTexture::mtMaxGeometryShaderTextures;)
        textures_gs[gs_it++] = 0;
    for (u32 hs_it = 0; hs_it < CTexture::mtMaxHullShaderTextures;)
        textures_hs[hs_it++] = 0;
    for (u32 ds_it = 0; ds_it < CTexture::mtMaxDomainShaderTextures;)
        textures_ds[ds_it++] = 0;
    for (u32 cs_it = 0; cs_it < CTexture::mtMaxComputeShaderTextures;)
        textures_cs[cs_it++] = 0;

    context_id = CHW::IMM_CTX_ID;
// #endif // USE_DX11

    for (u32 ps_it = 0; ps_it < CTexture::mtMaxPixelShaderTextures;)
        textures_ps[ps_it++] = nullptr;
    for (u32 vs_it = 0; vs_it < CTexture::mtMaxVertexShaderTextures;)
        textures_vs[vs_it++] = nullptr;
    for (auto& matrix : matrices)
        matrix = nullptr;
}

void CBackend::set_ClipPlanes(u32 _enable, Fplane* _planes /*=NULL */, u32 count /* =0*/)
{
// #if defined(USE_DX11) || defined(USE_OGL)
    // TODO: DX11: Implement in the corresponding vertex shaders
    // Use this to set up location, were shader setup code will get data
    // VERIFY(!"CBackend::set_ClipPlanes not implemented!");
    UNUSED(_enable);
    UNUSED(_planes);
    UNUSED(count);
    return;
// #else
// #   error No graphics API selected or enabled!
// #endif
}

#ifndef DEDICATED_SREVER
void CBackend::set_ClipPlanes(u32 _enable, Fmatrix* _xform /*=NULL */, u32 fmask /* =0xff */)
{
    if (0 == HW.Caps.geometry.dwClipPlanes)
        return;
    if (!_enable)
    {
// #if defined(USE_DX11) || defined(USE_OGL)
    // TODO: DX11: Implement in the corresponding vertex shaders
    // Use this to set up location, were shader setup code will get data
    // VERIFY(!"CBackend::set_ClipPlanes not implemented!");
// #else
// #   error No graphics API selected or enabled!
// #endif
        return;
    }
    VERIFY(_xform && fmask);
    CFrustum F;
    F.CreateFromMatrix(*_xform, fmask);
    set_ClipPlanes(_enable, F.planes, F.p_count);
}

void CBackend::set_Textures(STextureList* textures_list)
{
    // TODO: expose T invalidation method
    //if (T == textures_list) // disabled due to cases when the set of resources the same, but different srv is need to be bind
    //    return;
    T = textures_list;
    // #if defined(USE_DX11)
    u64 nextOccupied[SRV_STAGE_COUNT][2]{};

   // const bool forceColorBinding =
    //    RImplementation.o.linear_rendering;

    auto updateSlot = [&](
        SRVStage stage,
        u32 slot,
        auto& slots,
        auto setter,
        CTexture* texture,
        u32 encodedStage)
    {
        if (slot >= sizeof(slots) / sizeof(slots[0]))
        {
            Msg("! [SRV] Invalid texture slot: stage=%u, slot=%u",
                u32(stage), slot);
            return;
        }

        const u32 word = slot >> 6;
        const u64 bit = u64(1) << (slot & 63u);

        if (!texture)
        {
            nextOccupied[stage][word] &= ~bit;

            if (slots[slot])
                stat.textures++;

            slots[slot] = nullptr;

            (SRVSManager.*setter)(slot, nullptr);
            return;
        }

        nextOccupied[stage][word] |= bit;

       /* const bool sliceChanged =
            stage == SRV_PS &&
            texture->last_slice != texture->curr_slice;

        if (forceColorBinding ||
            slots[slot] != texture ||
            sliceChanged)
        {
            slots[slot] = texture;
            stat.textures++;

            PGO(Msg("PGO:tex%d:%s",
                encodedStage & 0x7fffffffu,
                texture->cName.c_str()));

            texture->bind(*this, encodedStage);

            if (stage == SRV_PS)
                texture->last_slice = texture->curr_slice;
     }*/
        slots[slot] = texture;
        stat.textures++;

        PGO(Msg("PGO:tex%d:%s",
            encodedStage & 0x7fffffffu,
            texture->cName.c_str()));

        texture->bind(*this, encodedStage);
    };

    if (textures_list)
    {
        for (auto& loader : *textures_list)
        {
            const u32 id = loader.first & 0x7fffffffu;
            CTexture* texture = loader.second._get();

            if (id < CTexture::rstVertex)
                updateSlot(
                    SRV_PS, id, textures_ps,
                    &dx11ShaderResourceStateCache::SetPSResource,
                    texture, loader.first);

            else if (id < CTexture::rstGeometry)
                updateSlot(
                    SRV_VS, id - CTexture::rstVertex, textures_vs,
                    &dx11ShaderResourceStateCache::SetVSResource,
                    texture, loader.first);

            else if (id < CTexture::rstHull)
                updateSlot(
                    SRV_GS, id - CTexture::rstGeometry, textures_gs,
                    &dx11ShaderResourceStateCache::SetGSResource,
                    texture, loader.first);

            else if (id < CTexture::rstDomain)
                updateSlot(
                    SRV_HS, id - CTexture::rstHull, textures_hs,
                    &dx11ShaderResourceStateCache::SetHSResource,
                    texture, loader.first);

            else if (id < CTexture::rstCompute)
                updateSlot(
                    SRV_DS, id - CTexture::rstDomain, textures_ds,
                    &dx11ShaderResourceStateCache::SetDSResource,
                    texture, loader.first);

            else if (id < CTexture::rstInvalid)
                updateSlot(
                    SRV_CS, id - CTexture::rstCompute, textures_cs,
                    &dx11ShaderResourceStateCache::SetCSResource,
                    texture, loader.first);

            else
                Msg("! [SRV] Invalid texture stage: %u", id);
        }
    }

    auto clearRemoved = [&](
        SRVStage stage,
        auto& slots,
        auto setter)
    {
        for (u32 word = 0; word < 2; ++word)
        {
            u64 removed =
                m_srvOccupied[stage][word] &
                ~nextOccupied[stage][word];

            while (removed)
            {
                unsigned long bitIndex;

                _BitScanForward64(&bitIndex, removed);

                const u32 slot =
                    word * 64u + u32(bitIndex);

                slots[slot] = nullptr;

                (SRVSManager.*setter)(slot, nullptr);

                removed &= removed - 1;
            }

            m_srvOccupied[stage][word] =
                nextOccupied[stage][word];
        }
    };

    clearRemoved(SRV_PS, textures_ps,
        &dx11ShaderResourceStateCache::SetPSResource);

    clearRemoved(SRV_VS, textures_vs,
        &dx11ShaderResourceStateCache::SetVSResource);

    clearRemoved(SRV_GS, textures_gs,
        &dx11ShaderResourceStateCache::SetGSResource);

    clearRemoved(SRV_HS, textures_hs,
        &dx11ShaderResourceStateCache::SetHSResource);

    clearRemoved(SRV_DS, textures_ds,
        &dx11ShaderResourceStateCache::SetDSResource);

    clearRemoved(SRV_CS, textures_cs,
        &dx11ShaderResourceStateCache::SetCSResource);

// #else
    // // If resources weren't set at all we should clear from resource #0.
// #ifdef XR_PLATFORM_WEB
    // u32 usedPS = 0;
    // u32 usedVS = 0;
// #endif
    // int _last_ps = -1;
    // int _last_vs = -1;
// #if defined(USE_DX11)
    // int _last_gs = -1;
    // int _last_hs = -1;
    // int _last_ds = -1;
    // int _last_cs = -1;
// #endif
// #if defined(USE_DX11)
    // // Re-evaluate the view when one texture is used as colour and data in adjacent passes.
    // // SRVSManager still suppresses redundant D3D calls.
    // const bool forceColorBinding = RImplementation.o.linear_rendering;
// #else
    // constexpr bool forceColorBinding = false;
// #endif
    // auto it = textures_list->begin();
    // const auto end = textures_list->end();

    // for (; it != end; ++it)
    // {
        // std::pair<u32, ref_texture>& loader = *it;
        // u32 load_id = loader.first & 0x7fffffffu;
        // CTexture* load_surf = loader.second._get();
        // //if (load_id < 256) {
        // if (load_id < CTexture::rstVertex)
        // {
            // // Set up pixel shader resources
     // //       VERIFY(load_id < CTexture::mtMaxPixelShaderTextures);
         // #if defined(USE_DX11)
            // if (load_id >= CTexture::mtMaxPixelShaderTextures)
            // {
                // Msg("! [SRV] Invalid PS texture stage: %u", load_id);
                // continue;
            // }
// #else
            // VERIFY(load_id < CTexture::mtMaxPixelShaderTextures);
// #endif   
     // // ordinary pixel surface
            // if ((int)load_id > _last_ps)
                // _last_ps = load_id;
// #ifdef XR_PLATFORM_WEB
            // usedPS |= 1u << load_id;
// #endif
            // if (forceColorBinding || textures_ps[load_id] != load_surf || (load_surf && (load_surf->last_slice != load_surf->curr_slice)))
            // {
                // textures_ps[load_id] = load_surf;
                // stat.textures++;

                // if (load_surf)
                // {
                    // PGO(Msg("PGO:tex%d:%s", load_id, load_surf->cName.c_str()));
                    // load_surf->bind(*this, loader.first);
                    // //load_surf->Apply(load_id);
                    // load_surf->last_slice = load_surf->curr_slice;
// #ifdef XR_PLATFORM_WEB
                    // occupied_texture_units |= 1u << load_id;
// #endif
                // }
            // }
        // }
        // else
// #if defined(USE_DX11)
        // if (load_id < CTexture::rstGeometry)
// #endif
        // {
            // // Set up pixel shader resources
          // //  VERIFY(load_id < CTexture::rstVertex + CTexture::mtMaxVertexShaderTextures);
            // #if defined(USE_DX11)
            // if (load_id >= CTexture::rstVertex + CTexture::mtMaxVertexShaderTextures)
            // {
                // Msg("! [SRV] Invalid VS texture stage: %u", load_id);
                // continue;
            // }
// #else
            // VERIFY(load_id < CTexture::rstVertex + CTexture::mtMaxVertexShaderTextures);
// #endif
            // // vertex only //d-map or vertex
            // u32 load_id_remapped = load_id - CTexture::rstVertex;
            // if ((int)load_id_remapped > _last_vs)
                // _last_vs = load_id_remapped;
// #ifdef XR_PLATFORM_WEB
            // usedVS |= 1u << load_id_remapped;
// #endif
            // if (forceColorBinding || textures_vs[load_id_remapped] != load_surf)
            // {
                // textures_vs[load_id_remapped] = load_surf;
                // stat.textures++;

                // if (load_surf)
                // {
                    // PGO(Msg("PGO:tex%d:%s", load_id, load_surf->cName.c_str()));
                    // load_surf->bind(*this, loader.first);
                    // //load_surf->Apply(load_id);
// #ifdef XR_PLATFORM_WEB
                    // occupied_texture_units |= 1u << load_id;
// #endif
                // }
            // }
        // }
// /*#if defined(USE_DX11)
        // else if (load_id < CTexture::rstHull)
        // {
            // // Set up pixel shader resources
          // //  VERIFY(load_id < CTexture::rstGeometry + CTexture::mtMaxGeometryShaderTextures);
             // if (load_id >= CTexture::rstGeometry + CTexture::mtMaxGeometryShaderTextures)
            // {
                // Msg("! [SRV] Invalid GS texture stage: %u", load_id);
                // continue;
            // }
            // // vertex only //d-map or vertex
            // u32 load_id_remapped = load_id - CTexture::rstGeometry;
            // if ((int)load_id_remapped > _last_gs)
                // _last_gs = load_id_remapped;
            // if (forceColorBinding || textures_gs[load_id_remapped] != load_surf)
            // {
                // textures_gs[load_id_remapped] = load_surf;
                // stat.textures++;

                // if (load_surf)
                // {
                    // PGO(Msg("PGO:tex%d:%s", load_id, load_surf->cName.c_str()));
                    // load_surf->bind(*this, loader.first);
                    // //load_surf->Apply(load_id);
                // }
            // }
        // }
        // else if (load_id < CTexture::rstDomain)
        // {
            // //  Set up pixel shader resources
         // //   VERIFY(load_id < CTexture::rstHull + CTexture::mtMaxHullShaderTextures);
            // if (load_id >= CTexture::rstHull + CTexture::mtMaxHullShaderTextures)
            // {
                // Msg("! [SRV] Invalid HS texture stage: %u", load_id);
                // continue;
            // }
            // // vertex only //d-map or vertex
            // u32 load_id_remapped = load_id - CTexture::rstHull;
            // if ((int)load_id_remapped > _last_hs)
                // _last_hs = load_id_remapped;
            // if (forceColorBinding || textures_hs[load_id_remapped] != load_surf)
            // {
                // textures_hs[load_id_remapped] = load_surf;
                // stat.textures++;

                // if (load_surf)
                // {
                    // PGO(Msg("PGO:tex%d:%s", load_id, load_surf->cName.c_str()));
                    // load_surf->bind(*this, loader.first);
                    // //load_surf->Apply(load_id);
                // }
            // }
        // }
        // else if (load_id < CTexture::rstCompute)
        // {
            // // Set up pixel shader resources
           // // VERIFY(load_id < CTexture::rstDomain + CTexture::mtMaxDomainShaderTextures);
            // if (load_id >= CTexture::rstDomain + CTexture::mtMaxDomainShaderTextures)
            // {
                // Msg("! [SRV] Invalid DS texture stage: %u", load_id);
                // continue;
            // }
            // // vertex only //d-map or vertex
            // u32 load_id_remapped = load_id - CTexture::rstDomain;
            // if ((int)load_id_remapped > _last_ds)
                // _last_ds = load_id_remapped;
            // if (forceColorBinding || textures_ds[load_id_remapped] != load_surf)
            // {
                // textures_ds[load_id_remapped] = load_surf;
                // stat.textures++;

                // if (load_surf)
                // {
                    // PGO(Msg("PGO:tex%d:%s", load_id, load_surf->cName.c_str()));
                    // load_surf->bind(*this, loader.first);
                    // //load_surf->Apply(load_id);
                // }
            // }
        // }
        // else if (load_id < CTexture::rstInvalid)
        // {
            // // Set up pixel shader resources
           // // VERIFY(load_id < CTexture::rstCompute + CTexture::mtMaxComputeShaderTextures);
             // if (load_id >= CTexture::rstCompute + CTexture::mtMaxComputeShaderTextures)
            // {
                // Msg("! [SRV] Invalid CS texture stage: %u", load_id);
                // continue;
            // }
            // // vertex only //d-map or vertex
            // u32 load_id_remapped = load_id - CTexture::rstCompute;
            // if ((int)load_id_remapped > _last_cs)
                // _last_cs = load_id_remapped;
            // if (forceColorBinding || textures_cs[load_id_remapped] != load_surf)
            // {
                // textures_cs[load_id_remapped] = load_surf;
                // stat.textures++;

                // if (load_surf)
                // {
                    // PGO(Msg("PGO:tex%d:%s", load_id, load_surf->cName.c_str()));
                    // load_surf->bind(*this, loader.first);
                    // //load_surf->Applyload_id);
                // }
            // }
        // }
        // else
        // {
           // // VERIFY("Invalid enum");
           // Msg("! [SRV] Invalid texture stage: %u", load_id);
            // continue;
        // }
// #endif // USE_DX11 */
    // }

    // // clear remaining stages (PS)
// #ifdef XR_PLATFORM_WEB
    // for (u32 _last_ps = 0; _last_ps < CTexture::mtMaxPixelShaderTextures; _last_ps++)
    // {
        // if (usedPS & (1u << _last_ps))
            // continue;
        // textures_ps[_last_ps] = nullptr;
        // if (!(occupied_texture_units & (1u << _last_ps)))
            // continue;
        // occupied_texture_units &= ~(1u << _last_ps);
// #else
    // for (++_last_ps; _last_ps < CTexture::mtMaxPixelShaderTextures; _last_ps++)
    // {
        // if (!textures_ps[_last_ps])
            // continue;

        // textures_ps[_last_ps] = nullptr;
// #endif
// #if defined(USE_DX11)
        // // TODO: DX11: Optimise: set all resources at once
        // ID3DShaderResourceView* pRes = 0;
        // // HW.pDevice->PSSetShaderResources(_last_ps, 1, &pRes);
        // SRVSManager.SetPSResource(_last_ps, pRes);
// #elif defined(USE_OGL)
        // CHK_GL(glActiveTexture(GL_TEXTURE0 + _last_ps));
        // CHK_GL(glBindTexture(GL_TEXTURE_2D, 0));
        // if (RImplementation.o.msaa)
            // CHK_GL(glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, 0));
        // CHK_GL(glBindTexture(GL_TEXTURE_3D, 0));
        // CHK_GL(glBindTexture(GL_TEXTURE_CUBE_MAP, 0));
// #else
// #   error No graphics API selected or enabled!
// #endif
    // }
    // // clear remaining stages (VS)
// #ifdef XR_PLATFORM_WEB
    // for (u32 _last_vs = 0; _last_vs < CTexture::mtMaxVertexShaderTextures; _last_vs++)
    // {
        // if (usedVS & (1u << _last_vs))
            // continue;
        // const u32 unit = 1u << (CTexture::rstVertex + _last_vs);
        // textures_vs[_last_vs] = nullptr;
        // if (!(occupied_texture_units & unit))
            // continue;
        // occupied_texture_units &= ~unit;
// #else
    // for (++_last_vs; _last_vs < CTexture::mtMaxVertexShaderTextures; _last_vs++)
    // {
        // if (!textures_vs[_last_vs])
            // continue;

        // textures_vs[_last_vs] = nullptr;
// #endif
// #if defined(USE_DX11)
        // // TODO: DX11: Optimise: set all resources at once
        // ID3DShaderResourceView* pRes = 0;
        // // HW.pDevice->VSSetShaderResources(_last_vs, 1, &pRes);
        // SRVSManager.SetVSResource(_last_vs, pRes);
// #elif defined(USE_OGL)
        // CHK_GL(glActiveTexture(GL_TEXTURE0 + CTexture::rstVertex + _last_vs));
        // CHK_GL(glBindTexture(GL_TEXTURE_2D, 0));
        // if (RImplementation.o.msaa)
            // CHK_GL(glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, 0));
        // CHK_GL(glBindTexture(GL_TEXTURE_3D, 0));
        // CHK_GL(glBindTexture(GL_TEXTURE_CUBE_MAP, 0));
// #else
// #   error No graphics API selected or enabled!
// #endif
    // }

// //#if defined(USE_DX11)
// //    // clear remaining stages (VS)
// //    for (++_last_gs; _last_gs < CTexture::mtMaxGeometryShaderTextures; _last_gs++)
// //    {
// //        if (!textures_gs[_last_gs])
// //            continue;
// //
// //        textures_gs[_last_gs] = 0;
// //
// //        // TODO: DX11: Optimise: set all resources at once
// //        ID3DShaderResourceView* pRes = 0;
// //        // HW.pDevice->GSSetShaderResources(_last_gs, 1, &pRes);
// //        SRVSManager.SetGSResource(_last_gs, pRes);
// //    }
// //    for (++_last_hs; _last_hs < CTexture::mtMaxHullShaderTextures; _last_hs++)
// //    {
// //        if (!textures_hs[_last_hs])
// //            continue;
// //
// //        textures_hs[_last_hs] = 0;
// //
// //        // TODO: DX11: Optimise: set all resources at once
// //        ID3DShaderResourceView* pRes = 0;
// //        SRVSManager.SetHSResource(_last_hs, pRes);
// //    }
// //    for (++_last_ds; _last_ds < CTexture::mtMaxDomainShaderTextures; _last_ds++)
// //    {
// //        if (!textures_ds[_last_ds])
// //            continue;
// //
// //        textures_ds[_last_ds] = 0;
// //
// //        // TODO: DX11: Optimise: set all resources at once
// //        ID3DShaderResourceView* pRes = 0;
// //        SRVSManager.SetDSResource(_last_ds, pRes);
// //    }
// //    for (++_last_cs; _last_cs < CTexture::mtMaxComputeShaderTextures; _last_cs++)
// //    {
// //        if (!textures_cs[_last_cs])
// //            continue;
// //
// //        textures_cs[_last_cs] = 0;
// //
// //        // TODO: DX11: Optimise: set all resources at once
// //        ID3DShaderResourceView* pRes = 0;
// //        SRVSManager.SetCSResource(_last_cs, pRes);
// //    }
// //#endif // USE_DX11
// #endif // USE_DX11
}
#else

void CBackend::set_ClipPlanes(u32 _enable, Fmatrix* _xform /*=NULL */, u32 fmask /* =0xff */) {}
void CBackend::set_Textures(STextureList* textures_list) {}

#endif // DEDICATED SERVER

void CBackend::SetupStates()
{
    set_CullMode(CULL_CCW);
// #if defined(USE_DX11)
    SSManager.SetMaxAnisotropy(ps_r__tf_Anisotropic);
    SSManager.SetMipLODBias(ps_r__tf_Mipbias);
// #elif defined(USE_OGL)
    // // TODO: OGL: Implement SetupStates().
// #else
// #   error No graphics API selected or enabled!
// #endif
}


// Device dependance
void CBackend::OnDeviceCreate()
{
    ZoneScoped;

// #if defined(USE_DX11)
    HW.get_context(context_id)->QueryInterface(__uuidof(ID3DUserDefinedAnnotation), reinterpret_cast<void**>(&pAnnotation));
// #endif

    // Debug Draw
    InitializeDebugDraw();

    // invalidate caching
    Invalidate();
}

void CBackend::OnDeviceDestroy()
{
    // Debug Draw
    DestroyDebugDraw();

// #if defined(USE_DX11)
    //  Destroy state managers
    StateManager.Reset();
// #endif

// #if defined(USE_DX11)
    _RELEASE(pAnnotation);
// #endif
}

void CBackend::apply_lmaterial()
{
    R_constant* C = get_c(c_sbase)._get(); // get sampler
    if (!C)
        return;

    VERIFY(RC_dest_sampler == C->destination);
// #if defined(USE_DX11)
    VERIFY(RC_dx11texture == C->type);
// #elif defined(USE_OGL)
    // VERIFY(RC_sampler == C->type);
// #else
// #   error No graphics API selected or enabled!
// #endif

    CTexture* T = get_ActiveTexture(u32(C->samp.index));
   // VERIFY(T);
  //  float mtl = T->m_material;

    // #if defined(USE_DX11)
    if (!T)
        Msg("! [SRV] Missing active texture for material, stage: %u",
            u32(C->samp.index));

    float mtl = T ? T->m_material : 1.0f;
// #else
    // VERIFY(T);
    // float mtl = T->m_material;
// #endif

#ifdef DEBUG
    if (ps_r2_ls_flags.test(R2FLAG_GLOBALMATERIAL))
        mtl = ps_r2_gmaterial;
#endif
    hemi.set_material(o_hemi, o_sun, 0, (mtl + .5f) / 4.f);
    hemi.set_pos_faces(o_hemi_cube[CROS_impl::CUBE_FACE_POS_X],
                                o_hemi_cube[CROS_impl::CUBE_FACE_POS_Y],
                                o_hemi_cube[CROS_impl::CUBE_FACE_POS_Z]);
    hemi.set_neg_faces(o_hemi_cube[CROS_impl::CUBE_FACE_NEG_X],
                                o_hemi_cube[CROS_impl::CUBE_FACE_NEG_Y],
                                o_hemi_cube[CROS_impl::CUBE_FACE_NEG_Z]);
}
} // namespace xray::render::RENDER_NAMESPACE
