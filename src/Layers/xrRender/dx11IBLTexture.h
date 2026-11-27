#pragma once
#include <d3d11.h>

namespace xray::render::RENDER_NAMESPACE
{

    enum class IBLTextureKind
    {
        Irradiance,
        Prefilter,
        BRDFLUT
    };

    ID3D11ShaderResourceView* LoadIBLTexture(
        const char* name,
        IBLTextureKind kind);

}