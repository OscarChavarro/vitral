#ifndef __VSDK_DOOM_MAP_SURFACES__
#define __VSDK_DOOM_MAP_SURFACES__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/numericalAnalysis/fixedPointArithmetic/FixedPointDefs.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/scene/doom/DoomSurface.h"

class DoomMapMedia;
class DoomMapDynamicState;
class DoomPicture;
class DoomBspLeafPolygons;

/**
The surfaces of a map of the Doom engine, with their images placed as the
engine places them (R_StoreWallRange, R_RenderMaskedSegRange, R_MapPlane):
- the floor and the ceiling of each sub sector, with the flat of its sector
  aligned to the grid of 64 map units (the texel of (x, y) is (x, -y)), but
  the floors and the ceilings of the sky;
- the middle part of a seg of one side, from the floor to the ceiling; its
  texture hangs from the ceiling, or stands on the floor with
  DoomLineFlag::LOWER_TEXTURE_UNPEGGED;
- the lower part of a seg of two sides, up to the floor behind; its texture
  starts at the floor behind, or at the ceiling in front with
  LOWER_TEXTURE_UNPEGGED;
- the upper part of a seg of two sides, down to the ceiling behind, but
  between two ceilings of the sky; its texture stands on the ceiling behind,
  or hangs from the ceiling in front with DoomLineFlag::UPPER_TEXTURE_UNPEGGED;
- the middle part of a seg of two sides with a middle texture: the texture
  once, not repeated up nor down, hanging from the lower ceiling or, with
  LOWER_TEXTURE_UNPEGGED, standing on the higher floor, cut to the opening; only
  its opaque texels make surfaces, as quads of the columns with the same
  runs of opaque texels.
Every texture starts at the offset of the side plus the offset of the seg,
and goes down from the row offset of the side. The light level of a wall is
the one of its sector, a bit brighter along the y axis and a bit darker
along the x axis. The walls of the front side of a line with the special
DoomLineSpecial::SCROLL_FRONT_SIDE scroll.
*/
class DoomMapSurfaces
{
  private:
    static BOOLEAN isSky(const DoomMap &map, const String &flat);

    static BOOLEAN hasTexture(const String &name);

    static double minimum(double a, double b);

    static double maximum(double a, double b);

    /**
    A height of the state in map units
    */
    static double unitsOf(fixed_t height);

    static ArrayList<long> indexes(long count);

  public:
    enum { LIGHT_LEVELS = 256 };
    enum { WALL_CONTRAST = 16 };

  private:
    ArrayList<DoomSurface> surfaces;

    /**
    The runs of opaque texels of each column of a texture, as pairs of first and past the last row
    */
    class ColumnRuns
    {
      private:
        String name;
        ArrayList<ArrayList<long> > columns;

      public:
        // Only used by ArrayList
        ColumnRuns();
        ColumnRuns(const String &inName, const DoomPicture &picture);
        const String &getName() const;
        long getWidth() const;
        const ArrayList<long> &getRuns(long column) const;
        BOOLEAN sameRuns(long a, long b) const;
    };

    /**
    The geometry of a seg along which its parts are made
    */
    class SegFrame
    {
      private:
        Vector2Dd start;
        Vector2Dd end;
        double firstColumn;
        double length;
        long lightLevel;
        BOOLEAN scrolling;

      public:
        SegFrame(const Vector2Dd &inStart, const Vector2Dd &inEnd, double inFirstColumn, long inLightLevel,
                 BOOLEAN inScrolling);
        double getFirstColumn() const;
        double getLength() const;
        long getLightLevel() const;
        /**
        The wall between the columns of the texture from and to, the heights bottom and top, and the row of the
        texture at the height 0 (its middle: the row at the height z is middle - z)
        */
        DoomSurface quad(const String &image, double from, double to, double bottom, double top,
                         double middle, long sidePart) const;
    };

    void build(const DoomMap &map, const DoomMapMedia &media, const DoomMapDynamicState &state,
               const DoomBspLeafPolygons &polygons, const ArrayList<long> &subSectors,
               const ArrayList<long> &segs);
    void addFlats(const DoomMap &map, const DoomMapDynamicState &state, const DoomBspLeafPolygons &polygons,
                  long subSector);
    void addSeg(const DoomMap &map, const DoomMapMedia &media, const DoomMapDynamicState &state, long seg,
                ArrayList<ColumnRuns> &runs);
    /**
    The parts of the wall of a side of a line from start to end, which is offset map units after the start of the side
    */
    void addWall(const DoomMap &map, const DoomMapMedia &media, const DoomMapDynamicState &state, long lineIndex,
                 long sideOfLine, const Vector2Di &start, const Vector2Di &end, long offset,
                 ArrayList<ColumnRuns> &runs);
    void addPart(const SegFrame &frame, const String &texture, double bottom, double top, double middle,
                 long sidePart);
    void addMaskedPart(const SegFrame &frame, const ColumnRuns &runs, double bottom, double top, double middle,
                       long height);
    static const ColumnRuns &runsOf(ArrayList<ColumnRuns> &runs, const DoomMapMedia &media,
                                    const String &texture);

    /**
    The surfaces of the sub sectors and the segs of a sector, or of all the other ones
    */
    static DoomMapSurfaces ofSectorSet(const DoomMap &map, const DoomMapMedia &media, const ArrayList<long> &sectors,
                                       BOOLEAN inside);
    static BOOLEAN isMarked(const ArrayList<BOOLEAN> &marked, long sector);
    static ArrayList<long> listOf(long sector);

    /**
    The surfaces of the sub sectors of a list and the walls of their segs, or of all the other ones
    */
    static DoomMapSurfaces ofLeafSet(const DoomMap &map, const DoomMapMedia &media, const ArrayList<long> &leaves,
                                     BOOLEAN inside);

    DoomMapSurfaces();

  public:
    /**
    The surfaces of the whole map, as it is
    */
    DoomMapSurfaces(const DoomMap &map, const DoomMapMedia &media);
    /**
    The surfaces of some sub sectors and some segs of a map, with the
    heights, the floor flats and the textures of a state of the map, and
    the polygons of its sub sectors
    */
    DoomMapSurfaces(const DoomMap &map, const DoomMapMedia &media, const DoomMapDynamicState &state,
                    const DoomBspLeafPolygons &polygons, const ArrayList<long> &subSectors,
                    const ArrayList<long> &segs);

    /**
    The surfaces of the whole wall of one side of a line of a map, as it is, without the cuts of its segs
    @param line the index of the line in DoomMap::getLines()
    @param side the front side (0) or the back side (1), which the line has
    */
    static DoomMapSurfaces ofLineSide(const DoomMap &map, const DoomMapMedia &media, long line, long side);

    /**
    The surfaces of the wall of one seg of a map, as it is
    @param segIndex the index of the seg in DoomMap::getLineSegments()
    */
    static DoomMapSurfaces ofLineSegment(const DoomMap &map, const DoomMapMedia &media, long segIndex);

    /**
    The surfaces of a sector of a map, as it is: the floor and the ceiling of
    each of its sub sectors and the walls of the segs that face it (whose
    front sector it is), which are the walls of the sides of the lines that
    the sector has
    @param sector the index of the sector in DoomMap::getSectors()
    */
    static DoomMapSurfaces ofSector(const DoomMap &map, const DoomMapMedia &media, long sector);

    /**
    The surfaces of a map, as it is, but those that ofSector gives for a sector
    @param sector the index of the sector in DoomMap::getSectors()
    */
    static DoomMapSurfaces withoutSector(const DoomMap &map, const DoomMapMedia &media, long sector);

    /**
    The surfaces of some sectors of a map, as it is: what ofSector gives for
    each one, such as the two sectors of a cell of the REJECT matrix
    (DoomSectorReachPair)
    @param sectors indexes in DoomMap::getSectors()
    */
    static DoomMapSurfaces ofSectors(const DoomMap &map, const DoomMapMedia &media, const ArrayList<long> &sectors);

    /**
    The surfaces of a map, as it is, but those that ofSectors gives for some sectors
    @param sectors indexes in DoomMap::getSectors()
    */
    static DoomMapSurfaces withoutSectors(const DoomMap &map, const DoomMapMedia &media,
                                          const ArrayList<long> &sectors);

    /**
    The surfaces of some sub sectors of a map, as it is: the floor and the
    ceiling of each one and the walls of its segs, such as the leaves of a
    subtree of its BSP (DoomBspTree::getSubtreeLeaves)
    @param leaves indexes in DoomMap::getLeaves()
    */
    static DoomMapSurfaces ofLeaves(const DoomMap &map, const DoomMapMedia &media, const ArrayList<long> &leaves);

    /**
    The surfaces of a map, as it is, but those that ofLeaves gives for some sub sectors
    @param leaves indexes in DoomMap::getLeaves()
    */
    static DoomMapSurfaces withoutLeaves(const DoomMap &map, const DoomMapMedia &media, const ArrayList<long> &leaves);

    long getSurfaceCount() const;
    const DoomSurface &getSurface(long index) const;
};

inline DoomMapSurfaces::ColumnRuns::ColumnRuns()
    : name(), columns()
{
}

inline const String &DoomMapSurfaces::ColumnRuns::getName() const
{
    return name;
}

inline long DoomMapSurfaces::ColumnRuns::getWidth() const
{
    return ((long)(columns.size()));
}

inline const ArrayList<long> &DoomMapSurfaces::ColumnRuns::getRuns(long column) const
{
    return columns.get(column);
}

inline double DoomMapSurfaces::SegFrame::getFirstColumn() const
{
    return firstColumn;
}

inline double DoomMapSurfaces::SegFrame::getLength() const
{
    return length;
}

inline long DoomMapSurfaces::SegFrame::getLightLevel() const
{
    return lightLevel;
}

inline long DoomMapSurfaces::getSurfaceCount() const
{
    return ((long)(surfaces.size()));
}

inline const DoomSurface &DoomMapSurfaces::getSurface(long index) const
{
    return surfaces.get(index);
}

#endif
