#pragma once

#include "Include/xrRender/EnvironmentRender.h"
// #if defined(USE_DX11) && (RENDER == R_R4)
#include <memory>
#include <d3d11.h>
// #endif
namespace xray::render::RENDER_NAMESPACE
{
class dxEnvironmentRender;
// #if defined(USE_DX11) && (RENDER == R_R4)
struct IBLWeatherTextures;
// #endif
class dxEnvDescriptorRender : public IEnvDescriptorRender
{
    friend class dxEnvironmentRender;

public:
    virtual void OnDeviceCreate(CEnvDescriptor& owner);
    virtual void OnDeviceDestroy();

    virtual void Copy(IEnvDescriptorRender& _in);

private:
    ref_texture sky_texture;
    ref_texture sky_texture_env;
    ref_texture clouds_texture;
// #if defined(USE_DX11) && (RENDER == R_R4)
    std::shared_ptr<IBLWeatherTextures> ibl_textures;
// #endif
};

class dxEnvironmentRender : public IEnvironmentRender
{
public:
    dxEnvironmentRender();
    virtual void Copy(IEnvironmentRender& _in);

    virtual void RenderSky(CEnvironment& env);
    virtual void RenderClouds(CEnvironment& env);
    virtual void OnDeviceCreate();
    virtual void OnDeviceDestroy();
    virtual void Clear();
    virtual void lerp(CEnvDescriptorMixer& currentEnv, IEnvDescriptorRender* inA, IEnvDescriptorRender* inB);
    virtual particles_systems::library_interface const& particles_systems_library();
//     #if defined(USE_DX11) && (RENDER == R_R4)
    ID3D11ShaderResourceView* GetIBLBRDFLUT()
        const noexcept
    {
        return ibl_brdf_lut.get();
    }
    bool GetIBLWeatherSRVs(
        ID3D11ShaderResourceView*& irradiance0,
        ID3D11ShaderResourceView*& irradiance1,
        ID3D11ShaderResourceView*& prefilter0,
        ID3D11ShaderResourceView*& prefilter1)
        const noexcept;
// #endif
private:
    STextureList sky_r_textures;
    STextureList clouds_r_textures;

    ref_shader sh_2sky;
    ref_geom sh_2geom;

    ref_shader clouds_sh;
    ref_geom clouds_geom;

    u32 tsky0_tstage{};
    u32 tsky1_tstage{};
    u32 tclouds0_tstage{};
    u32 tclouds1_tstage{};

    ref_texture tsky0, tsky1;
    ref_texture t_envmap_0, t_envmap_1;

    ref_texture tonemap;
    u32 tonemap_tstage_2sky{ u32(-1) };
    u32 tonemap_tstage_clouds{ u32(-1) };
// #if defined(USE_DX11) && (RENDER == R_R4)
     ref_texture t_ibl_irradiance0;
    ref_texture t_ibl_irradiance1;
    ref_texture t_ibl_prefilter0;
    ref_texture t_ibl_prefilter1;
    ref_texture t_ibl_brdf_lut;

    void UpdateIBLAliases(bool enabled);
    std::shared_ptr<ID3D11ShaderResourceView>
        ibl_brdf_lut;

     std::shared_ptr<IBLWeatherTextures> ibl_active0;
    std::shared_ptr<IBLWeatherTextures> ibl_active1;
// #endif
};
} // namespace xray::render::RENDER_NAMESPACE
