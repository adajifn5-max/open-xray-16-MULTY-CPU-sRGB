#include "stdafx.h"

#include "TextureDescrManager.h"
#include "ETextureParams.h"

#include "xrCore/Threading/ParallelForEach.hpp"
#include <cstring>
#include <cstdlib>
#include <cerrno>
#include <cmath>
#include <cctype>

namespace xray::render::RENDER_NAMESPACE
{
// eye-params
float r__dtex_range = 50;
class cl_dt_scaler : public R_constant_setup
{
public:
    float scale;

    cl_dt_scaler(float s) : scale(s) {}
    void setup(CBackend& cmd_list, R_constant* C) override { cmd_list.set_c(C, scale, scale, scale, 1 / r__dtex_range); }
};

void fix_texture_thm_name(pstr fn)
{
    pstr _ext = strext(fn);
    if (_ext && (!xr_stricmp(_ext, ".tga") || !xr_stricmp(_ext, ".thm") || !xr_stricmp(_ext, ".dds") ||
       !xr_stricmp(_ext, ".bmp") || !xr_stricmp(_ext, ".ogm")))
    {
        *_ext = 0;
    }
}

void CTextureDescrMngr::LoadLTX(pcstr initial, bool listTHM)
{
    ZoneScoped;

    string_path fname;
    FS.update_path(fname, initial, "textures.ltx");

    if (!FS.exist(fname))
        return;

#ifndef MASTER_GOLD
    Msg("Processing textures.ltx in [%s]", initial);
#endif

    CInifile ini(fname);

     const auto skipLtxSpace = [](const char* p)
    {
        while (*p &&
            std::isspace(static_cast<unsigned char>(*p)))
        {
            ++p;
        }

        return p;
    };

    const auto copyLtxField = [](
        const char* begin,
        const char* end,
        string_path& output) -> bool
    {
        if (!begin || !end || end <= begin)
            return false;

        const size_t length =
            static_cast<size_t>(end - begin);

        if (length >= sizeof(output))
            return false;

        std::memcpy(output, begin, length);
        output[length] = '\0';

        return true;
    };

    const auto parseLtxFloat = [](
        const char* begin,
        float& output,
        char*& end) -> bool
    {
        if (!begin)
            return false;

        errno = 0;

        const float value = std::strtof(begin, &end);

        if (end == begin ||
            errno == ERANGE ||
            !std::isfinite(value))
        {
            return false;
        }

        output = value;

        return true;
    };


    Lock lock;
    if (ini.section_exist("association"))
    {
        CInifile::Sect& data = ini.r_section("association");
#ifndef MASTER_GOLD
        Msg("\tsection [%s] has %d lines", data.Name.c_str(), data.Data.size());
#endif
        m_texture_details.reserve(m_texture_details.size() + data.Data.size());
        m_detail_scalers.reserve(m_detail_scalers.size() + data.Data.size());

        const auto processAssociation = [&](const CInifile::Item& item)
        {
            ZoneScopedN("Process association");
           /* if (listTHM)
                Msg("\t\t%s = %s", item.first.c_str(), item.second.c_str());

            lock.Enter();
            texture_desc& desc = m_texture_details[item.first];
            cl_dt_scaler*& dts = m_detail_scalers[item.first];
            lock.Leave();

            if (desc.m_assoc)
                xr_delete(desc.m_assoc);

            desc.m_assoc = xr_new<texture_assoc>();

            string_path T;
            float s;

            const int res = sscanf(item.second.c_str(), "%[^,],%f", T, &s);
            R_ASSERT4(res == 2, "Bad texture association", item.first.c_str(), fname);
            desc.m_assoc->detail_name = T;*/

            const char* value = item.second.c_str();
            const char* separator =
                value ? std::strchr(value, ',') : nullptr;

            string_path T{};
            float s = 0.0f;
            char* numberEnd = nullptr;

            if (!copyLtxField(value, separator, T) ||
                !parseLtxFloat(separator + 1, s, numberEnd) ||
                (*numberEnd != '\0' &&
                 *numberEnd != ',' &&
                 !std::isspace(
                     static_cast<unsigned char>(*numberEnd))))
            {
                Msg("! Bad texture association: '%s' in '%s'",
                    item.first.c_str(), fname);
                return;
            }

            if (listTHM)
                Msg("\t\t%s = %s", item.first.c_str(), value);

            lock.Enter();
            texture_desc& desc = m_texture_details[item.first];
            cl_dt_scaler*& dts = m_detail_scalers[item.first];
            lock.Leave();

            if (desc.m_assoc)
                xr_delete(desc.m_assoc);

            desc.m_assoc = xr_new<texture_assoc>();
            desc.m_assoc->detail_name = T;

            if (dts)
                dts->scale = s;
            else
                dts = xr_new<cl_dt_scaler>(s);

           // if (strstr(item.second.c_str(), "usage[diffuse_or_bump]"))
            //    desc.m_assoc->usage.set(texture_assoc::flDiffuseDetail | texture_assoc::flBumpDetail);
            
            if (strstr(item.second.c_str(), "usage[diffuse_or_bump]"))
{
    desc.m_assoc->usage.set(texture_assoc::flDiffuseDetail);
    desc.m_assoc->usage.set(texture_assoc::flBumpDetail);
}
            
            else if (strstr(item.second.c_str(), "usage[bump]"))
                desc.m_assoc->usage.set(texture_assoc::flBumpDetail);
            else if (strstr(item.second.c_str(), "usage[diffuse]"))
                desc.m_assoc->usage.set(texture_assoc::flDiffuseDetail);
        };
        xr_parallel_for_each(data.Data, processAssociation);
    } // "association"

    if (ini.section_exist("specification"))
    {
        CInifile::Sect& data = ini.r_section("specification");
#ifndef MASTER_GOLD
        Msg("\tsection [%s] has %d lines", data.Name.c_str(), data.Data.size());
#endif
        m_texture_details.reserve(m_texture_details.size() + data.Data.size());

        const auto processSpecification = [&](const CInifile::Item& item)
        {
          /*  if (listTHM)
                Msg("\t\t%s = %s", item.first.c_str(), item.second.c_str());

            lock.Enter();
            texture_desc& desc = m_texture_details[item.first];
            lock.Leave();

            if (desc.m_spec)
                xr_delete(desc.m_spec);

            desc.m_spec = xr_new<texture_spec>();

            string_path bmode;
            const int res =
                    sscanf(item.second.c_str(), "bump_mode[%[^]]], material[%f]", bmode, &desc.m_spec->m_material);
            R_ASSERT4(res == 2, "Bad texture specification", item.first.c_str(), fname);
            if ((bmode[0] == 'u') && (bmode[1] == 's') && (bmode[2] == 'e') && (bmode[3] == ':'))
            {
                // bump-map specified
                desc.m_spec->m_bump_name = bmode + 4;
            }*/

                 const char* value = item.second.c_str();

            constexpr char bumpPrefix[] = "bump_mode[";
            constexpr char materialPrefix[] = "material[";

            const char* begin =
                value && std::strncmp(
                    value, bumpPrefix, sizeof(bumpPrefix) - 1) == 0
                ? value + sizeof(bumpPrefix) - 1
                : nullptr;

            const char* end =
                begin ? std::strchr(begin, ']') : nullptr;

            const char* materialField =
                end && end[1] == ','
                ? skipLtxSpace(end + 2)
                : nullptr;

            string_path bmode{};
            float material = 0.0f;
            char* numberEnd = nullptr;

            if (!copyLtxField(begin, end, bmode) ||
                !materialField ||
                std::strncmp(
                    materialField,
                    materialPrefix,
                    sizeof(materialPrefix) - 1) != 0 ||
                !parseLtxFloat(
                    materialField + sizeof(materialPrefix) - 1,
                    material, numberEnd) ||
                *skipLtxSpace(numberEnd) != ']')
            {
                Msg("! Bad texture specification: '%s' in '%s'",
                    item.first.c_str(), fname);
                return;
            }

             if (!STextureParams::
                    IsValidLegacyMaterialValue(material))
            {
                Msg("! Invalid legacy material: "
                    "'%s' in '%s', value=%g",
                    item.first.c_str(),
                    fname,
                    material);

                return;
            }

            if (listTHM)
                Msg("\t\t%s = %s", item.first.c_str(), value);

            lock.Enter();
            texture_desc& desc = m_texture_details[item.first];
            lock.Leave();

            if (desc.m_spec)
                xr_delete(desc.m_spec);

            desc.m_spec = xr_new<texture_spec>();
            desc.m_spec->m_material = material;

            if (std::strncmp(bmode, "use:", 4) == 0)
            {
                desc.m_spec->m_bump_name = bmode + 4;
            }

        };

        xr_parallel_for_each(data.Data, processSpecification);
    } // "specification"
}

void CTextureDescrMngr::LoadTHM(LPCSTR initial, bool listTHM)
{
    ZoneScoped;

    FS_FileSet flist;
    FS.file_list(flist, initial, FS_ListFiles, "*.thm");

    if (flist.empty())
        return;

#ifndef MASTER_GOLD
    Msg("Processing %d .thm files in [%s]", flist.size(), initial);
#endif


    m_texture_details.reserve(m_texture_details.size() + flist.size());
    m_detail_scalers.reserve(m_detail_scalers.size() + flist.size());

    Lock lock;
    const auto processFile = [&](const FS_File& it)
    {
        ZoneScopedN("Process file");
        // Alundaio: Print list of *.thm to find bad .thms!
        if (listTHM)
            Log("\t", it.name.c_str());

        string_path fn;
        FS.update_path(fn, initial, it.name.c_str());
        IReader* F = FS.r_open(fn);
        R_ASSERT3(F, "Failed to open THM (case-sensitivity problem?)", it.name.c_str());

        xr_strcpy(fn, it.name.c_str());
        fix_texture_thm_name(fn);

        R_ASSERT3(F->find_chunk(THM_CHUNK_TYPE), "Cannot find THM chunk in file", fn);
        F->r_u32();
        STextureParams tp;
        tp.Load(*F);
        FS.r_close(F);
        if (STextureParams::ttImage == tp.type || STextureParams::ttTerrain == tp.type ||
            STextureParams::ttNormalMap == tp.type)
        {
            lock.Enter();
            texture_desc& desc = m_texture_details[fn];
            cl_dt_scaler*& dts = m_detail_scalers[fn];
            lock.Leave();

            if (tp.detail_name.size() &&
                tp.flags.is_any(STextureParams::flDiffuseDetail | STextureParams::flBumpDetail))
            {
                if (desc.m_assoc)
                    xr_delete(desc.m_assoc);

                desc.m_assoc = xr_new<texture_assoc>();
                desc.m_assoc->detail_name = tp.detail_name;
                if (dts)
                    dts->scale = tp.detail_scale;
                else
                    dts = xr_new<cl_dt_scaler>(tp.detail_scale);

                if (tp.flags.is(STextureParams::flDiffuseDetail))
                    desc.m_assoc->usage.set(texture_assoc::flDiffuseDetail);

                if (tp.flags.is(STextureParams::flBumpDetail))
                    desc.m_assoc->usage.set(texture_assoc::flBumpDetail);
            }
            if (desc.m_spec)
                xr_delete(desc.m_spec);

            desc.m_spec = xr_new<texture_spec>();
            desc.m_spec->m_material = float(tp.material) + tp.material_weight;
            desc.m_spec->m_use_steep_parallax = false;
            desc.m_spec->m_material_map_name =
    tp.material_map_name;

desc.m_spec->m_material_map_flags =
    tp.material_map_flags;
            if (tp.bump_mode == STextureParams::tbmUse)
            {
                desc.m_spec->m_bump_name = tp.bump_name;
            }
            else if (tp.bump_mode == STextureParams::tbmUseParallax)
            {
                desc.m_spec->m_bump_name = tp.bump_name;
                desc.m_spec->m_use_steep_parallax = true;
            }
        }
    };
    if (!listTHM)
        xr_parallel_for_each(flist, processFile);
    else
    {
        // We need precise info in the log when listTHM is specified.
        // Load in single thread, file by file.
        for (const FS_File& file : flist)
            processFile(file);
    }
}

void CTextureDescrMngr::Load()
{
    ZoneScoped;
#ifndef MASTER_GOLD
    CTimer timer;
    timer.Start();
#endif // #ifdef DEBUG

    const bool listTHM = strstr(Core.Params, "-list_thm");

    LoadLTX("$game_textures$", listTHM);
    LoadLTX("$level$", listTHM);

    LoadTHM("$game_textures$", listTHM);
    LoadTHM("$level$", listTHM);

#ifndef MASTER_GOLD
    Msg("%s, texture descriptions loaded for %d ms", __FUNCTION__, timer.GetElapsed_ms());
#endif
}

void CTextureDescrMngr::UnLoad()
{
    for (auto& it : m_texture_details)
    {
        xr_delete(it.second.m_assoc);
        xr_delete(it.second.m_spec);
    }
    m_texture_details.clear();
}

CTextureDescrMngr::~CTextureDescrMngr()
{
    ZoneScoped;

    for (auto& it : m_detail_scalers)
        xr_delete(it.second);

    m_detail_scalers.clear();
}

shared_str CTextureDescrMngr::GetBumpName(const shared_str& tex_name) const
{
    map_TD::const_iterator I = m_texture_details.find(tex_name);
    if (I != m_texture_details.end())
    {
        if (I->second.m_spec)
        {
            return I->second.m_spec->m_bump_name;
        }
    }
    return "";
}

BOOL CTextureDescrMngr::UseSteepParallax(const shared_str& tex_name) const
{
    map_TD::const_iterator I = m_texture_details.find(tex_name);
    if (I != m_texture_details.end())
    {
        if (I->second.m_spec)
        {
            return I->second.m_spec->m_use_steep_parallax;
        }
    }
    return FALSE;
}

float CTextureDescrMngr::GetMaterial(const shared_str& tex_name) const
{
    map_TD::const_iterator I = m_texture_details.find(tex_name);
    if (I != m_texture_details.end())
    {
        if (I->second.m_spec)
        {
            return I->second.m_spec->m_material;
        }
    }
    return 1.0f;
}
bool CTextureDescrMngr::GetMaterialMap(
    const shared_str& tex_name,
    shared_str& map_name,
    u32& map_flags) const
{
    map_name = shared_str();
    map_flags = 0;

    const auto I =
        m_texture_details.find(tex_name);

    if (I == m_texture_details.end())
        return false;

    const auto* spec = I->second.m_spec;

    if (!spec)
        return false;

    if (spec->m_material_map_flags !=
            STextureParams::MaterialMapEnabled ||
        spec->m_material_map_name.size() == 0)
    {
        return false;
    }

    map_name = spec->m_material_map_name;
    map_flags = spec->m_material_map_flags;

    return true;
}
void CTextureDescrMngr::GetTextureUsage(const shared_str& tex_name, bool& bDiffuse, bool& bBump) const
{
    map_TD::const_iterator I = m_texture_details.find(tex_name);
    if (I != m_texture_details.end())
    {
        if (I->second.m_assoc)
        {
            auto& usage = I->second.m_assoc->usage;
            bDiffuse = usage.test(texture_assoc::flDiffuseDetail);
            bBump = usage.test(texture_assoc::flBumpDetail);
        }
    }
}

BOOL CTextureDescrMngr::GetDetailTexture(const shared_str& tex_name, LPCSTR& res, R_constant_setup*& CS) const
{
    map_TD::const_iterator I = m_texture_details.find(tex_name);
    if (I != m_texture_details.end())
    {
        if (I->second.m_assoc)
        {
            texture_assoc* TA = I->second.m_assoc;
            res = TA->detail_name.c_str();
            map_CS::const_iterator It2 = m_detail_scalers.find(tex_name);
            CS = It2 == m_detail_scalers.end() ? 0 : It2->second;
            return TRUE;
        }
    }
    return FALSE;
}
} // namespace xray::render::RENDER_NAMESPACE
