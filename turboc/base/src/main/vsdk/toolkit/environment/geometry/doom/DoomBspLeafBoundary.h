#ifndef __DOOM_BSP_LEAF_BOUNDARY__
#define __DOOM_BSP_LEAF_BOUNDARY__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"

class DoomBspTree;
class DoomMap;
class Vector2Di;

/**
The boundary of a leaf of the BSP of a map (DoomBspLeaf, a sub sector): the
edges of its convex polygon (DoomBspLeafPolygons), counterclockwise seen from
above, each one a wall or an opening.

A wall is an edge on the line of one of the line segments of the leaf. An
opening is an edge where the leaf touches another leaf without a wall, which
the SSECTORS and SEGS lumps do not store: it comes from a cut of the BSP, and
lies on the partition line of a node above the leaf. Each opening names the
nearest of those nodes, or none (DoomBspTree::NO_NODE) for an edge of the box
of the vertices of the map that no node cut. An edge on the line of a line
segment is a wall also when it lies on a partition line, as the node builders
take the lines of the segs as partition lines.

C++ port of Java's `vsdk.toolkit.environment.geometry.doom.DoomBspLeafBoundary`.
C++ port note: the arrays of the edges are lists, so that a boundary is a
value that a list holds.
*/
class DoomBspLeafBoundary
{
  public:
    /// What getEdgeLineSegment gives for an opening
    enum { NO_LINE_SEGMENT = -1 };
    /// Distance, in map units, under which a corner is on a line: the corners of the polygons are rounded
    static const double ON_LINE;

  private:
    long leaf;
    ArrayList<Vector2Dd> corners;
    ArrayList<long> lineSegments;
    ArrayList<long> partitionNodes;

    long findLineSegment(const DoomMap &map, const Vector2Dd &start, const Vector2Dd &end) const;
    long findPartitionNode(const DoomBspTree &tree, const Vector2Dd &start, const Vector2Dd &end) const;
    static BOOLEAN isOnLine(const Vector2Dd &point, const Vector2Di &origin, const Vector2Di &direction);

  public:
    // Only used by ArrayList
    DoomBspLeafBoundary();

    /**
    @param map the map of the leaf
    @param tree the nodes of the map as a tree
    @param polygon the polygon of the leaf (DoomBspLeafPolygons::getPolygon), empty for a leaf without area
    @param inLeaf the index of the leaf in DoomMap::getLeaves()
    */
    DoomBspLeafBoundary(const DoomMap &map, const DoomBspTree &tree, const ArrayList<Vector2Dd> &polygon,
                        long inLeaf);

    long getLeaf() const;
    long getEdgeCount() const;
    const Vector2Dd &getEdgeStart(long edge) const;
    const Vector2Dd &getEdgeEnd(long edge) const;
    BOOLEAN isWall(long edge) const;

    /**
    The line segment on whose line a wall lies, an index in DoomMap::getLineSegments(), or NO_LINE_SEGMENT for an
    opening
    */
    long getEdgeLineSegment(long edge) const;

    /**
    The nearest node above the leaf on whose partition line an opening lies, or DoomBspTree::NO_NODE for a wall or an
    edge of the box of the map
    */
    long getEdgePartitionNode(long edge) const;

    /**
    The mean of the corners of the polygon, which is inside it, or the origin for a leaf without area
    */
    Vector2Dd getCenter() const;
};

inline long DoomBspLeafBoundary::getLeaf() const
{
    return leaf;
}

inline long DoomBspLeafBoundary::getEdgeCount() const
{
    return corners.size();
}

inline const Vector2Dd &DoomBspLeafBoundary::getEdgeStart(long edge) const
{
    return corners.get(edge);
}

inline const Vector2Dd &DoomBspLeafBoundary::getEdgeEnd(long edge) const
{
    return corners.get((edge + 1) % corners.size());
}

inline BOOLEAN DoomBspLeafBoundary::isWall(long edge) const
{
    return lineSegments.get(edge) != NO_LINE_SEGMENT;
}

inline long DoomBspLeafBoundary::getEdgeLineSegment(long edge) const
{
    return lineSegments.get(edge);
}

inline long DoomBspLeafBoundary::getEdgePartitionNode(long edge) const
{
    return partitionNodes.get(edge);
}

#endif
