#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"

DoomMap::DoomMap()
    : name(), skyBackground(), vertices(), sectors(), lineSides(), lines(), lineSegments(), leaves(), nodes(),
      lineBlockGrid(), sectorSightTable()
{
}

DoomMap::DoomMap(const String &inName, const DoomSkyBackground &inSkyBackground,
                 const ArrayList<Vector2Di> &inVertices, const ArrayList<DoomSector> &inSectors,
                 const ArrayList<DoomLineSide> &inLineSides, const ArrayList<DoomLine> &inLines,
                 const ArrayList<DoomBspLineSegment> &inLineSegments,
                 const ArrayList<DoomBspLeaf> &inLeaves, const ArrayList<DoomBspNode> &inNodes,
                 const DoomLineBlockGrid &inLineBlockGrid, const DoomSectorSightTable &inSectorSightTable)
    : name(inName), skyBackground(inSkyBackground), vertices(inVertices), sectors(inSectors), lineSides(inLineSides),
      lines(inLines), lineSegments(inLineSegments), leaves(inLeaves), nodes(inNodes), lineBlockGrid(inLineBlockGrid),
      sectorSightTable(inSectorSightTable)
{
}

long DoomMap::getLineSegmentFrontSector(long lineSegment) const
{
    const DoomBspLineSegment &s = lineSegments.get(lineSegment);
    const long side = lines.get(s.getLine()).getSide(s.getSide());
    return side == DoomLine::NO_SIDE ? NO_SECTOR : lineSides.get(side).getSector();
}

long DoomMap::getLineSegmentBackSector(long lineSegment) const
{
    const DoomBspLineSegment &s = lineSegments.get(lineSegment);
    const long side = lines.get(s.getLine()).getSide(s.getSide() ^ 1);
    return side == DoomLine::NO_SIDE ? NO_SECTOR : lineSides.get(side).getSector();
}

long DoomMap::getLeafSector(long leaf) const
{
    return getLineSegmentFrontSector(leaves.get(leaf).getFirstLineSegment());
}

long DoomMap::leafAt(const Vector2Di &point) const
{
    // A map with a single leaf has no nodes
    if (nodes.size() == 0)
    {
        return 0;
    }
    long child = ((long)(nodes.size() - 1));
    while (!DoomBspNode::isLeaf(child))
    {
        const DoomBspNode &node = nodes.get(child);
        const Vector2Di relative = point.subtract(node.getPartitionOrigin());
        const Vector2Di &direction = node.getPartitionDirection();
        // The sign of the cross product of the direction and the relative point
        // C++ port note: the cross product of the long long of the cpp
        // port, in double precision (exact: the products of the
        // coordinates of the map, of 16 bits, are far below 2^53)
        const double cross = ((double)(direction.x())) * relative.y() -
                             ((double)(direction.y())) * relative.x();
        child = node.getChild(cross < 0 ? 0 : 1);
    }
    return DoomBspNode::indexOf(child);
}
