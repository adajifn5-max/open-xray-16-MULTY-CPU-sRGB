// #include "stdafx.h"
#include "stdafx_c2.h"
#pragma hdrstop
#include "net_utils.h"
#include "xrCommon/math_funcs.h"
#include "xrCore/_compressed_normal.h"
#include <cstring>

// 2.13.4/5: a packet must never advertise bytes beyond its backing array.
void NET_Packet::construct(const void* data, unsigned size)
{
    CHECK_OR_EXIT(size <= NET_PacketSizeLimit && (data || size == 0),
        "NET_Packet::construct: invalid source or size");
    if (size != 0)
        std::memcpy(B.data, data, size);
    B.count = size;
}

namespace
{
u32 PacketStringSize(const NET_Packet& packet)
{
    CHECK_OR_EXIT(packet.B.count <= NET_PacketSizeLimit && packet.r_pos < packet.B.count,
        "NET_Packet: missing string data");
    const auto* start = reinterpret_cast<pcstr>(packet.B.data + packet.r_pos);
    const auto* end = static_cast<pcstr>(std::memchr(start, 0, packet.B.count - packet.r_pos));
    CHECK_OR_EXIT(end != nullptr, "NET_Packet: unterminated string");
    return static_cast<u32>(end - start) + 1;
}
}

// ---NET_Packet

// writing

//void NET_Packet::w(const void* p, u32 count)
//{
//    R_ASSERT(inistream == NULL || w_allow);
//    VERIFY(p && count);
//    VERIFY(B.count + count < NET_PacketSizeLimit);
//    CopyMemory(&B.data[B.count], p, count);
//    B.count += count;
//    VERIFY(B.count < NET_PacketSizeLimit);
//}

void NET_Packet::w(const void* p, u32 count)
{
    R_ASSERT(inistream == NULL || w_allow);

    CHECK_OR_EXIT(p && count,
        "NET_Packet::w: invalid source or size");

    CHECK_OR_EXIT(
        B.count < NET_PacketSizeLimit &&
        count < NET_PacketSizeLimit - B.count,
        "NET_Packet::w: buffer overflow");

    CopyMemory(&B.data[B.count], p, count);
    B.count += count;
}

void NET_Packet::w_float_q16(float a, float min, float max)
{
    VERIFY(a >= min && a <= max);
    float q = (a - min) / (max - min);
    w_u16(u16(iFloor(q * 65535.f + 0.5f)));
}

void NET_Packet::w_float_q8(float a, float min, float max)
{
    VERIFY(a >= min && a <= max);
    float q = (a - min) / (max - min);
    w_u8(u8(iFloor(q * 255.f + 0.5f)));
}

void NET_Packet::w_angle16(float a) { w_float_q16(angle_normalize(a), 0, PI_MUL_2); }
void NET_Packet::w_angle8(float a) { w_float_q8(angle_normalize(a), 0, PI_MUL_2); }
void NET_Packet::w_dir(const Fvector& D) { w_u16(pvCompress(D)); }

void NET_Packet::w_sdir(const Fvector& D)
{
    Fvector C;
    float mag = D.magnitude();
    if (mag > EPS_S)
    {
        C.div(D, mag);
    }
    else
    {
        C.set(0, 0, 1);
        mag = 0;
    }
    w_dir(C);
    w_float(mag);
}

void NET_Packet::w_stringZ(const shared_str& p)
{
    W_guard g(&w_allow);
    if (p.c_str())
        w(p.c_str(), p.size() + 1);
    else
    {
        IIniFileStream* tmp = inistream;
        inistream = NULL;
        w_u8(0);
        inistream = tmp; // hack -(
    }

    INI_W(w_stringZ(p.c_str()));
}

void NET_Packet::w_matrix(Fmatrix& M)
{
    w_vec3(M.i);
    w_vec3(M.j);
    w_vec3(M.k);
    w_vec3(M.c);
}

void NET_Packet::w_chunk_open8(u32& position)
{
    position = w_tell();
    w_u8(0);
    INI_ASSERT(w_chunk_open8)
}

//void NET_Packet::w_chunk_close8(u32 position)
//{
//    u32 size = u32(w_tell() - position) - sizeof(u8);
//    VERIFY(size < 256);
//    u8 _size = (u8)size;
//    w_seek(position, &_size, sizeof(_size));
//    INI_ASSERT(w_chunk_close8)
//}

void NET_Packet::w_chunk_close8(u32 position)
{
    const u32 end = w_tell();

    CHECK_OR_EXIT(
        position <= end &&
        end - position >= sizeof(u8),
        "NET_Packet: invalid Chunk8 position");

    const u32 size = end - position - sizeof(u8);

    CHECK_OR_EXIT(size <= 255u,
        "NET_Packet: Chunk8 overflow");

    u8 _size = (u8)size;

    w_seek(position, &_size, sizeof(_size));

    INI_ASSERT(w_chunk_close8)
}

void NET_Packet::w_chunk_open16(u32& position)
{
    position = w_tell();
    w_u16(0);
    INI_ASSERT(w_chunk_open16)
}

//void NET_Packet::w_chunk_close16(u32 position)
//{
//    u32 size = u32(w_tell() - position) - sizeof(u16);
//    VERIFY(size < 65536);
//    u16 _size = (u16)size;
//    w_seek(position, &_size, sizeof(_size));
//    INI_ASSERT(w_chunk_close16)
//}

void NET_Packet::w_chunk_close16(u32 position)
{
    const u32 end = w_tell();

    CHECK_OR_EXIT(
        position <= end &&
        end - position >= sizeof(u16),
        "NET_Packet: invalid Chunk16 position");

    const u32 size = end - position - sizeof(u16);

    CHECK_OR_EXIT(size <= 65535u,
        "NET_Packet: Chunk16 overflow");

    u16 _size = (u16)size;

    w_seek(position, &_size, sizeof(_size));

    INI_ASSERT(w_chunk_close16)
}

// reading
void NET_Packet::read_start()
{
    r_pos = 0;
    INI_W(move_begin());
}

u32 NET_Packet::r_begin(u16& type) // returns time of receiving
{
    r_pos = 0;
    if (!inistream)
        r_u16(type);
    else
        inistream->r_u16(type);

    return timeReceive;
}

//void NET_Packet::w_seek(u32 pos, const void* p, u32 count)
//{
//    VERIFY(p && count && (pos + count <= B.count));
//    CopyMemory(&B.data[pos], p, count);
//    //. INI_ASSERT (w_seek)
//}

void NET_Packet::w_seek(u32 pos, const void* p, u32 count)
{
    CHECK_OR_EXIT(p && count,
        "NET_Packet::w_seek: invalid source or size");

    CHECK_OR_EXIT(
        B.count <= NET_PacketSizeLimit &&
        pos <= B.count &&
        count <= B.count - pos,
        "NET_Packet::w_seek: buffer overflow");

    CopyMemory(&B.data[pos], p, count);

    //. INI_ASSERT (w_seek)
}

void NET_Packet::r_seek(u32 pos)
{
    INI_ASSERT(r_seek)
    //AVO: changed changed condition to <= as all net packet script utils are using r_seek(0) to read the entire packet.
    // VERIFY(pos <= B.count);
    // 2.13.5: validate before modifying the cursor in every build.
    CHECK_OR_EXIT(B.count <= NET_PacketSizeLimit && pos <= B.count,
        "NET_Packet::r_seek: invalid position");
    //VERIFY(pos < B.count);
    r_pos = pos;
}

u32 NET_Packet::r_tell()
{
    INI_ASSERT(r_tell)
    return r_pos;
}

//void NET_Packet::r(void* p, u32 count)
//{
//    R_ASSERT(inistream == NULL);
//    VERIFY(p && count);
//    CopyMemory(p, &B.data[r_pos], count);
//    r_pos += count;
//    VERIFY(r_pos <= B.count);
//}

void NET_Packet::r(void* p, u32 count)
{
    R_ASSERT(inistream == NULL);

    CHECK_OR_EXIT(p && count,
        "NET_Packet::r: invalid destination or size");

    CHECK_OR_EXIT(
        B.count <= NET_PacketSizeLimit &&
        r_pos <= B.count &&
        count <= B.count - r_pos,
        "NET_Packet::r: buffer overread");

    CopyMemory(p, &B.data[r_pos], count);
    r_pos += count;
}

bool NET_Packet::r_eof()
{
    INI_ASSERT(r_eof)
    // return (r_pos >= B.count);
    // 2.13.5: distinguish EOF from an invalid cursor.
    CHECK_OR_EXIT(B.count <= NET_PacketSizeLimit && r_pos <= B.count,
        "NET_Packet::r_eof: invalid cursor");
    return r_pos == B.count;
}

u32 NET_Packet::r_elapsed()
{
    INI_ASSERT(r_elapsed)
    // return (B.count - r_pos);
    // 2.13.5: prevent unsigned underflow.
    CHECK_OR_EXIT(B.count <= NET_PacketSizeLimit && r_pos <= B.count,
        "NET_Packet::r_elapsed: invalid cursor");
    return B.count - r_pos;
}

void NET_Packet::r_advance(u32 size)
{
    INI_ASSERT(r_advance)
    // r_pos += size;
    // VERIFY(r_pos <= B.count);
    // 2.13.5: use subtraction after validating the cursor.
    CHECK_OR_EXIT(B.count <= NET_PacketSizeLimit && r_pos <= B.count &&
        size <= B.count - r_pos, "NET_Packet::r_advance: buffer overread");
    r_pos += size;
}

// reading - utilities
void NET_Packet::r_vec3(Fvector& A)
{
    if (!inistream)
        r(&A, sizeof(Fvector));
    else
        inistream->r_vec3(A);
} // vec3

void NET_Packet::r_vec4(Fvector4& A)
{
    if (!inistream)
        r(&A, sizeof(Fvector4));
    else
        inistream->r_vec4(A);
} // vec4

void NET_Packet::r_float(float& A)
{
    if (!inistream)
        r(&A, sizeof(float));
    else
        inistream->r_float(A);
} // float

void NET_Packet::r_u64(u64& A)
{
    if (!inistream)
        r(&A, sizeof(u64));
    else
        inistream->r_u64(A);
} // qword (8b)

void NET_Packet::r_s64(s64& A)
{
    if (!inistream)
        r(&A, sizeof(s64));
    else
        inistream->r_s64(A);
} // qword (8b)

void NET_Packet::r_u32(u32& A)
{
    if (!inistream)
        r(&A, sizeof(u32));
    else
        inistream->r_u32(A);
} // dword (4b)

void NET_Packet::r_s32(s32& A)
{
    if (!inistream)
        r(&A, sizeof(s32));
    else
        inistream->r_s32(A);
} // dword (4b)

void NET_Packet::r_u16(u16& A)
{
    if (!inistream)
        r(&A, sizeof(u16));
    else
        inistream->r_u16(A);
} // word (2b)

void NET_Packet::r_s16(s16& A)
{
    if (!inistream)
        r(&A, sizeof(s16));
    else
        inistream->r_s16(A);
} // word (2b)

void NET_Packet::r_u8(u8& A)
{
    if (!inistream)
        r(&A, sizeof(u8));
    else
        inistream->r_u8(A);
} // byte (1b)

void NET_Packet::r_s8(s8& A)
{
    if (!inistream)
        r(&A, sizeof(s8));
    else
        inistream->r_s8(A);
} // byte (1b)

// IReader compatibility
Fvector NET_Packet::r_vec3()
{
    Fvector A;
    r_vec3(A);
    return (A);
}

Fvector4 NET_Packet::r_vec4()
{
    Fvector4 A;
    r_vec4(A);
    return (A);
}

float NET_Packet::r_float_q8(float min, float max)
{
    float A;
    r_float_q8(A, min, max);
    return A;
}

float NET_Packet::r_float_q16(float min, float max)
{
    float A;
    r_float_q16(A, min, max);
    return A;
}

float NET_Packet::r_float()
{
    float A;
    r_float(A);
    return (A);
} // float

u64 NET_Packet::r_u64()
{
    u64 A = 0;
    r_u64(A);
    return (A);
} // qword (8b)

s64 NET_Packet::r_s64()
{
    s64 A = 0;
    r_s64(A);
    return (A);
} // qword (8b)

u32 NET_Packet::r_u32()
{
    u32 A = 0;
    r_u32(A);
    return (A);
} // dword (4b)

s32 NET_Packet::r_s32()
{
    s32 A = 0;
    r_s32(A);
    return (A);
} // dword (4b)

u16 NET_Packet::r_u16()
{
    u16 A = 0;
    r_u16(A);
    return (A);
} // word (2b)

s16 NET_Packet::r_s16()
{
    s16 A = 0;
    r_s16(A);
    return (A);
} // word (2b)

u8 NET_Packet::r_u8()
{
    u8 A = 0;
    r_u8(A);
    return (A);
} // byte (1b)

s8 NET_Packet::r_s8()
{
    s8 A = 0;
    r_s8(A);
    return (A);
}

void NET_Packet::r_float_q16(float& A, float min, float max)
{
    u16 val = 0;
    r_u16(val);
    A = (float(val) * (max - min)) / 65535.f + min; // floating-point-error possible
    VERIFY((A >= min - EPS_S) && (A <= max + EPS_S));
}

void NET_Packet::r_float_q8(float& A, float min, float max)
{
    u8 val = 0;
    r_u8(val);
    A = (float(val) / 255.0001f) * (max - min) + min; // floating-point-error possible
    VERIFY((A >= min) && (A <= max));
}

void NET_Packet::r_angle16(float& A) { r_float_q16(A, 0, PI_MUL_2); }
void NET_Packet::r_angle8(float& A) { r_float_q8(A, 0, PI_MUL_2); }
void NET_Packet::r_dir(Fvector& A)
{
    u16 t = 0;
    r_u16(t);
    pvDecompress(A, t);
}

void NET_Packet::r_sdir(Fvector& A)
{
    u16 t;
    float s;
    r_u16(t);
    r_float(s);
    pvDecompress(A, t);
    A.mul(s);
}

// void NET_Packet::r_stringZ(pstr S)
// {
    // if (!inistream)
    // {
        // pcstr data = pcstr(&B.data[r_pos]);
        // size_t len = xr_strlen(data);
        // r(S, (u32)len + 1);
    // }
    // else
    // {
        // inistream->r_string(S, 4096); //???
    // }
// }
// 2.13.4: a raw pointer alone cannot describe the destination capacity.
// Unsized raw-pointer overload removed; see the bounded overloads in net_utils.h.

void NET_Packet::r_stringZ(xr_string& dest)
{
    if (!inistream)
    {
        // dest = pcstr(&B.data[r_pos]);
        // r_advance(u32(dest.size() + 1));
        // 2.13.4: locate the terminator inside the packet before assigning.
        const u32 length = PacketStringSize(*this);
        dest.assign(reinterpret_cast<pcstr>(B.data + r_pos), length - 1);
        r_advance(length);
    }
    else
    {
        // string4096 buff;
        // inistream->r_string(buff, sizeof(buff));
        // dest = buff;
        // 2.13.4: keep the existing INI stream path bounded.
        string4096 buff = {};
        r_stringZ_s(buff);
        dest = buff;
    }
}

void NET_Packet::r_stringZ(shared_str& dest)
{
    if (!inistream)
    {
        // dest = pcstr(&B.data[r_pos]);
        // r_advance(dest.size() + 1);
        // 2.13.4: validate the terminator before shared_str scans the string.
        const u32 length = PacketStringSize(*this);
        dest = reinterpret_cast<pcstr>(B.data + r_pos);
        r_advance(length);
    }
    else
    {
        // string4096 buff = { 0 };
        // inistream->r_string(buff, sizeof(buff));
        // dest = buff;
        // 2.13.4: use the bounded INI stream path.
        string4096 buff = {};
        r_stringZ_s(buff);
        dest = buff;
    }
}

void NET_Packet::skip_stringZ()
{
    if (!inistream)
    {
        // pcstr data = pcstr(&B.data[r_pos]);
        // u32 len = xr_strlen(data);
        // r_advance(len + 1);
        // 2.13.4: skip only a validated string.
        r_advance(PacketStringSize(*this));
    }
    else
    {
        inistream->skip_stringZ();
    }
}

void NET_Packet::r_matrix(Fmatrix& M)
{
    r_vec3(M.i);
    M._14_ = 0;
    r_vec3(M.j);
    M._24_ = 0;
    r_vec3(M.k);
    M._34_ = 0;
    r_vec3(M.c);
    M._44_ = 1;
}

void NET_Packet::r_clientID(ClientID& C)
{
    u32 tmp;
    r_u32(tmp);
    C.set(tmp);
}

void NET_Packet::r_stringZ_s(pstr string, u32 const size)
{
    // if (inistream)
    // {
        // inistream->r_string(string, size);
        // return;
    // }
//
    // pcstr data = pcstr(B.data + r_pos);
    // u32 length = xr_strlen(data);
    // R_ASSERT2((length + 1) <= size, "buffer overrun");
    // r(string, length + 1);
    // 2.13.4: check both source and destination before copying.
    CHECK_OR_EXIT(string && size, "NET_Packet::r_stringZ_s: invalid destination");
    if (inistream)
    {
        inistream->r_string(string, size);
        CHECK_OR_EXIT(std::memchr(string, 0, size) != nullptr,
            "NET_Packet::r_stringZ_s: unterminated INI string");
        return;
    }

    const u32 length = PacketStringSize(*this);
    CHECK_OR_EXIT(length <= size, "NET_Packet::r_stringZ_s: destination too small");
    r(string, length);
}
