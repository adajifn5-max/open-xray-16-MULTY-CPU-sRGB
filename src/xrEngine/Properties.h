#ifndef xrPROPERTIES_H
#define xrPROPERTIES_H

#pragma once
#include <cstring>
#include <type_traits>
#pragma pack(push, 4)

// Parameter/Property specifications

// *** FORMAT ***
// u32 type
// stringZ name
// [] data

enum xrProperties : u32
{
    xrPID_MARKER = 0,
    xrPID_MATRIX, // really only name(stringZ) is written into stream
    xrPID_CONSTANT, // really only name(stringZ) is written into stream
    xrPID_TEXTURE, // really only name(stringZ) is written into stream
    xrPID_INTEGER,
    xrPID_FLOAT,
    xrPID_BOOL,
    xrPID_TOKEN,
    xrPID_CLSID,
    xrPID_OBJECT, // really only name(stringZ) is written into stream
    xrPID_STRING, // really only name(stringZ) is written into stream
    xrPID_MARKER_TEMPLATE,
};

struct xrP_Integer
{
    int value;
    int min;
    int max;

    xrP_Integer() : value(0), min(0), max(255) {}
};

struct xrP_Float
{
    float value;
    float min;
    float max;

    xrP_Float() : value(0), min(0), max(1) {}
};

struct xrP_BOOL
{
    BOOL value;
    xrP_BOOL() : value(FALSE) {}
};

struct xrP_TOKEN
{
    struct Item
    {
        u32 ID;
        string64 str;
    };

    u32 IDselected;
    u32 Count;

    //--- elements: (ID,string64)

    xrP_TOKEN() : IDselected(0), Count(0) {}
};

struct xrP_CLSID
{
    CLASS_ID Selected;
    u32 Count;
    //--- elements: (...)

    xrP_CLSID() : Selected(0), Count(0) {}
};

struct xrP_Template
{
    u32 Type;
    u32 Limit;
};

// Base class
class CPropertyBase
{
protected:
public:
    virtual pcstr getName() = 0;
    virtual pcstr getComment() = 0;

    virtual void Save(IWriter& fs) = 0;
    virtual void Load(IReader& fs, u16 version) = 0;
};

// Writers
IC void xrPWRITE(IWriter& fs, u32 ID, pcstr name, const void* data, size_t size)
{
    fs.w_u32(ID);
    fs.w_stringZ(name);
    if (data && size)
        fs.w(data, size);
}
IC void xrPWRITE_MARKER(IWriter& fs, pcstr name) { xrPWRITE(fs, xrPID_MARKER, name, 0, 0); }
#define xrPWRITE_PROP(FS, name, ID, data)            \
    \
{                                             \
        xrPWRITE(fs, ID, name, &data, sizeof(data)); \
    \
}

// Readers
IC u32 xrPREAD(IReader& fs)
{
    u32 T = fs.r_u32();
    fs.skip_stringZ();
    return T;
}
// IC void xrPREAD_MARKER(IReader& fs) { R_ASSERT(xrPID_MARKER == xrPREAD(fs)); }
// 2.13.7: always read and validate the marker, even after a diagnostic failure elsewhere.
IC void xrPREAD_MARKER(IReader& fs)
{
    CHECK_OR_EXIT(xrPID_MARKER == xrPREAD(fs), "xrPREAD_MARKER: unexpected property type");
}
/*
#define xrPREAD_PROP(fs, ID, data)                                                                 \
    \
{                                                                                           \
        R_ASSERT(ID == xrPREAD(fs));                                                               \
        fs.r(&data, sizeof(data));                                                                 \
        switch (ID)                                                                                \
        {                                                                                          \
        case xrPID_TOKEN: fs.advance(((xrP_TOKEN*)&data)->Count * sizeof(xrP_TOKEN::Item)); break; \
        case xrPID_CLSID: fs.advance(((xrP_CLSID*)&data)->Count * sizeof(CLASS_ID)); break;        \
        };                                                                                         \
    \
}
*/
// 2.13.7: validate typed properties and their remaining payload without type punning.
template <class T>
IC void xrPREAD_PROP(IReader& fs, u32 ID, T& data)
{
    CHECK_OR_EXIT(ID == xrPREAD(fs), "xrPREAD_PROP: unexpected property type");
    fs.r(&data, sizeof(data));

    if constexpr (std::is_same_v<T, xrP_TOKEN> || std::is_same_v<T, xrP_CLSID>)
    {
        constexpr size_t itemSize = std::is_same_v<T, xrP_TOKEN> ? sizeof(xrP_TOKEN::Item) : sizeof(CLASS_ID);
        constexpr u32 expected = std::is_same_v<T, xrP_TOKEN> ? xrPID_TOKEN : xrPID_CLSID;
        CHECK_OR_EXIT(ID == expected, "xrPREAD_PROP: inconsistent array property type");
        const auto remaining = fs.elapsed();
        CHECK_OR_EXIT(remaining >= 0 && data.Count <= static_cast<size_t>(remaining) / itemSize,
            "xrPREAD_PROP: invalid array extent");
        fs.advance(static_cast<size_t>(data.Count) * itemSize);
    }
    else
    {
        CHECK_OR_EXIT(ID != xrPID_TOKEN && ID != xrPID_CLSID,
            "xrPREAD_PROP: inconsistent scalar property type");
        if constexpr (std::is_array_v<T> && std::is_same_v<std::remove_extent_t<T>, char>)
        {
            CHECK_OR_EXIT(std::memchr(data, 0, sizeof(data)) != nullptr,
                "xrPREAD_PROP: unterminated fixed-size string");
        }
    }
}

// template <class T>
// IC void xrPWRITE_PROP (IWriter& FS, pcstr name, u32 ID, T& data)
//{
// xrPWRITE (FS,ID,name,&data,sizeof(data));
//}

// template <class T>
// IC void xrPREAD_PROP (IReader& FS, u32 ID, T& data)
//{
// R_ASSERT(ID==xrPREAD(FS)); FS.Read(&data,sizeof(data));
// switch (ID)
// {
// case xrPID_TOKEN: FS.Advance(((xrP_TOKEN*)&data)->Count * sizeof(xrP_TOKEN::Item)); break;
// case xrPID_CLSID: FS.Advance(((xrP_CLSID*)&data)->Count * sizeof(CLASS_ID)); break;
// };
//}
#pragma pack(pop)
#endif // xrPROPERTIES_H
