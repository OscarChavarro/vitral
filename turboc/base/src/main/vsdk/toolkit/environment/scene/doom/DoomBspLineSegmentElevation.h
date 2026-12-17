#ifndef __DOOM_BSP_LINE_SEGMENT_ELEV__
#define __DOOM_BSP_LINE_SEGMENT_ELEV__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/scene/doom/DoomLineSideElevation.h"

class DoomMap;
class DoomMapMedia;

/**
The elevation of a line segment of the BSP of a map of the Doom engine (DoomBspLineSegment): the wall of the side of
its line that it runs along, seen from the front (DoomLineSideElevation), and the part of it that the line segment has,
its span, from its start to its end, in map units from the start of the side. The other line segments of the same side
cut the wall where the partition lines of the BSP cut the line; those cuts are kept too.

The span is where the vertices of the line segment are, projected on the line: the WAD rounds the vertices where the BSP
cuts a line, so the offset of the record, which places the textures, may differ from it by a map unit.

C++ port of Java's `vsdk.toolkit.environment.scene.doom.DoomBspLineSegmentElevation`.
*/
class DoomBspLineSegmentElevation {
  private:
    /// Two positions nearer than this are the same one, in map units
    static const double SAME_PLACE;

    long lineSegment;
    long offset;
    DoomLineSideElevation side;
    double spanStart;
    double spanEnd;
    ArrayList<double> cuts;

    /**
    The distance from the start of a side of a line to a vertex projected on it, inside the side
    */
    static double positionOf(const DoomMap &map, long line, long sideOfLine, long vertex);

    /**
    Keeps a position strictly inside the side, once
    */
    void addCut(double position);

  public:
    /**
    @param inLineSegment the index of the line segment in DoomMap::getLineSegments()
    */
    DoomBspLineSegmentElevation(const DoomMap &map, const DoomMapMedia &media, long inLineSegment);

    /**
    The index of the line segment in DoomMap::getLineSegments()
    */
    long getLineSegment() const;

    /**
    The offset of the record of the line segment: its distance from the start of the side, in map units
    */
    long getOffset() const;

    /**
    The wall of the whole side of the line that the line segment runs along
    */
    const DoomLineSideElevation &getSide() const;

    double getSpanStart() const;
    double getSpanEnd() const;
    double getSpanLength() const;

    /**
    Where the line segments of the side start and end inside it, from its start, in map units, in increasing order
    */
    const ArrayList<double> &getCuts() const;
};

#endif
