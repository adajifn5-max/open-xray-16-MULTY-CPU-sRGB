// #include "stdafx.h"
#include "stdafx_c2.h"
#include "FileCRC32.h"
#include <string>
#include <set>
#include <cctype>
#include <limits>

void getFileCrc32(IReader* F, pcstr filePath, u32& outCrc, bool parseIncludes)
{
    outCrc = crc32(F->pointer(), F->length(), outCrc);
    string4096 str;
    if (parseIncludes)
    {
        while (!F->eof())
        {
            F->r_string(str, sizeof str);
            _Trim(str);
            if (str[0] && _Trim(str)[0] == '#' && strstr(str, "#include")) // handle includes
            {
                string_path inc_name;
                R_ASSERT(filePath && filePath[0]);
                if (_GetItem(str, 1, inc_name, '"'))
                {
                    xr_strlwr(inc_name);
                    string_path fn;
                    strconcat(sizeof fn, fn, filePath, inc_name);
                    const xr_string inc_path = EFS_Utils::ExtractFilePath(fn);
                    IReader* I = FS.r_open(fn);
                    R_ASSERT3(I, "Can't find include file:", inc_name);
                    addFileCrc32(I, inc_path.c_str(), outCrc, true);
                    FS.r_close(I);
                }
            }
        }
    }
}

void addFileCrc32(IReader* F, pcstr filePath, u32& outCrc, bool parseIncludes)
{
    u32 fileCrc = 0;
    getFileCrc32(F, filePath, fileCrc, parseIncludes);
    outCrc += fileCrc;
}

// 2.11.3-4: conservative dependency scan for R4. Never reuse a cache
// when the scanner cannot account for every potential include.
namespace
{
struct ShaderCrcScan
{
    ShaderIncludeOpen openInclude;
    u32 crc;
    std::set<std::string> visited;

    bool Add(const void* data, size_t size)
    {
        if (size > (std::numeric_limits<u32>::max)())
            return false;
        if (size)
            crc = crc32(data, static_cast<u32>(size), crc);
        return true;
    }

    bool Scan(IReader* reader, unsigned depth)
    {
        if (!reader || depth >= 64 || !Add(reader->begin(), reader->length()))
            return false;
        if (!reader->length())
            return true;
        const auto* bytes = static_cast<const char*>(reader->begin());
        // Splice physical lines before stripping comments (preprocessor order).
        std::string source;
        source.reserve(reader->length());
        for (size_t i = 0; i < reader->length(); ++i)
        {
            if (bytes[i] == '\\' && i + 1 < reader->length())
            {
                if (bytes[i+1] == '\n') { ++i; continue; }
                if (bytes[i+1] == '\r' && i + 2 < reader->length() && bytes[i+2] == '\n')
                { i += 2; continue; }
            }
            if (!bytes[i]) return false;
            source += bytes[i];
        }
        std::string clean;
        clean.reserve(source.size());
        bool block = false;
        char quote = 0;
        for (size_t i = 0; i < source.size(); ++i)
        {
            const char c = source[i];
            const char next = i + 1 < source.size() ? source[i+1] : 0;
            if (block)
            {
                if (c == '*' && next == '/') { block = false; ++i; }
                else if (c == '\n') clean += c;
                continue;
            }
            if (quote)
            {
                clean += c;
                if (c == quote || c == '\n') quote = 0;
                continue;
            }
            if (c == '"' || c == '\'') { quote = c; clean += c; continue; }
            if (c == '/' && next == '*') { block = true; clean += ' '; ++i; continue; }
            if (c == '/' && next == '/')
            {
                while (i < source.size() && source[i] != '\n') ++i;
                clean += '\n'; continue;
            }
            clean += c;
        }
        if (block) return false;
        size_t begin = clean.compare(0, 3, "\xef\xbb\xbf") == 0 ? 3 : 0;
        while (begin < clean.size())
        {
            const size_t newline = clean.find('\n', begin);
            const auto line = clean.substr(begin, newline == std::string::npos ? newline : newline - begin);
            begin = newline == std::string::npos ? clean.size() : newline + 1;
            size_t at = line.find_first_not_of(" \t\r\v\f");
            if (at == std::string::npos || line[at++] != '#') continue;
            at = line.find_first_not_of(" \t\r\v\f", at);
            if (at == std::string::npos || line.compare(at, 7, "include") != 0) continue;
            at += 7;
            if (at < line.size() && (std::isalnum(static_cast<unsigned char>(line[at])) || line[at] == '_')) continue;
            at = line.find_first_not_of(" \t\r\v\f", at);
            if (at == std::string::npos || (line[at] != '"' && line[at] != '<')) return false;
            const char end = line[at++] == '"' ? '"' : '>';
            const size_t stop = line.find(end, at);
            if (stop == std::string::npos || stop == at) return false;
            const std::string name = line.substr(at, stop - at);
            // Hash include spelling and a delimiter, even on repeat visits.
            if (!Add(name.c_str(), name.size() + 1)) return false;
            // Resolve identical names once. The R4 resolver is independent of parent file.
            if (!visited.insert(name).second) continue;
            if (visited.size() > 4096) return false;
            IReader* child = openInclude(name.c_str());
            if (!child) return false;
            const bool ok = Scan(child, depth + 1);
            FS.r_close(child);
            if (!ok) return false;
        }
        return true;
    }
};
}

bool getShaderFileCrc32(IReader* source, u32& outCrc, ShaderIncludeOpen openInclude)
{
    // Salt separates old additive cache keys from the ordered dependency scan.
    ShaderCrcScan scan{openInclude, 0x21130401u, {}};
    if (!openInclude || !scan.Scan(source, 0))
        return false;
    outCrc = scan.crc;
    return true;
}
