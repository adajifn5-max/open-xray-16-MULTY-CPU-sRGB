#include "stdafx.h"
#include "xrCore/StutterProfile.h"
#pragma hdrstop

#include "xrCore/FMesh.hpp"
#include "FVisual.h"
#include "Layers/xrRender/BufferUtils.h"

namespace xray::render::RENDER_NAMESPACE
{
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

Fvisual::Fvisual() : dxRender_Visual() { m_fast = nullptr; }
Fvisual::~Fvisual()
{
    xr_delete(m_fast);
}

void Fvisual::Release() { dxRender_Visual::Release(); }
void Fvisual::Load(const char* N, IReader* data, u32 dwFlags)
{
    XR_STUTTER_DISABLED_SCOPE(Phase, "render.visual_geometry_load", N);
    dxRender_Visual::Load(N, data, dwFlags);

    u32 fvf = 0;
    VertexElement* vFormat = nullptr;
    dwPrimitives = 0;
    BOOL loaded_v = false;

    if (data->find_chunk(OGF_GCONTAINER))
    {
#ifndef _EDITOR
        // verts
        u32 ID = data->r_u32();
        vBase = data->r_u32();
        vCount = data->r_u32();

        VERIFY(nullptr == p_rm_Vertices);
        p_rm_Vertices = RImplementation.getVB(ID);
        p_rm_Vertices->AddRef();

        vFormat = RImplementation.getVB_Format(ID);
        loaded_v = true;

        // indices
        ID = data->r_u32();
        iBase = data->r_u32();
        iCount = data->r_u32();
        dwPrimitives = iCount / 3;

        VERIFY(nullptr == p_rm_Indices);
        p_rm_Indices = RImplementation.getIB(ID);
        p_rm_Indices->AddRef();
#endif
        // check for fast-vertices
// #if RENDER == R_R1
//         if (RImplementation.IsFastGeomSupported() && data->find_chunk(OGF_FASTPATH) && ps_r1_force_geomx)
// #else
        if (RImplementation.IsFastGeomSupported() && data->find_chunk(OGF_FASTPATH))
// #endif
        {
            destructor<IReader> geomdef(data->open_chunk(OGF_FASTPATH));
            destructor<IReader> def(geomdef().open_chunk(OGF_GCONTAINER));

            // we have fast-mesh
            m_fast = xr_new<IRender_Mesh>();

            // verts
            VertexElement* fmt = nullptr;
            ID = def().r_u32();
            m_fast->vBase = def().r_u32();
            m_fast->vCount = def().r_u32();

            VERIFY(nullptr == m_fast->p_rm_Vertices);
            m_fast->p_rm_Vertices = RImplementation.getVB(ID, true);
            m_fast->p_rm_Vertices->AddRef();

            fmt = RImplementation.getVB_Format(ID, true);

            // indices
            ID = def().r_u32();
            m_fast->iBase = def().r_u32();
            m_fast->iCount = def().r_u32();
            m_fast->dwPrimitives = m_fast->iCount / 3;

            VERIFY(nullptr == m_fast->p_rm_Indices);
            m_fast->p_rm_Indices = RImplementation.getIB(ID, true);
            m_fast->p_rm_Indices->AddRef();

            // geom
            m_fast->rm_geom.create(fmt, *m_fast->p_rm_Vertices, *m_fast->p_rm_Indices, m_fast->p_rm_Indices->IndexStride());
        }
    }

    // read vertices
    if (!loaded_v && (dwFlags & VLOAD_NOVERTICES) == 0)
    {
        if (data->find_chunk(OGF_VCONTAINER))
        {
            R_ASSERT2(0, "pls notify andy about this.");
#ifndef _EDITOR
            u32 ID = data->r_u32();
            vBase = data->r_u32();
            vCount = data->r_u32();

            VERIFY(nullptr == p_rm_Vertices);
            p_rm_Vertices = RImplementation.getVB(ID);
            p_rm_Vertices->AddRef();

            vFormat = RImplementation.getVB_Format(ID);
#endif // !_EDITOR
        }
        else
        {
           /* R_ASSERT(data->find_chunk(OGF_VERTICES));
            vBase = 0;
            fvf = data->r_u32();
            vCount = data->r_u32();

            VERIFY(nullptr == p_rm_Vertices);
            vStride = GetFVFVertexSize(fvf);
            p_rm_Vertices = xr_new<VertexStagingBuffer>();
            p_rm_Vertices->Create(vCount * vStride);
            u8* bytes = static_cast<u8*>(p_rm_Vertices->Map());
            CopyMemory(bytes, data->pointer(), vCount * vStride);*/
            const size_t vertexChunkSize = data->find_chunk(OGF_VERTICES);
constexpr size_t vertexHeaderSize = 2 * sizeof(u32);

CHECK_OR_EXIT(
    vertexChunkSize >= vertexHeaderSize,
    "OGF: missing or truncated vertex header.");

CHECK_OR_EXIT(
    data->tell() <= data->length() &&
    vertexChunkSize <= data->length() - data->tell(),
    "OGF: vertex chunk exceeds file bounds.");

vBase = 0;
fvf = data->r_u32();
vCount = data->r_u32();

VERIFY(nullptr == p_rm_Vertices);
vStride = GetFVFVertexSize(fvf);

CHECK_OR_EXIT(
    vStride != 0 && vCount != 0,
    "OGF: invalid vertex count or vertex stride.");

const size_t availableBytes =
    vertexChunkSize - vertexHeaderSize;

CHECK_OR_EXIT(
    size_t(vCount) <= availableBytes / vStride,
    "OGF: truncated vertex data.");

CHECK_OR_EXIT(
    size_t(vCount) <= size_t(0xffffffffu) / vStride,
    "OGF: vertex buffer exceeds DX11 ByteWidth limit.");

const size_t vertexBytes = size_t(vCount) * vStride;

p_rm_Vertices = xr_new<VertexStagingBuffer>();
p_rm_Vertices->Create(vertexBytes);

u8* bytes = static_cast<u8*>(p_rm_Vertices->Map());

CHECK_OR_EXIT(
    bytes != nullptr,
    "OGF: failed to map vertex buffer.");

CopyMemory(bytes, data->pointer(), vertexBytes);
            {
                XR_STUTTER_DISABLED_SCOPE(Phase, "render.visual_vb_upload", N, vCount);
                p_rm_Vertices->Unmap(true); // upload vertex data
            }
        }
    }

    // indices
    if (!loaded_v)
    {
        dwPrimitives = 0;
        if (data->find_chunk(OGF_ICONTAINER))
        {
            R_ASSERT2(0, "pls notify andy about this.");
#ifndef _EDITOR
            u32 ID = data->r_u32();
            iBase = data->r_u32();
            iCount = data->r_u32();
            dwPrimitives = iCount / 3;
            VERIFY(nullptr == p_rm_Indices);
            p_rm_Indices = RImplementation.getIB(ID);
            p_rm_Indices->AddRef();
#endif // !_EDITOR
        }
        else
        {
            const u32 indexChunkSize = data->find_chunk(OGF_INDICES);
            R_ASSERT2(indexChunkSize >= sizeof(u32), "Missing mesh index data");
            iBase = 0;
            const u32 taggedCount = data->r_u32();
            const u32 indexStride = (taggedCount & xrOGF_Index32) ? sizeof(u32) : sizeof(u16);
            iCount = taggedCount & ~xrOGF_Index32;
            dwPrimitives = iCount / 3;
            R_ASSERT2(iCount && iCount % 3 == 0, "Invalid mesh triangle index count");
            R_ASSERT2(size_t(iCount) * indexStride <= indexChunkSize - sizeof(u32), "Truncated mesh index data");

            VERIFY(nullptr == p_rm_Indices);
            p_rm_Indices = xr_new<IndexStagingBuffer>();
            p_rm_Indices->Create(size_t(iCount) * indexStride, true, true, indexStride); // indices are read in model-wallmarks code
            u8* bytes = static_cast<u8*>(p_rm_Indices->Map());
            CopyMemory(bytes, data->pointer(), size_t(iCount) * indexStride);
            for (u32 index = 0; index < iCount; ++index)
            {
                const u32 vertex = indexStride == sizeof(u32) ? reinterpret_cast<const u32*>(bytes)[index]
                                                             : reinterpret_cast<const u16*>(bytes)[index];
                R_ASSERT2(vertex < vCount, "Mesh index exceeds vertex count");
            }
            {
                XR_STUTTER_DISABLED_SCOPE(Phase, "render.visual_ib_upload", N, iCount);
                p_rm_Indices->Unmap(true); // upload index data
            }
        }
    }

    if (dwFlags & VLOAD_NOVERTICES)
        return;
    else if (fvf)
        rm_geom.create(fvf, *p_rm_Vertices, *p_rm_Indices, p_rm_Indices->IndexStride());
    else
        rm_geom.create(vFormat, *p_rm_Vertices, *p_rm_Indices, p_rm_Indices->IndexStride());
}

void Fvisual::Render(CBackend& cmd_list, float, bool use_fast_geo)
{
// #if RENDER == R_R1
//     if (m_fast && ps_r1_force_geomx)
// #else
    if (m_fast &&
        (ps_r1_force_geomx || use_fast_geo && !cmd_list.is_TessEnabled()))
// #endif
    {
        cmd_list.set_Geometry(m_fast->rm_geom);
        cmd_list.Render(D3DPT_TRIANGLELIST, m_fast->vBase, 0, m_fast->vCount, m_fast->iBase, m_fast->dwPrimitives);
        cmd_list.stat.r.s_static.add(m_fast->vCount);
    }
    else
    {
        cmd_list.set_Geometry(rm_geom);
        cmd_list.Render(D3DPT_TRIANGLELIST, vBase, 0, vCount, iBase, dwPrimitives);
        cmd_list.stat.r.s_static.add(vCount);
    }
}

#define PCOPY(a) a = pFrom->a
void Fvisual::Copy(dxRender_Visual* pSrc)
{
    dxRender_Visual::Copy(pSrc);

    Fvisual* pFrom = dynamic_cast<Fvisual*>(pSrc);

    PCOPY(rm_geom);
    PCOPY(p_rm_Vertices);
    if (p_rm_Vertices)
        p_rm_Vertices->AddRef();
    PCOPY(vBase);
    PCOPY(vCount);
    PCOPY(vStride);
    PCOPY(p_rm_Indices);
    if (p_rm_Indices)
        p_rm_Indices->AddRef();
    PCOPY(iBase);
    PCOPY(iCount);
    PCOPY(dwPrimitives);

    PCOPY(m_fast);
}
} // namespace xray::render::RENDER_NAMESPACE
