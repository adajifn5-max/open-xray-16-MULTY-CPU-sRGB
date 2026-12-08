////////////////////////////////////////////////////////////////////////////
//	Module 		: restriction_navigation.cpp
//	Created 	: 17.08.2004
//  Modified 	: 27.08.2004
//	Author		: Dmitriy Iassenev
//	Description : Navigation algorithms for space restrictions
////////////////////////////////////////////////////////////////////////////

#include "pch_a.hpp"
#include "restriction_navigation.h"

namespace RestrictionNavigation
{
void SortBorder(const CLevelGraph& graph, xr_vector<u32>& border)
{
    std::sort(border.begin(), border.end());
    border.erase(std::unique(border.begin(), border.end()), border.end());
    std::sort(border.begin(), border.end(), [&graph](u32 v0, u32 v1)
    {
        return graph.vertex(v0)->position().xz() < graph.vertex(v1)->position().xz();
    });
}

NearestVertex ScanNearestVertex(const CLevelGraph& graph, const xr_vector<u32>& vertices,
    const Fvector& position, size_t first, size_t last)
{
    NearestVertex nearest;
    for (size_t i = first; i < last; ++i)
    {
        const u32 vertex = vertices[i];
        VERIFY2(graph.valid_vertex_id(vertex), make_string("%d", vertex));
        const float distance = graph.vertex_position(vertex).distance_to_sqr(position);
        if (distance < nearest.distance)
            nearest = {distance, vertex};
    }
    return nearest;
}
}
