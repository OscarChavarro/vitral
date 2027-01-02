package interiors.acoustics;

import java.util.Map;

/**
What a divided space has.

@param cells how many there are of each kind
@param depth the nodes from the root to the farthest leaf
*/
public record BspExport(int polygons, int planes, int nodes, int leaves, Map<CellKind, Integer> cells, int depth)
{
}
