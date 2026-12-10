////////////////////////////////////////////////////////////////////////////
//	Module 		: space_restriction_base.cpp
//	Created 	: 17.08.2004
//  Modified 	: 27.08.2004
//	Author		: Dmitriy Iassenev
//	Description : Space restriction base
////////////////////////////////////////////////////////////////////////////

// #include "StdAfx.h"
#include "StdAfx_g.h"
#include "space_restriction_base.h"
#include "xrGameAI/Core/ai_space.h"
#include "xrAICore/Navigation/Restrictions/restriction_navigation.h"

bool CSpaceRestrictionBase::inside(u32 level_vertex_id, bool partially_inside)
{
    constexpr auto DEFAULT_RADIUS = EPS_L;

    return (inside(level_vertex_id, partially_inside, DEFAULT_RADIUS));
}

bool CSpaceRestrictionBase::inside(u32 level_vertex_id, bool partially_inside, float radius)
{
    constexpr auto construct_position = [](u32 level_vertex_id, float x, float z) -> Fvector
    {
        return { x, ai().level_graph().vertex_plane_y(level_vertex_id, x, z), z };
    };

    const float offset = ai().level_graph().header().cell_size() * .5f - EPS_L;
    const auto& [x, y, z] = ai().level_graph().vertex_position(level_vertex_id);

    if (partially_inside)
    {
        return inside(Fsphere{ construct_position(level_vertex_id, x + offset, z + offset), radius })
            || inside(Fsphere{ construct_position(level_vertex_id, x + offset, z - offset), radius })
            || inside(Fsphere{ construct_position(level_vertex_id, x - offset, z + offset), radius })
            || inside(Fsphere{ construct_position(level_vertex_id, x - offset, z - offset), radius })
            || inside(Fsphere{ { x, y, z }, radius });
    }
    return inside(Fsphere{ construct_position(level_vertex_id, x + offset, z + offset), radius })
        && inside(Fsphere{ construct_position(level_vertex_id, x + offset, z - offset), radius })
        && inside(Fsphere{ construct_position(level_vertex_id, x - offset, z + offset), radius })
        && inside(Fsphere{ construct_position(level_vertex_id, x - offset, z - offset), radius })
        && inside(Fsphere{ { x, y, z }, radius });
}

void CSpaceRestrictionBase::process_borders()
{
    RestrictionNavigation::SortBorder(ai().level_graph(), m_border);
}
