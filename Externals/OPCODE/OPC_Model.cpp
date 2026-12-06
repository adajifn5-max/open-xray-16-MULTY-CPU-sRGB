///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
 *  OPCODE - Optimized Collision Detection
 *  Copyright (C) 2001 Pierre Terdiman
 *  Homepage: http://www.codercorner.com/Opcode.htm
 */
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 *  Contains code for OPCODE models.
 *  \file       OPC_Model.cpp
 *  \author     Pierre Terdiman
 *  \date       March, 20, 2001
 */
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 *  The main collision wrapper, for all trees. Supported trees are:
 *  - Normal trees (2*N-1 nodes, full size)
 *  - No-leaf trees (N-1 nodes, full size)
 *  - Quantized trees (2*N-1 nodes, half size)
 *  - Quantized no-leaf trees (N-1 nodes, half size)
 *
 *  Usage:
 *
 *  1) Build an OPCODE_Model using a creation structure:
 *
 *  \code
 *      OPCODE_Model Sample;
 *
 *      OPCODECREATE OPCC;
 *      OPCC.NbTris         = ...;
 *      OPCC.NbVerts        = ...;
 *      OPCC.Tris           = ...;
 *      OPCC.Verts          = ...;
 *      OPCC.Rules          = ...;
 *      OPCC.NoLeaf         = ...;
 *      OPCC.Quantized      = ...;
 *      OPCC.KeepOriginal   = ...;
 *      bool Status = Sample.Build(OPCC);
 *  \endcode
 *
 *  2) Create a tree collider and setup it:
 *
 *  \code
 *      AABBTreeCollider TC;
 *      TC.SetFirstContact(...);
 *      TC.SetFullBoxBoxTest(...);
 *      TC.SetFullPrimBoxTest(...);
 *      TC.SetTemporalCoherence(...);
 *  \endcode
 *
 *  3) Setup object callbacks. Geometry & topology are NOT stored in the collision system,
 *  in order to save some ram. So, when the system needs them to perform accurate intersection
 *  tests, you're requested to provide the triangle-vertices corresponding to a given face index.
 *
 *  Ex:
 *
 *  \code
 *      static void ColCallback(udword triangleindex, VertexPointers& triangle, udword user_data)
 *      {
 *          // Get back Mesh0 or Mesh1 (you also can use 2 different callbacks)
 *          Mesh* MyMesh = (Mesh*)user_data;
 *          // Get correct triangle in the app-controlled database
 *          const Triangle* Tri = MyMesh->GetTriangle(triangleindex);
 *          // Setup pointers to vertices for the collision system
 *          triangle.Vertex[0] = MyMesh->GetVertex(Tri->mVRef[0]);
 *          triangle.Vertex[1] = MyMesh->GetVertex(Tri->mVRef[1]);
 *          triangle.Vertex[2] = MyMesh->GetVertex(Tri->mVRef[2]);
 *      }
 *
 *      // Setup callbacks
 *      TC.SetCallback0(ColCallback, udword(Mesh0));
 *      TC.SetCallback1(ColCallback, udword(Mesh1));
 *  \endcode
 *
 *  Of course, you should make this callback as fast as possible. And you're also not supposed
 *  to modify the geometry *after* the collision trees have been built. The alternative was to
 *  store the geometry & topology in the collision system as well (as in RAPID) but we have found
 *  this approach to waste a lot of ram in many cases.
 *
 *  Since version 1.2 you can also use plain pointers. It's a tiny bit faster, but not as safe.
 *
 *  Ex:
 *
 *  \code
 *      TC.SetPointers0(Mesh0->GetFaces(), Mesh0->GetVerts());
 *      TC.SetPointers1(Mesh1->GetFaces(), Mesh1->GetVerts());
 *  \endcode
 *
 *  4) Perform a collision query
 *
 *  \code
 *      // Setup cache
 *      static BVTCache ColCache;
 *      ColCache.Model0 = &Model0;
 *      ColCache.Model1 = &Model1;
 *
 *      // Collision query
 *      bool IsOk = TC.Collide(ColCache, World0, World1);
 *
 *      // Get collision status => if true, objects overlap
 *      BOOL Status = TC.GetContactStatus();
 *
 *      // Number of colliding pairs and list of pairs
 *      udword NbPairs = TC.GetNbPairs();
 *      const Pair* p = TC.GetPairs()
 *  \endcode
 *
 *  5) Stats
 *
 *  \code
 *      Model0.GetUsedBytes()   = number of bytes used for this collision tree
 *      TC.GetNbBVBVTests()     = number of BV-BV overlap tests performed during last query
 *      TC.GetNbPrimPrimTests() = number of Triangle-Triangle overlap tests performed during last query
 *      TC.GetNbBVPrimTests()   = number of Triangle-BV overlap tests performed during last query
 *  \endcode
 *
 *  \class      OPCODE_Model
 *  \author     Pierre Terdiman
 *  \version    1.2
 *  \date       March, 20, 2001
*/
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Precompiled Header
#include "pch.hpp"
#include <vector>
#include <limits>
#include <cstring>

namespace Opcode
{
#include "OPC_TreeBuilders.h"
} // namespace Opcode

using namespace Opcode;

OPCODECREATE::OPCODECREATE()
{
    NbTris = 0;
    NbVerts = 0;
    Tris = nullptr;
    Verts = nullptr;
    Rules = SPLIT_COMPLETE | SPLIT_LARGESTAXIS;
    NoLeaf = true;
    Quantized = true;
#ifdef __MESHMERIZER_H__
    CollisionHull = false;
#endif // __MESHMERIZER_H__
    KeepOriginal = false;
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 *  Constructor.
 */
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
OPCODE_Model::OPCODE_Model() : mSource(nullptr), mTree(nullptr), mNoLeaf(false), mQuantized(false)
{
#ifdef __MESHMERIZER_H__ // Collision hulls only supported within ICE !
    mHull = null;
#endif // __MESHMERIZER_H__
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 *  Destructor.
 */
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
OPCODE_Model::~OPCODE_Model()
{
    xr_delete(mSource);
    xr_delete(mTree);
#ifdef __MESHMERIZER_H__ // Collision hulls only supported within ICE !
    xr_delete(mHull);
#endif // __MESHMERIZER_H__
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 *  Builds a collision model.
 *  \param      create      [in] model creation structure
 *  \return     true if success
 */
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
bool OPCODE_Model::Build(const OPCODECREATE& create)
{
    // 1) Checkings
    if (!create.NbTris || !create.Tris || !create.Verts)
        return false;

    // In this lib, we only support complete trees
    if (!(create.Rules & SPLIT_COMPLETE))
        return SetIceError; //("OPCODE WARNING: supports complete trees only! Use SPLIT_COMPLETE.\n");

    // Check topology. If the model contains degenerate faces, collision report can be wrong in some cases.
    // e.g. it happens with the standard MAX teapot. So clean your meshes first... If you don't have a mesh cleaner
    // you can try this: www.codercorner.com/Consolidation.zip
    const IndexedTriangle* Tris = (const IndexedTriangle*)create.Tris;
    udword NbDegenerate = 0;
    for (udword i = 0; i < create.NbTris; i++)
    {
        if (Tris[i].IsDegenerate())
            NbDegenerate++;
    }
    if (NbDegenerate)
    {
        Log("OPCODE WARNING: found %d degenerate faces in model! Collision might report wrong results!\n",
            NbDegenerate);
    }
    // We continue nonetheless....

    // 2) Build a generic AABB Tree.
    mSource = xr_new<AABBTree>();
    CHECKALLOC(mSource);

    // 2-1) Setup a builder. Our primitives here are triangles from input mesh,
    // so we use an AABBTreeOfTrianglesBuilder.....
    AABBTreeOfTrianglesBuilder TB;
    TB.mTriList = Tris;
    TB.mVerts = create.Verts;
    TB.mRules = create.Rules;
    TB.mNbPrimitives = create.NbTris;
    if (!mSource->Build(&TB))
        return false;

    // 3) Create an optimized tree according to user-settings
    // 3-1) Create the correct class
    mNoLeaf = create.NoLeaf;
    mQuantized = create.Quantized;

    if (mNoLeaf)
    {
        if (mQuantized)
            mTree = xr_new<AABBQuantizedNoLeafTree>();
        else
            mTree = xr_new<AABBNoLeafTree>();
    }
    else
    {
        if (mQuantized)
            mTree = xr_new<AABBQuantizedTree>();
        else
            mTree = xr_new<AABBCollisionTree>();
    }

    // 3-2) Create optimized tree
    if (!mTree->Build(mSource))
        return false;

    // 3-3) Delete generic tree if needed
    if (!create.KeepOriginal)
    {
        mSource->destroy(&TB);
        xr_delete(mSource);
    }

#ifdef __MESHMERIZER_H__
    // 4) Convex hull
    if (create.CollisionHull)
    {
        // Create hull
        mHull = xr_new<CollisionHull>();
        CHECKALLOC(mHull);

        CONVEXHULLCREATE CHC;
        CHC.NbVerts = create.NbVerts;
        CHC.Vertices = create.Verts;
        CHC.UnifyNormals = true;
        CHC.ReduceVertices = true;
        CHC.WordFaces = false;
        mHull->Compute(CHC);
    }
#endif // __MESHMERIZER_H__
    return true;
}

// bool OPCODE_Model::Load(IReader* stream, bool skipCrc32Check /*= false*/, bool readCrc32 /*= true*/)
// {
//     mNoLeaf = stream->r_u32();
//     mQuantized = stream->r_u32();
//
//     const u32 nodesNum = stream->r_u32();
//
//     if (mNoLeaf && !mQuantized)
//     {
//         const size_t size = static_cast<size_t>(nodesNum) * sizeof(AABBNoLeafNode);
//         if (size > stream->elapsed())
//             return false;
//
//         if (readCrc32)
//         {
//             const auto crc = stream->r_u32();
//             auto actualCrc = skipCrc32Check ? crc : crc32(stream->pointer(), size);
//             if (crc != actualCrc)
//                 return false;
//         }
//
//         mTree = xr_new<AABBNoLeafTree>();
//         auto* ptr = xr_alloc<AABBNoLeafNode>(nodesNum);
//         CopyMemory(ptr, stream->pointer(), size);
//         for (u32 i = 0; i < nodesNum; ++i)
//         {
//             const auto* rootPtr = &ptr[0];
//             if (!ptr[i].HasLeaf())
//                 ptr[i].mData  += (uintptr_t)rootPtr;
//             if (!ptr[i].HasLeaf2())
//                 ptr[i].mData2 += (uintptr_t)rootPtr;
//         }
//         mTree->SetData(ptr, nodesNum);
//         return true;
//     }
//     else
//     {
//         return false; // Not used by engine so not supported
//     }
// }
// 2.11.18-20
// Validate before restoring any pointer. The complete no-leaf tree has N-1 internal nodes.
static bool ValidNoLeafTree(const AABBNoLeafNode* nodes, u32 count, u32 triangles)
{
    std::vector<unsigned char> seenNodes(count, 0), seenTriangles(triangles, 0);
    std::vector<u32> pending{0};
    size_t visitedNodes = 0, visitedTriangles = 0;
    const size_t bytes = size_t(count) * sizeof(AABBNoLeafNode);
    while (!pending.empty())
    {
        const u32 index = pending.back();
        pending.pop_back();
        if (seenNodes[index]) return false;
        seenNodes[index] = 1;
        ++visitedNodes;
        const auto& node = nodes[index];
        // Bit-level finite check remains meaningful with /fp:fast.
        const auto finite = [](float v)
        {
            u32 bits;
            std::memcpy(&bits, &v, sizeof(bits));
            return (bits & 0x7f800000u) != 0x7f800000u;
        };
        const auto& c = node.mAABB.mCenter;
        const auto& e = node.mAABB.mExtents;
        if (!finite(c.x) || !finite(c.y) || !finite(c.z) ||
            !finite(e.x) || !finite(e.y) || !finite(e.z) ||
            e.x < 0.f || e.y < 0.f || e.z < 0.f)
            return false;
        for (uintptr_t data : {node.mData, node.mData2})
        {
            if (data & 1)
            {
                const uintptr_t triangle = data >> 1;
                if (triangle >= triangles || seenTriangles[triangle]) return false;
                seenTriangles[triangle] = 1;
                ++visitedTriangles;
            }
            else
            {
                if (data >= bytes || data % sizeof(AABBNoLeafNode) != 0)
                    return false;
                pending.push_back(static_cast<u32>(data / sizeof(AABBNoLeafNode)));
            }
        }
    }
    return visitedNodes == count && visitedTriangles == triangles;
}

bool OPCODE_Model::Load(IReader* stream, bool skipCrc32Check, bool readCrc32, u32 expectedTriangles)
{
    if (!stream || stream->elapsed() < static_cast<intptr_t>(3 * sizeof(u32)))
        return false;
    const u32 noLeaf = stream->r_u32();
    const u32 quantized = stream->r_u32();
    const u32 nodesNum = stream->r_u32();
    if (noLeaf != 1 || quantized != 0 || !nodesNum ||
        nodesNum == (std::numeric_limits<u32>::max)())
        return false;
    const u32 triangles = nodesNum + 1;
    if (expectedTriangles && expectedTriangles != triangles)
        return false;
    if (size_t(nodesNum) > (std::numeric_limits<size_t>::max)() / sizeof(AABBNoLeafNode))
        return false;
    const size_t size = size_t(nodesNum) * sizeof(AABBNoLeafNode);
    if (size > (std::numeric_limits<u32>::max)())
        return false;
    const size_t crcSize = readCrc32 ? sizeof(u32) : 0;
    const auto remaining = stream->elapsed();
    if (remaining < 0 || size_t(remaining) < crcSize || size > size_t(remaining) - crcSize)
        return false;
    if (readCrc32)
    {
        const u32 expected = stream->r_u32();
        if (!skipCrc32Check && expected != crc32(stream->pointer(), static_cast<u32>(size)))
            return false;
    }
    auto* ptr = xr_alloc<AABBNoLeafNode>(nodesNum);
    if (!ptr) return false;
    CopyMemory(ptr, stream->pointer(), size);
    if (!ValidNoLeafTree(ptr, nodesNum, triangles))
    {
        xr_free(ptr);
        return false;
    }
    for (u32 i = 0; i < nodesNum; ++i)
    {
        if (!ptr[i].HasLeaf()) ptr[i].mData += reinterpret_cast<uintptr_t>(ptr);
        if (!ptr[i].HasLeaf2()) ptr[i].mData2 += reinterpret_cast<uintptr_t>(ptr);
    }
    auto* newTree = xr_new<AABBNoLeafTree>();
    newTree->SetData(ptr, nodesNum);
    xr_delete(mTree);
    xr_delete(mSource);
    mTree = newTree;
    mNoLeaf = true;
    mQuantized = false;
    stream->advance(size);
    return true;
}

void OPCODE_Model::Save(IWriter* stream) const
{
    stream->w_u32(mNoLeaf);
    stream->w_u32(mQuantized);

    const u32 nodesNum = mTree->GetNbNodes();
    stream->w_u32(nodesNum);

    void* pData = nullptr;
    if (mNoLeaf && !mQuantized)
    {
        const size_t size = static_cast<size_t>(nodesNum) * sizeof(AABBNoLeafNode);
        R_ASSERT(size == mTree->GetUsedBytes());

        auto* ptr = xr_alloc<AABBNoLeafNode>(nodesNum);
        CopyMemory(ptr, mTree->GetData(), size);
        pData = ptr;
        for (u32 i = 0; i < nodesNum; ++i, ++ptr)
        {
            const auto* rootPtr = mTree->GetData();
            if (!ptr->HasLeaf())
                ptr->mData  -= (uintptr_t)rootPtr;
            if (!ptr->HasLeaf2())
                ptr->mData2 -= (uintptr_t)rootPtr;
        }

        const auto crc = crc32(pData, size);
        stream->w_u32(crc);
    }
    else
    {
        NODEFAULT; // Not used by engine so not supported
    }
    stream->w(pData, mTree->GetUsedBytes());
    xr_free(pData);
}
