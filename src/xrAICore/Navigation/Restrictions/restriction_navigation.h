#pragma once

#include "xrAICore/Navigation/level_graph.h"

namespace RestrictionNavigation
{
struct NearestVertex
{
    float distance = flt_max;
    u32 vertex = u32(-1);
};

XRAICORE_API void SortBorder(const CLevelGraph& graph, xr_vector<u32>& border);
XRAICORE_API NearestVertex ScanNearestVertex(const CLevelGraph& graph, const xr_vector<u32>& vertices,
    const Fvector& position, size_t first, size_t last);
}
