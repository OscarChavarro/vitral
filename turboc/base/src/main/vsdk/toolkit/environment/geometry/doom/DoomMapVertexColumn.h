#ifndef __DOOM_MAP_VERTEX_COLUMN__
#define __DOOM_MAP_VERTEX_COLUMN__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.h"

class DoomMap;

/**
The vertices of the 3D model of a map of the Doom engine that come from one vertex of its VERTEXES lump. The map is
2.5D: a vertex is only a point (x, y) of the plan, and the walls that meet at it give it one 3D vertex for each
different height of a floor or a ceiling of the sectors around it, all with the same x and y. The column keeps those
heights, from the lowest to the highest one.

C++ port of Java's `vsdk.toolkit.environment.geometry.doom.DoomMapVertexColumn`.
C++ port note: the default one, which the lists need, is a vertex 0 at the origin with the height 0.
*/
class DoomMapVertexColumn {
  private:
    long index;
    Vector2Di position;
    ArrayList<long> heights;

    static void addHeights(const DoomMap &map, long sector, ArrayList<long> &heights);

  public:
    DoomMapVertexColumn();

    /**
    @param inIndex the index of the vertex in DoomMap::getVertices()
    @param inPosition where the vertex is in the plan, in map units
    @param inHeights the heights of its 3D vertices, at least one, in any order and maybe repeated
    */
    DoomMapVertexColumn(long inIndex, const Vector2Di &inPosition, const ArrayList<long> &inHeights);

    /**
    The columns of all the vertices of a map, in their order. A vertex that no line segment uses takes the floor and
    the ceiling of the sector where it is.
    */
    static ArrayList<DoomMapVertexColumn> columnsOf(const DoomMap &map);

    long getIndex() const;
    const Vector2Di &getPosition() const;

    /**
    The number of 3D vertices of the column
    */
    long getHeightCount() const;
    long getHeight(long i) const;
    long getLowest() const;
    long getHighest() const;
};

#endif
