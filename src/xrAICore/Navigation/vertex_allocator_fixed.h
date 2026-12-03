////////////////////////////////////////////////////////////////////////////
//  Module      : vertex_allocator_fixed.h
//  Created     : 21.03.2002
//  Modified    : 27.02.2004
//  Author      : Dmitriy Iassenev
//  Description : Fixed vertex allocator
////////////////////////////////////////////////////////////////////////////

#pragma once
#include <memory>
#include "xrCommon/xr_vector.h"


template <u32 ReserveSize>
struct CVertexAllocatorFixed
{
    template <typename TCompoundVertex>
    struct VertexData
    {
    };

    template <typename TCompoundVertex>
    class CDataStorage
    {
    public:
        using Index = typename TCompoundVertex::Index;
        using VertexContainer = xr_vector<TCompoundVertex>;

    protected:
        u32 m_vertex_count;
        VertexContainer m_vertices;

    public:
        inline CDataStorage();
        inline virtual ~CDataStorage();
        inline void init();
        inline u32 get_visited_node_count() const;
        inline TCompoundVertex& create_vertex();
    };
};

template <u32 BlockSize>
struct CVertexAllocatorGrowing
{
    static_assert(BlockSize > 0);

    template <typename TCompoundVertex>
    struct VertexData
    {
    };

    template <typename TCompoundVertex>
    class CDataStorage
    {
    public:
        using Index = typename TCompoundVertex::Index;
        using VertexContainer = xr_vector<TCompoundVertex>;

    protected:
        u32 m_vertex_count = 0;

        xr_vector<std::unique_ptr<VertexContainer>> m_blocks;

    public:
        CDataStorage() = default;
        virtual ~CDataStorage() = default;

        void init()
        {
            m_vertex_count = 0;
        }

        u32 get_visited_node_count() const
        {
            return m_vertex_count;
        }

        TCompoundVertex& create_vertex()
        {
            const u32 block = m_vertex_count / BlockSize;
            const u32 offset = m_vertex_count % BlockSize;

            if (block >= m_blocks.size())
            {
                m_blocks.emplace_back(
                    std::make_unique<VertexContainer>(BlockSize));
            }

            auto& vertex = (*m_blocks[block])[offset];

            ++m_vertex_count;

            return vertex;
        }
    };
};

#include "vertex_allocator_fixed_inline.h"
