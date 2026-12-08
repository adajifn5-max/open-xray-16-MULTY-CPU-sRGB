////////////////////////////////////////////////////////////////////////////
//	Module 		: cover_navigation.cpp
//	Created 	: 24.03.2004
//  Modified 	: 24.03.2004
//	Author		: Dmitriy Iassenev
//	Description : Static navigation cover classification
////////////////////////////////////////////////////////////////////////////

#include "pch_a.hpp"
#include "cover_navigation.h"

namespace CoverNavigation
{
constexpr u32 MIN_COVER_VALUE = 16;

bool IsEdgeVertex(const CLevelGraph& graph, u32 index)
{
    CLevelGraph::CLevelVertex* v = graph.vertex(index);
    return ((!graph.valid_vertex_id(v->link(0)) && (v->high_cover(0) < MIN_COVER_VALUE)) ||
        (!graph.valid_vertex_id(v->link(1)) && (v->high_cover(1) < MIN_COVER_VALUE)) ||
        (!graph.valid_vertex_id(v->link(2)) && (v->high_cover(2) < MIN_COVER_VALUE)) ||
        (!graph.valid_vertex_id(v->link(3)) && (v->high_cover(3) < MIN_COVER_VALUE)) ||
        (!graph.valid_vertex_id(v->link(0)) && (v->low_cover(0) < MIN_COVER_VALUE)) ||
        (!graph.valid_vertex_id(v->link(1)) && (v->low_cover(1) < MIN_COVER_VALUE)) ||
        (!graph.valid_vertex_id(v->link(2)) && (v->low_cover(2) < MIN_COVER_VALUE)) ||
        (!graph.valid_vertex_id(v->link(3)) && (v->low_cover(3) < MIN_COVER_VALUE)));
}

static bool Cover(const CLevelGraph& graph, const xr_vector<bool>& candidates,
    const CLevelGraph::CLevelVertex* v, u32 index0, u32 index1)
{
    return (graph.valid_vertex_id(v->link(index0)) &&
        graph.valid_vertex_id(graph.vertex(v->link(index0))->link(index1)) &&
        candidates[graph.vertex(v->link(index0))->link(index1)]);
}

static bool CriticalPoint(const CLevelGraph& graph, const xr_vector<bool>& candidates,
    const CLevelGraph::CLevelVertex* v, u32 index, u32 index0, u32 index1)
{
    return (!graph.valid_vertex_id(v->link(index)) &&
        (!graph.valid_vertex_id(v->link(index0)) || !graph.valid_vertex_id(v->link(index1)) ||
            Cover(graph, candidates, v, index0, index) || Cover(graph, candidates, v, index1, index)));
}

bool IsCriticalCover(const CLevelGraph& graph, const xr_vector<bool>& candidates, u32 index)
{
    CLevelGraph::CLevelVertex* v = graph.vertex(index);
    return (CriticalPoint(graph, candidates, v, 0, 1, 3) || CriticalPoint(graph, candidates, v, 2, 1, 3) || CriticalPoint(graph, candidates, v, 1, 0, 2) ||
        CriticalPoint(graph, candidates, v, 3, 0, 2));
}

bool ThreatOnTheWay(const Fvector& start_position, const Fvector& enemy_position, const Fvector& cover_position)
{
    Fvector const start_to_cover = Fvector().sub(cover_position, start_position);
    float const start_to_cover_magnitude = start_to_cover.magnitude();
    if (start_to_cover_magnitude < EPS_L)
        return (false);

    Fvector const start_to_threat = Fvector().sub(enemy_position, start_position);
    Fvector const start_to_cover_direction = Fvector(start_to_cover).normalize();
    float const projection = start_to_cover_direction.dotproduct(start_to_threat);
    float const start_to_threat_magnitude = start_to_threat.magnitude();
    float const cos_alpha = projection / start_to_threat_magnitude;
    float const angle = acosf(cos_alpha);
    //if (angle >= PI_DIV_6)
    if (angle >= PI / 12.f)
        return (false);

    if (projection > start_to_cover_magnitude * 0.9f)
        return (false);

    return (true);
}
}
