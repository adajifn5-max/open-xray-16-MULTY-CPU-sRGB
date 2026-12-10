#include "stdafx.h"
#pragma hdrstop

#include "ETextureParams.h"
#include "xrCore/xr_token.h"
#include <cmath>
#include <cstring>

#ifdef _EDITOR
// #include "xrServerEntities/PropertiesListHelper.h"
#endif

namespace xray::render::RENDER_NAMESPACE
{
const xr_token tparam_token[] = {{"Advanced", STextureParams::kMIPFilterAdvanced},

    {"Point", STextureParams::kMIPFilterPoint}, {"Box", STextureParams::kMIPFilterBox},
    {"Triangle", STextureParams::kMIPFilterTriangle}, {"Quadratic", STextureParams::kMIPFilterQuadratic},
    {"Cubic", STextureParams::kMIPFilterCubic},

    {"Catrom", STextureParams::kMIPFilterCatrom}, {"Mitchell", STextureParams::kMIPFilterMitchell},

    {"Gaussian", STextureParams::kMIPFilterGaussian}, {"Sinc", STextureParams::kMIPFilterSinc},
    {"Bessel", STextureParams::kMIPFilterBessel},

    {"Hanning", STextureParams::kMIPFilterHanning}, {"Hamming", STextureParams::kMIPFilterHamming},
    {"Blackman", STextureParams::kMIPFilterBlackman}, {"Kaiser", STextureParams::kMIPFilterKaiser}, {nullptr, 0}};

const xr_token ttype_token[] = {{"2D Texture", STextureParams::ttImage}, {"Cube Map", STextureParams::ttCubeMap},
    {"Bump Map", STextureParams::ttBumpMap}, {"Normal Map", STextureParams::ttNormalMap},
    {"Terrain", STextureParams::ttTerrain}, {nullptr, 0}};

const xr_token tfmt_token[] = {{"DXT1", STextureParams::tfDXT1}, {"DXT1 Alpha", STextureParams::tfADXT1},
    {"DXT3", STextureParams::tfDXT3}, {"DXT5", STextureParams::tfDXT5}, {"16 bit (1:5:5:5)", STextureParams::tf1555},
    {"16 bit (5:6:5)", STextureParams::tf565}, {"32 bit (8:8:8:8)", STextureParams::tfRGBA},
    {"8 bit (alpha)", STextureParams::tfA8}, {"8 bit (luminance)", STextureParams::tfL8},
    {"16 bit (alpha:luminance)", STextureParams::tfA8L8}, {nullptr, 0}};

const xr_token tmtl_token[] = {{"OrenNayar <-> Blin", STextureParams::tmOrenNayar_Blin},
    {"Blin <-> Phong", STextureParams::tmBlin_Phong}, {"Phong <-> Metal", STextureParams::tmPhong_Metal},
    {"Metal <-> OrenNayar", STextureParams::tmMetal_OrenNayar}, {nullptr, 0}};

const xr_token tbmode_token[] = {{"None", STextureParams::tbmNone}, {"Use", STextureParams::tbmUse},
    {"Use parallax", STextureParams::tbmUseParallax}, {nullptr, 0}};

bool STextureParams::IsValidLegacyMaterial(
    u32 id, float weight)
{
    return id <= static_cast<u32>(
            tmMetal_OrenNayar) &&
        std::isfinite(weight) &&
        weight >= 0.0f &&
        weight <= 1.0f;
}

bool STextureParams::IsValidLegacyMaterialValue(
    float value)
{
    constexpr float legacyMaterialMax =
        static_cast<float>(tmMetal_OrenNayar) + 1.0f;

    return std::isfinite(value) &&
        value >= 0.0f &&
        value <= legacyMaterialMax;
}

void STextureParams::Load(IReader& F)
{
    R_ASSERT(F.find_chunk(THM_CHUNK_TEXTUREPARAM));
    F.r(&fmt, sizeof(ETFormat));
    flags.assign(F.r_u32());
    border_color = F.r_u32();
    fade_color = F.r_u32();
    fade_amount = F.r_u32();
    mip_filter = F.r_u32();
    width = F.r_u32();
    height = F.r_u32();

    if (F.find_chunk(THM_CHUNK_TEXTURE_TYPE))
    {
        type = (ETType)F.r_u32();
    }

    if (F.find_chunk(THM_CHUNK_DETAIL_EXT))
    {
        F.r_stringZ(detail_name);
        detail_scale = F.r_float();
    }

    /*if (F.find_chunk(THM_CHUNK_MATERIAL))
    {
        material = (ETMaterial)F.r_u32();
        material_weight = F.r_float();
    }*/

     // Default legacy material.
    material = tmBlin_Phong;
    material_weight = 0.0f;

    bool materialCompressed = false;

    const size_t materialChunkSize =
        F.find_chunk(
            THM_CHUNK_MATERIAL,
            &materialCompressed);

    constexpr size_t materialDataSize =
        sizeof(u32) + sizeof(float);

    if (materialChunkSize != 0)
    {
        if (!materialCompressed &&
            materialChunkSize >= materialDataSize &&
            F.tell() <= F.length() &&
            F.length() - F.tell() >= materialDataSize)
        {
            const u32 rawMaterial = F.r_u32();
            const float rawWeight = F.r_float();

            if (IsValidLegacyMaterial(
                    rawMaterial, rawWeight))
            {
                material =
                    static_cast<ETMaterial>(rawMaterial);

                material_weight = rawWeight;
            }
            else
            {
                Msg("! THM: invalid legacy material: "
                    "id=%u, weight=%g",
                    rawMaterial, rawWeight);
            }
        }
        else
        {
            Msg("! THM: invalid material chunk");
        }
    }

    if (F.find_chunk(THM_CHUNK_BUMP))
    {
        bump_virtual_height = F.r_float();
        bump_mode = (ETBumpMode)F.r_u32();
        if (bump_mode < STextureParams::tbmNone)
        {
            bump_mode = STextureParams::tbmNone; //.. временно (до полного убирания Autogen)
        }
        F.r_stringZ(bump_name);
    }

    if (F.find_chunk(THM_CHUNK_EXT_NORMALMAP))
        F.r_stringZ(ext_normal_map_name);

    if (F.find_chunk(THM_CHUNK_FADE_DELAY))
        fade_delay = F.r_u8();
    // Optional material map.
material_map_flags = 0;
material_map_name = shared_str();

bool mapCompressed = false;

const size_t mapChunkSize =
    F.find_chunk(
        THM_CHUNK_MATERIAL_MAP,
        &mapCompressed);

constexpr size_t mapHeaderSize =
    sizeof(u32) * 2;

string_path mapName{};

if (mapChunkSize != 0)
{
    if (!mapCompressed &&
        mapChunkSize >= mapHeaderSize + 2 &&
        mapChunkSize <= mapHeaderSize + sizeof(mapName) &&
        F.tell() <= F.length() &&
        F.length() - F.tell() >= mapChunkSize)
    {
        const u32 version = F.r_u32();
        const u32 mapFlags = F.r_u32();

        const size_t nameBytes =
            mapChunkSize - mapHeaderSize;

        F.r(mapName, nameBytes);

        const bool validName =
            mapName[0] != '\0' &&
            mapName[nameBytes - 1] == '\0' &&
            std::memchr(
                mapName, '\0', nameBytes - 1) == nullptr;

        if (version == MaterialMapVersion &&
            mapFlags == MaterialMapEnabled &&
            validName)
        {
            material_map_flags = mapFlags;
            material_map_name = mapName;
        }
        else
        {
            Msg("! THM: invalid material map: "
                "version=%u, flags=%u",
                version, mapFlags);
        }
    }
    else
    {
        Msg("! THM: invalid material map chunk");
    }
}
}

void STextureParams::Save(IWriter& F)
{
    F.open_chunk(THM_CHUNK_TEXTUREPARAM);
    F.w(&fmt, sizeof(ETFormat));
    F.w_u32(flags.get());
    F.w_u32(border_color);
    F.w_u32(fade_color);
    F.w_u32(fade_amount);
    F.w_u32(mip_filter);
    F.w_u32(width);
    F.w_u32(height);
    F.close_chunk();

    F.open_chunk(THM_CHUNK_TEXTURE_TYPE);
    F.w_u32(type);
    F.close_chunk();

    F.open_chunk(THM_CHUNK_DETAIL_EXT);
    F.w_stringZ(detail_name);
    F.w_float(detail_scale);
    F.close_chunk();

   /* F.open_chunk(THM_CHUNK_MATERIAL);
    F.w_u32(material);
    F.w_float(material_weight);
    F.close_chunk();*/

     const bool validMaterial =
        IsValidLegacyMaterial(
            static_cast<u32>(material),
            material_weight);

    if (!validMaterial)
    {
        Msg("! THM: invalid legacy material on save: "
            "id=%u, weight=%g",
            static_cast<u32>(material),
            material_weight);
    }

    F.open_chunk(THM_CHUNK_MATERIAL);

    F.w_u32(validMaterial
        ? static_cast<u32>(material)
        : static_cast<u32>(tmBlin_Phong));

    F.w_float(validMaterial
        ? material_weight
        : 0.0f);

    F.close_chunk();

    F.open_chunk(THM_CHUNK_BUMP);
    F.w_float(bump_virtual_height);
    F.w_u32(bump_mode);
    F.w_stringZ(bump_name);
    F.close_chunk();

    F.open_chunk(THM_CHUNK_EXT_NORMALMAP);
    F.w_stringZ(ext_normal_map_name);
    F.close_chunk();

    F.open_chunk(THM_CHUNK_FADE_DELAY);
    F.w_u8(fade_delay);
    F.close_chunk();
    // Save optional material map only when enabled.
if (material_map_flags == MaterialMapEnabled &&
    material_map_name.size() > 0 &&
    material_map_name.size() < sizeof(string_path))
{
    F.open_chunk(THM_CHUNK_MATERIAL_MAP);

    F.w_u32(MaterialMapVersion);
    F.w_u32(material_map_flags);
    F.w_stringZ(material_map_name);

    F.close_chunk();
}
}

#ifdef _EDITOR
void STextureParams::OnTypeChange(PropValue* prop)
{
    switch (type)
    {
    case ttImage:
    case ttCubeMap: break;
    case ttBumpMap: flags.set(flGenerateMipMaps, FALSE); break;
    case ttNormalMap:
        flags.set(flImplicitLighted | flBinaryAlpha | flAlphaBorder | flColorBorder | flFadeToColor | flFadeToAlpha |
            flDitherColor | flDitherEachMIPLevel | flBumpDetail, FALSE);
        flags.set(flGenerateMipMaps, TRUE);
        mip_filter = kMIPFilterKaiser;
        fmt = tfRGBA;
        break;
    case ttTerrain:
        flags.set(flGenerateMipMaps | flBinaryAlpha | flAlphaBorder | flColorBorder | flFadeToColor | flFadeToAlpha |
            flDitherColor | flDitherEachMIPLevel | flBumpDetail, FALSE);
        flags.set(flImplicitLighted, TRUE);
        fmt = tfDXT1;
        break;
    }
    if (!OnTypeChangeEvent.empty())
        OnTypeChangeEvent(prop);
}

void STextureParams::FillProp(LPCSTR base_name, PropItemVec& items, PropValue::TOnChange on_type_change)
{
    OnTypeChangeEvent = on_type_change;
    PropValue* P = PHelper().CreateToken32(items, "Type", (u32*)&type, ttype_token);
    P->OnChangeEvent.bind(this, &STextureParams::OnTypeChange);

    shared_str temp_str;
    xr_sprintf(temp_str, "%d", width);
    PHelper().CreateCaption(items, "Source" DELIMITER "Width", temp_str);

    xr_sprintf(temp_str, "%d", height);
    PHelper().CreateCaption(items, "Source" DELIMITER "Height", v);

    PHelper().CreateCaption(items, "Source" DELIMITER "Alpha", HasAlpha() ? "present" : "absent");
    switch (type)
    {
    case ttImage:
    case ttCubeMap:
        PHelper().CreateToken32(items, "Format", (u32*)&fmt, tfmt_token);

        PHelper().CreateFlag32(items, "MipMaps" DELIMITER "Enabled", &flags, flGenerateMipMaps);
        PHelper().CreateToken32(items, "MipMaps" DELIMITER "Filter", (u32*)&mip_filter, tparam_token);

        P = PHelper().CreateToken32(items, "Bump" DELIMITER "Mode", (u32*)&bump_mode, tbmode_token);
        P->OnChangeEvent.bind(this, &STextureParams::OnTypeChange);
        if (tbmUse == bump_mode || tbmUseParallax == bump_mode)
        {
            AnsiString path;
            path = base_name;
            PHelper().CreateChoose(items, "Bump" DELIMITER "Texture", &bump_name, smTexture, path.c_str());
        }

        PHelper().CreateFlag32(items, "Details" DELIMITER "Use As Diffuse", &flags, flDiffuseDetail);
        PHelper().CreateFlag32(items, "Details" DELIMITER "Use As Bump (R2)", &flags, flBumpDetail);
        PHelper().CreateChoose(items, "Details" DELIMITER "Texture", &detail_name, smTexture);
        PHelper().CreateFloat(items, "Details" DELIMITER "Scale", &detail_scale, 0.1f, 10000.f, 0.1f, 2);

        PHelper().CreateToken32(items, "Material" DELIMITER "Base", (u32*)&material, tmtl_token);
       // PHelper().CreateFloat(items, "Material" DELIMITER "Weight", &material_weight);
        PHelper().CreateFloat(
    items, "Material" DELIMITER "Weight",
    &material_weight, 0.0f, 1.0f);


        //      PHelper().CreateFlag32      (items, "Flags" DELIMITER "Binary Alpha",      &flags,             flBinaryAlpha);
        PHelper().CreateFlag32(items, "Flags" DELIMITER "Dither", &flags, flDitherColor);
        PHelper().CreateFlag32(items, "Flags" DELIMITER "Dither Each MIP", &flags, flDitherEachMIPLevel);
        PHelper().CreateFlag32(items, "Flags" DELIMITER "Implicit Lighted", &flags, flImplicitLighted);

        PHelper().CreateFlag32(items, "Fade" DELIMITER "Enable Color", &flags, flFadeToColor);
        PHelper().CreateFlag32(items, "Fade" DELIMITER "Enabled Alpha", &flags, flFadeToAlpha);
        PHelper().CreateU8(items, "Fade" DELIMITER "Delay 'n' MIP", &fade_delay, 0, 255);
        PHelper().CreateU32(items, "Fade" DELIMITER "% of color to fade in", &fade_amount, 0, 100, 0);
        PHelper().CreateColor(items, "Fade" DELIMITER "Color", &fade_color);
        PHelper().CreateU8(items, "Fade" DELIMITER "Alpha", ((u8*)&fade_color) + 3, 0, 255);

        PHelper().CreateFlag32(items, "Border" DELIMITER "Enabled Color", &flags, flColorBorder);
        PHelper().CreateFlag32(items, "Border" DELIMITER "Enabled Alpha", &flags, flAlphaBorder);
        PHelper().CreateColor(items, "Border" DELIMITER "Color", &border_color);
        break;
    case ttBumpMap:
        PHelper().CreateChoose(items, "Bump" DELIMITER "Special NormalMap", &ext_normal_map_name, smTexture, base_name);
        PHelper().CreateFloat(items, "Bump" DELIMITER "Virtual Height (m)", &bump_virtual_height, 0.f, 0.1f, 0.001f, 3);
        break;
    case ttNormalMap:
        P = PHelper().CreateToken32(items, "Format", (u32*)&fmt, tfmt_token);
        P->Owner()->Enable(false);

        PHelper().CreateFlag32(items, "MipMaps" DELIMITER "Enabled", &flags, flGenerateMipMaps);
        PHelper().CreateToken32(items, "MipMaps" DELIMITER "Filter", (u32*)&mip_filter, tparam_token);
        break;
    case ttTerrain:
        P = PHelper().CreateToken32(items, "Format", (u32*)&fmt, tfmt_token);
        P->Owner()->Enable(false);

        PHelper().CreateFlag32(items, "Details" DELIMITER "Use As Diffuse", &flags, flDiffuseDetail);
        PHelper().CreateFlag32(items, "Details" DELIMITER "Use As Bump (R2)", &flags, flBumpDetail);
        PHelper().CreateChoose(items, "Details" DELIMITER "Texture", &detail_name, smTexture);
        PHelper().CreateFloat(items, "Details" DELIMITER "Scale", &detail_scale, 0.1f, 10000.f, 0.1f, 2);

        PHelper().CreateToken32(items, "Material" DELIMITER "Base", (u32*)&material, tmtl_token);
      //  PHelper().CreateFloat(items, "Material" DELIMITER "Weight", &material_weight);

        PHelper().CreateFloat(
    items, "Material" DELIMITER "Weight",
    &material_weight, 0.0f, 1.0f);


        P = PHelper().CreateFlag32(items, "Flags" DELIMITER "Implicit Lighted", &flags, flImplicitLighted);
        P->Owner()->Enable(false);
        break;
    }
}

BOOL STextureParams::similar(STextureParams& tp1, xr_vector<AnsiString>& sel_params)
{
    BOOL res = TRUE;

    xr_vector<AnsiString>::iterator it = sel_params.begin();
    xr_vector<AnsiString>::iterator it_e = sel_params.end();

    for (; it != it_e; ++it)
    {
        const AnsiString& par_name = *it;
        if (par_name == "Type")
        {
            res = (type == tp1.type);
        }
        else if (par_name == "Source" DELIMITER "Width")
        {
            res = (width == tp1.width);
        }
        else if (par_name == "Source" DELIMITER "Height")
        {
            res = (height == tp1.height);
        }
        else if (par_name == "Source" DELIMITER "Alpha")
        {
            res = (HasAlpha() == tp1.HasAlpha());
        }
        else if (par_name == "Format")
        {
            res = (fmt == tp1.fmt);
        }
        else if (par_name == "MipMaps" DELIMITER "Enabled")
        {
            res = (flags.test(flGenerateMipMaps) == tp1.flags.test(flGenerateMipMaps));
        }
        else if (par_name == "MipMaps" DELIMITER "Filter")
        {
            res = (mip_filter == tp1.mip_filter);
        }
        else if (par_name == "Bump" DELIMITER "Mode")
        {
            res = (bump_mode == tp1.bump_mode);
        }
        else if (par_name == "Bump" DELIMITER "Texture")
        {
            res = (bump_name == tp1.bump_name);
        }
        else if (par_name == "Details" DELIMITER "Use As Diffuse")
        {
            res = (flags.test(flDiffuseDetail) == tp1.flags.test(flDiffuseDetail));
        }
        else if (par_name == "Details" DELIMITER "Use As Bump (R2)")
        {
            res = (flags.test(flBumpDetail) == tp1.flags.test(flBumpDetail));
        }
        else if (par_name == "Details" DELIMITER "Texture")
        {
            res = (detail_name == tp1.detail_name);
        }
        else if (par_name == "Details" DELIMITER "Scale")
        {
            res = (fsimilar(detail_scale, tp1.detail_scale));
        }
        else if (par_name == "Material" DELIMITER "Base")
        {
            res = (material == tp1.material);
        }
        else if (par_name == "Material" DELIMITER "Weight")
        {
            res = (fsimilar(material_weight, tp1.material_weight));
        }
        else if (par_name == "Flags" DELIMITER "Binary Alpha")
        {
            res = (flags.test(flBinaryAlpha) == tp1.flags.test(flBinaryAlpha));
        }
        else if (par_name == "Flags" DELIMITER "Dither")
        {
            res = (flags.test(flDitherColor) == tp1.flags.test(flDitherColor));
        }
        else if (par_name == "Flags" DELIMITER "Dither Each MIP")
        {
            res = (flags.test(flDitherEachMIPLevel) == tp1.flags.test(flDitherEachMIPLevel));
        }
        else if (par_name == "Flags" DELIMITER "Implicit Lighted")
        {
            res = (flags.test(flImplicitLighted) == tp1.flags.test(flImplicitLighted));
        }
        else if (par_name == "Fade" DELIMITER "Enable Color")
        {
            res = (flags.test(flFadeToColor) == tp1.flags.test(flFadeToColor));
        }
        else if (par_name == "Fade" DELIMITER "Enabled Alpha")
        {
            res = (flags.test(flFadeToAlpha) == tp1.flags.test(flFadeToAlpha));
        }
        else if (par_name == "Fade" DELIMITER "Delay 'n' MIP")
        {
            res = (fade_delay == tp1.fade_delay);
        }
        else if (par_name == "Fade" DELIMITER "% of color to fade in")
        {
            res = (fade_amount == tp1.fade_amount);
        }
        else if (par_name == "Fade" DELIMITER "Color")
        {
            res = (fade_color == tp1.fade_color);
        }
        else if (par_name == "Fade" DELIMITER "Alpha")
        {
            res = (color_get_A(fade_color) == color_get_A(tp1.fade_color));
        }
        else if (par_name == "Border" DELIMITER "Enabled Color")
        {
            res = (flags.test(flColorBorder) == tp1.flags.test(flColorBorder));
        }
        else if (par_name == "Border" DELIMITER "Enabled Alpha")
        {
            res = (flags.test(flAlphaBorder) == tp1.flags.test(flAlphaBorder));
        }
        else if (par_name == "Border" DELIMITER "Color")
        {
            res = (border_color == tp1.border_color);
        }
        else if (par_name == "Bump" DELIMITER "Special NormalMap")
        {
            res = (ext_normal_map_name == tp1.ext_normal_map_name);
        }
        else if (par_name == "Bump" DELIMITER "Virtual Height (m)")
        {
            res = (fsimilar(bump_virtual_height, tp1.bump_virtual_height));
        }
        else
            Msg("! unknown filter [%s]", par_name.c_str());
        if (!res)
            break;
    }

    return res;
}

LPCSTR STextureParams::FormatString() { return get_token_name(tfmt_token, fmt); }
/*u32 STextureParams::MemoryUsage(LPCSTR base_name)
{
    u32 mem_usage = width * height * 4;
    if (flags.test(flGenerateMipMaps))
    {
        mem_usage *= 3ul;
        mem_usage /= 2ul;
    }
    switch (fmt)
    {
    case STextureParams::tfDXT1:
    case STextureParams::tfADXT1: mem_usage /= 6; break;
    case STextureParams::tfDXT3:
    case STextureParams::tfDXT5: mem_usage /= 4; break;
    case STextureParams::tf4444:
    case STextureParams::tf1555:
    case STextureParams::tf565: mem_usage /= 2; break;
    case STextureParams::tfRGBA: break;
    }
    string_path fn;
    FS.update_path(fn, _game_textures_, EFS.ChangeFileExt(base_name, ".seq").c_str());
    if (FS.exist(fn))
    {
        string128 buffer;
        IReader* F = FS.r_open(0, fn);
        F->r_string(buffer, sizeof(buffer));
        int cnt = 0;
        while (!F->eof())
        {
            F->r_string(buffer, sizeof(buffer));
            cnt++;
        }
        FS.r_close(F);
        mem_usage *= cnt ? cnt : 1;
    }
    return mem_usage;
}*/

u32 STextureParams::MemoryUsage(LPCSTR base_name)
{
    if (width <= 0 || height <= 0)
        return 0;

    constexpr u64 maxUsage = u64(0xffffffffu);

    u64 blockBytes = 0;
    u64 pixelBytes = 0;

    switch (fmt)
    {
    case tfDXT1:
    case tfADXT1:
        blockBytes = 8;
        break;

    case tfDXT3:
    case tfDXT5:
        blockBytes = 16;
        break;

    case tf4444:
    case tf1555:
    case tf565:
    case tfA8L8:
        pixelBytes = 2;
        break;

    case tfA8:
    case tfL8:
        pixelBytes = 1;
        break;

    case tfRGB:
        pixelBytes = 3;
        break;

    case tfRGBA:
    case tfNVHS:
    case tfNVHU:
        pixelBytes = 4;
        break;

    default:
        return 0;
    }

    u64 w = u64(width);
    u64 h = u64(height);
    u64 memUsage = 0;

    const bool generateMipMaps =
        flags.test(flGenerateMipMaps);

    for (;;)
    {
        u64 levelSize;

        if (blockBytes)
        {
            const u64 blocksX = (w + 3) / 4;
            const u64 blocksY = (h + 3) / 4;

            levelSize = blocksX * blocksY * blockBytes;
        }
        else
        {
            levelSize = w * h * pixelBytes;
        }

        if (levelSize > maxUsage - memUsage)
            return u32(maxUsage);

        memUsage += levelSize;

        if (!generateMipMaps || (w == 1 && h == 1))
            break;

        w = w > 1 ? w / 2 : 1;
        h = h > 1 ? h / 2 : 1;
    }

    if (!base_name || !base_name[0])
        return u32(memUsage);

    string_path fn;

    FS.update_path(
        fn,
        _game_textures_,
        EFS.ChangeFileExt(base_name, ".seq").c_str());

    if (FS.exist(fn))
    {
        IReader* F = FS.r_open(0, fn);

        if (F)
        {
            string256 buffer{};
            u64 frameCount = 0;

            // Read the FPS or optional "cycled" header.
            if (!F->eof())
            {
                F->r_string(buffer, sizeof(buffer));

                if (xr_stricmp(buffer, "cycled") == 0
                    && !F->eof())
                {
                    F->r_string(buffer, sizeof(buffer));
                }
            }

            // Count only non-empty texture names.
            while (!F->eof())
            {
                F->r_string(buffer, sizeof(buffer));
                _Trim(buffer);

                if (buffer[0])
                    ++frameCount;
            }

            FS.r_close(F);

            if (frameCount)
            {
                if (frameCount > maxUsage / memUsage)
                    return u32(maxUsage);

                memUsage *= frameCount;
            }
        }
    }

    return u32(memUsage);
}

#endif
} // namespace xray::render::RENDER_NAMESPACE
