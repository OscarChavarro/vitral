#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"

#include "java/lang/Math.h"

// Definitions of the constants of the package (C++11 needs them when they are
// bound to a reference)
constexpr int DoomLineBlockGrid::HEADER_WORDS;
constexpr int DoomLineBlockGrid::BLOCK_SIZE;
constexpr int DoomLineBlockGrid::LIST_END;
constexpr int DoomBspNode::LEAF_FLAG;
constexpr int DoomMap::NO_SECTOR;

DoomMap::DoomMap(const java::String &inName, const DoomSkyBackground &inSkyBackground,
                 const java::ArrayList<Vector2Di> &inVertices, const java::ArrayList<DoomSector> &inSectors,
                 const java::ArrayList<DoomLineSide> &inLineSides, const java::ArrayList<DoomLine> &inLines,
                 const java::ArrayList<DoomBspLineSegment> &inLineSegments,
                 const java::ArrayList<DoomBspLeaf> &inLeaves, const java::ArrayList<DoomBspNode> &inNodes,
                 const DoomLineBlockGrid &inLineBlockGrid, const DoomSectorSightTable &inSectorSightTable)
    : name(inName), skyBackground(inSkyBackground), vertices(inVertices), sectors(inSectors), lineSides(inLineSides),
      lines(inLines), lineSegments(inLineSegments), leaves(inLeaves), nodes(inNodes), lineBlockGrid(inLineBlockGrid),
      sectorSightTable(inSectorSightTable)
{
}

Bounds2Di DoomMap::calculateVertexBounds() const
{
    if (vertices.isEmpty())
    {
        return Bounds2Di();
    }
    int minimumX = vertices.get(0).x();
    int minimumY = vertices.get(0).y();
    int maximumX = minimumX;
    int maximumY = minimumY;
    for (int i = 1; i < static_cast<int>(vertices.size()); i++)
    {
        const Vector2Di &vertex = vertices.get(i);
        minimumX = java::Math::min(minimumX, vertex.x());
        minimumY = java::Math::min(minimumY, vertex.y());
        maximumX = java::Math::max(maximumX, vertex.x());
        maximumY = java::Math::max(maximumY, vertex.y());
    }
    return Bounds2Di(Vector2Di(minimumX, minimumY), Vector2Di(maximumX, maximumY));
}

int DoomMap::getLineSector(int line, int side) const
{
    const DoomLine &l = lines.get(line);
    return l.hasSide(side) ? lineSides.get(l.getSide(side)).getSector() : NO_SECTOR;
}

int DoomMap::getLineSegmentFrontSector(int lineSegment) const
{
    const DoomBspLineSegment &s = lineSegments.get(lineSegment);
    return getLineSector(s.getLine(), s.getSide());
}

int DoomMap::getLineSegmentBackSector(int lineSegment) const
{
    const DoomBspLineSegment &s = lineSegments.get(lineSegment);
    return getLineSector(s.getLine(), s.getSide() ^ 1);
}

int DoomMap::getLeafSector(int leaf) const
{
    return getLineSegmentFrontSector(leaves.get(leaf).getFirstLineSegment());
}

int DoomMap::leafAt(const Vector2Di &point) const
{
    // A map with a single leaf has no nodes
    if (nodes.size() == 0)
    {
        return 0;
    }
    int child = static_cast<int>(nodes.size() - 1);
    while (!DoomBspNode::isLeaf(child))
    {
        const DoomBspNode &node = nodes.get(child);
        const Vector2Di relative = point.subtract(node.getPartitionOrigin());
        const Vector2Di &direction = node.getPartitionDirection();
        // The sign of the cross product of the direction and the relative point
        const long long cross = static_cast<long long>(direction.x()) * relative.y() -
                                static_cast<long long>(direction.y()) * relative.x();
        child = node.getChild(cross < 0 ? 0 : 1);
    }
    return DoomBspNode::indexOf(child);
}
