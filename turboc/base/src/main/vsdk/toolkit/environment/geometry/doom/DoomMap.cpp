#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"

#include "java/lang/Double.h"

DoomMap::DoomMap()
    : name(), skyBackground(), vertices(), sectors(), lineSides(), lines(), lineSegments(), leaves(), nodes(),
      lineBlockGrid(), sectorReachRejectionTable()
{
}

DoomMap::DoomMap(const String &inName, const DoomSkyBackground &inSkyBackground,
                 const ArrayList<Vector2Di> &inVertices, const ArrayList<DoomSector> &inSectors,
                 const ArrayList<DoomLineSide> &inLineSides, const ArrayList<DoomLine> &inLines,
                 const ArrayList<DoomBspLineSegment> &inLineSegments,
                 const ArrayList<DoomBspLeaf> &inLeaves, const ArrayList<DoomBspNode> &inNodes,
                 const DoomLineBlockGrid &inLineBlockGrid,
                 const DoomSectorReachRejectionTable &inSectorReachRejectionTable)
    : name(inName), skyBackground(inSkyBackground), vertices(inVertices), sectors(inSectors), lineSides(inLineSides),
      lines(inLines), lineSegments(inLineSegments), leaves(inLeaves), nodes(inNodes), lineBlockGrid(inLineBlockGrid),
      sectorReachRejectionTable(inSectorReachRejectionTable)
{
}

Bounds2Di DoomMap::calculateVertexBounds() const
{
    long i;
    long minimumX;
    long minimumY;
    long maximumX;
    long maximumY;

    if (vertices.size() == 0)
    {
        return Bounds2Di();
    }
    minimumX = vertices.get(0).x();
    minimumY = vertices.get(0).y();
    maximumX = minimumX;
    maximumY = minimumY;
    for (i = 1; i < ((long)(vertices.size())); i++)
    {
        const Vector2Di &vertex = vertices.get(i);
        minimumX = vertex.x() < minimumX ? vertex.x() : minimumX;
        minimumY = vertex.y() < minimumY ? vertex.y() : minimumY;
        maximumX = vertex.x() > maximumX ? vertex.x() : maximumX;
        maximumY = vertex.y() > maximumY ? vertex.y() : maximumY;
    }
    return Bounds2Di(Vector2Di(minimumX, minimumY), Vector2Di(maximumX, maximumY));
}

long DoomMap::getLineSector(long line, long side) const
{
    const DoomLine &l = lines.get(line);
    return l.hasSide(side) ? lineSides.get(l.getSide(side)).getSector() : (long)NO_SECTOR;
}

long DoomMap::getLineSegmentFrontSector(long lineSegment) const
{
    const DoomBspLineSegment &s = lineSegments.get(lineSegment);
    return getLineSector(s.getLine(), s.getSide());
}

long DoomMap::getLineSegmentBackSector(long lineSegment) const
{
    const DoomBspLineSegment &s = lineSegments.get(lineSegment);
    return getLineSector(s.getLine(), s.getSide() ^ 1);
}

long DoomMap::getLeafSector(long leaf) const
{
    return getLineSegmentFrontSector(leaves.get(leaf).getFirstLineSegment());
}

long DoomMap::getLineSegmentLeaf(long lineSegment) const
{
    long i;

    for (i = 0; i < ((long)(leaves.size())); i++)
    {
        const DoomBspLeaf &leaf = leaves.get(i);
        if (lineSegment >= leaf.getFirstLineSegment() &&
            lineSegment < leaf.getFirstLineSegment() + leaf.getLineSegmentCount())
        {
            return i;
        }
    }
    return -1;
}

long DoomMap::findLineSegment(long line, long side, double x, double y) const
{
    long i;
    const DoomLine &l = lines.get(line);
    const Vector2Di &start = vertices.get(l.getStartVertex());
    const double alongX = (double)(vertices.get(l.getEndVertex()).x() - start.x());
    const double alongY = (double)(vertices.get(l.getEndVertex()).y() - start.y());
    const double point = (x - start.x()) * alongX + (y - start.y()) * alongY;
    long found = -1;
    double nearest = Double::MAX_VALUE;

    for (i = 0; i < ((long)(lineSegments.size())); i++)
    {
        const DoomBspLineSegment &s = lineSegments.get(i);
        if (s.getLine() != line || s.getSide() != side)
        {
            continue;
        }
        const Vector2Di &a = vertices.get(s.getStartVertex());
        const Vector2Di &b = vertices.get(s.getEndVertex());
        const double first = ((double)(a.x() - start.x())) * alongX + ((double)(a.y() - start.y())) * alongY;
        const double second = ((double)(b.x() - start.x())) * alongX + ((double)(b.y() - start.y())) * alongY;
        const double low = first < second ? first : second;
        const double high = first > second ? first : second;
        const double distance = point < low ? low - point : (point > high ? point - high : 0.0);
        if (distance < nearest)
        {
            nearest = distance;
            found = i;
        }
    }
    return found;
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
