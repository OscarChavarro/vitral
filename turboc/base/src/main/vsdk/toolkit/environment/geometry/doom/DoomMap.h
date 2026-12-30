#ifndef __DOOM_MAP__
#define __DOOM_MAP__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Bounds2Di.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomLineBlockGrid.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspNode.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomLine.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomSectorReachRejectionTable.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomSector.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspLineSegment.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomLineSide.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomSkyBackground.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeaf.h"

/**
The 3D world of a map of the Doom engine, as its lumps describe it: walls,
floors, ceilings and sky, and the structures over them (sectors, BSP, grid
of blocks of lines, table of sight between sectors). Things are not part of
it.

Elements refer to each other by their index in the lists of the map. Values
are those of the WAD: map units, 16 bit binary angles, names of textures
and flats.
*/
class DoomMap
{
  private:
    String name;
    DoomSkyBackground skyBackground;
    ArrayList<Vector2Di> vertices;
    ArrayList<DoomSector> sectors;
    ArrayList<DoomLineSide> lineSides;
    ArrayList<DoomLine> lines;
    ArrayList<DoomBspLineSegment> lineSegments;
    ArrayList<DoomBspLeaf> leaves;
    ArrayList<DoomBspNode> nodes;
    DoomLineBlockGrid lineBlockGrid;
    DoomSectorReachRejectionTable sectorReachRejectionTable;

  public:
    // The index of no sector
    enum { NO_SECTOR = -1 };

    /**
    C++ port note: an empty map, for the readers that return their map in
    a parameter (DoomMapPersistence::importMap), as Turbo C++ 3.0 has no
    exceptions
    */
    DoomMap();

    DoomMap(const String &inName, const DoomSkyBackground &inSkyBackground,
            const ArrayList<Vector2Di> &inVertices, const ArrayList<DoomSector> &inSectors,
            const ArrayList<DoomLineSide> &inLineSides, const ArrayList<DoomLine> &inLines,
            const ArrayList<DoomBspLineSegment> &inLineSegments, const ArrayList<DoomBspLeaf> &inLeaves,
            const ArrayList<DoomBspNode> &inNodes, const DoomLineBlockGrid &inLineBlockGrid,
            const DoomSectorReachRejectionTable &inSectorReachRejectionTable);

    const String &getName() const;
    const DoomSkyBackground &getSkyBackground() const;
    const ArrayList<Vector2Di> &getVertices() const;
    const ArrayList<DoomSector> &getSectors() const;
    const ArrayList<DoomLineSide> &getLineSides() const;
    const ArrayList<DoomLine> &getLines() const;
    const ArrayList<DoomBspLineSegment> &getLineSegments() const;
    const ArrayList<DoomBspLeaf> &getLeaves() const;
    const ArrayList<DoomBspNode> &getNodes() const;
    const DoomLineBlockGrid &getLineBlockGrid() const;
    const DoomSectorReachRejectionTable &getSectorReachRejectionTable() const;

    /**
    The smallest box that holds all the vertices of the map, or an empty box at the origin for a map without vertices
    */
    Bounds2Di calculateVertexBounds() const;

    /**
    The sector of the front side (0) or of the back side (1) of a line, or NO_SECTOR when it has not that side
    */
    long getLineSector(long line, long side) const;
    /**
    The sector in front of a line segment: the one of the side of its line that it runs along
    */
    long getLineSegmentFrontSector(long lineSegment) const;
    /**
    The sector behind a line segment, or NO_SECTOR when its line has no side there
    */
    long getLineSegmentBackSector(long lineSegment) const;
    /**
    The sector of a leaf: the front sector of its first line segment
    */
    long getLeafSector(long leaf) const;
    /**
    The leaf whose line segments have a line segment, or -1 when no leaf has it
    */
    long getLineSegmentLeaf(long lineSegment) const;
    /**
    The line segment of a side of a line at a point of the plan: of the line segments that run along that side, the one
    whose ends hold the projection of the point on the line, or the nearest one to it, since the BSP rounds the vertices
    where it cuts a line
    @param line the index of the line in getLines()
    @param side the front side (0) or the back side (1) of the line
    @return the index of the line segment in getLineSegments(), or -1 when the side has none
    */
    long findLineSegment(long line, long side, double x, double y) const;
    /**
    The leaf that holds a point, found by walking the BSP from its root.
    A point on a partition line goes to the left child.
    */
    long leafAt(const Vector2Di &point) const;
};

/**
The name of the marker lump of the map, such as E1M1 or MAP01
*/
inline const String &DoomMap::getName() const
{
    return name;
}

inline const DoomSkyBackground &DoomMap::getSkyBackground() const
{
    return skyBackground;
}

inline const ArrayList<Vector2Di> &DoomMap::getVertices() const
{
    return vertices;
}

inline const ArrayList<DoomSector> &DoomMap::getSectors() const
{
    return sectors;
}

inline const ArrayList<DoomLineSide> &DoomMap::getLineSides() const
{
    return lineSides;
}

inline const ArrayList<DoomLine> &DoomMap::getLines() const
{
    return lines;
}

inline const ArrayList<DoomBspLineSegment> &DoomMap::getLineSegments() const
{
    return lineSegments;
}

inline const ArrayList<DoomBspLeaf> &DoomMap::getLeaves() const
{
    return leaves;
}

inline const ArrayList<DoomBspNode> &DoomMap::getNodes() const
{
    return nodes;
}

inline const DoomLineBlockGrid &DoomMap::getLineBlockGrid() const
{
    return lineBlockGrid;
}

inline const DoomSectorReachRejectionTable &DoomMap::getSectorReachRejectionTable() const
{
    return sectorReachRejectionTable;
}

#endif
