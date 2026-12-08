#pragma once

#include "xrAICore/Navigation/level_graph.h"

namespace CoverNavigation
{
XRAICORE_API bool IsEdgeVertex(const CLevelGraph& graph, u32 index);
XRAICORE_API bool IsCriticalCover(const CLevelGraph& graph, const xr_vector<bool>& candidates, u32 index);
XRAICORE_API bool ThreatOnTheWay(const Fvector& start_position, const Fvector& enemy_position, const Fvector& cover_position);
}
