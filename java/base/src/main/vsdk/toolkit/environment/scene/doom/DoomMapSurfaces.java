package vsdk.toolkit.environment.scene.doom;

import java.util.ArrayList;

import static vsdk.toolkit.mathCore.numericalAnalysis.fixedPointArithmetic.FixedPointDefs.FRACUNIT;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.doom.DoomBspLeaf;
import vsdk.toolkit.environment.geometry.doom.DoomBspLeafPolygons;
import vsdk.toolkit.environment.geometry.doom.DoomBspLineSegment;
import vsdk.toolkit.environment.geometry.doom.DoomLine;
import vsdk.toolkit.environment.geometry.doom.DoomLineFlag;
import vsdk.toolkit.environment.geometry.doom.DoomLineSide;
import vsdk.toolkit.environment.geometry.doom.DoomLineSpecial;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomMapDynamicState;
import vsdk.toolkit.environment.geometry.doom.DoomSector;
import vsdk.toolkit.media.doom.DoomMapMedia;
import vsdk.toolkit.media.doom.DoomPicture;

/**
The surfaces of a map of the Doom engine, with their images placed as the
engine places them (R_StoreWallRange, R_RenderMaskedSegRange, R_MapPlane):
- the floor and the ceiling of each sub sector, with the flat of its sector
  aligned to the grid of 64 map units (the texel of (x, y) is (x, -y)), but
  the floors and the ceilings of the sky;
- the middle part of a seg of one side, from the floor to the ceiling; its
  texture hangs from the ceiling, or stands on the floor with
  DoomLineFlag.LOWER_TEXTURE_UNPEGGED;
- the lower part of a seg of two sides, up to the floor behind; its texture
  starts at the floor behind, or at the ceiling in front with
  LOWER_TEXTURE_UNPEGGED;
- the upper part of a seg of two sides, down to the ceiling behind, but
  between two ceilings of the sky; its texture stands on the ceiling behind,
  or hangs from the ceiling in front with DoomLineFlag.UPPER_TEXTURE_UNPEGGED;
- the middle part of a seg of two sides with a middle texture: the texture
  once, not repeated up nor down, hanging from the lower ceiling or, with
  LOWER_TEXTURE_UNPEGGED, standing on the higher floor, cut to the opening; only
  its opaque texels make surfaces, as quads of the columns with the same
  runs of opaque texels.
Every texture starts at the offset of the side plus the offset of the seg,
and goes down from the row offset of the side. The light level of a wall is
the one of its sector, a bit brighter along the y axis and a bit darker
along the x axis. The walls of the front side of a line with the special
DoomLineSpecial.SCROLL_FRONT_SIDE scroll.
*/
public class DoomMapSurfaces
{
    public static final int LIGHT_LEVELS = 256;
    public static final int WALL_CONTRAST = 16;

    private final ArrayList<DoomSurface> surfaces;

    /**
    The runs of opaque texels of each column of a texture, as pairs of first and past the last row
    */
    private static class ColumnRuns
    {
        private final String name;
        private final ArrayList<ArrayList<Integer>> columns;

        ColumnRuns()
        {
            name = "";
            columns = new ArrayList<ArrayList<Integer>>();
        }

        ColumnRuns(String inName, DoomPicture picture)
        {
            name = inName;
            columns = new ArrayList<ArrayList<Integer>>();
            for ( int x = 0; x < picture.getWidth(); x++ ) {
                ArrayList<Integer> runs = new ArrayList<Integer>();
                int y = 0;
                while ( y < picture.getHeight() ) {
                    if ( !picture.isOpaque(x, y) ) {
                        y++;
                        continue;
                    }
                    final int first = y;
                    while ( y < picture.getHeight() && picture.isOpaque(x, y) ) {
                        y++;
                    }
                    runs.add(first);
                    runs.add(y);
                }
                columns.add(runs);
            }
        }

        String getName()
        {
            return name;
        }

        int getWidth()
        {
            return columns.size();
        }

        ArrayList<Integer> getRuns(int column)
        {
            return columns.get(column);
        }

        boolean sameRuns(int a, int b)
        {
            final ArrayList<Integer> first = columns.get(a);
            final ArrayList<Integer> second = columns.get(b);
            if ( first.size() != second.size() ) {
                return false;
            }
            for ( int i = 0; i < first.size(); i++ ) {
                if ( first.get(i).intValue() != second.get(i).intValue() ) {
                    return false;
                }
            }
            return true;
        }
    }

    /**
    The geometry of a seg along which its parts are made
    */
    private static class SegFrame
    {
        private final Vector2Dd start;
        private final Vector2Dd end;
        private final double firstColumn;
        private final double length;
        private final int lightLevel;
        private final boolean scrolling;

        SegFrame(Vector2Dd inStart, Vector2Dd inEnd, double inFirstColumn, int inLightLevel, boolean inScrolling)
        {
            start = inStart;
            end = inEnd;
            firstColumn = inFirstColumn;
            length = Math.sqrt((inEnd.x() - inStart.x()) * (inEnd.x() - inStart.x()) +
                (inEnd.y() - inStart.y()) * (inEnd.y() - inStart.y()));
            lightLevel = inLightLevel;
            scrolling = inScrolling;
        }

        double getFirstColumn()
        {
            return firstColumn;
        }

        double getLength()
        {
            return length;
        }

        int getLightLevel()
        {
            return lightLevel;
        }

        /**
        The wall between the columns of the texture from and to, the heights bottom and top, and the row of the
        texture at the height 0 (its middle: the row at the height z is middle - z)
        */
        DoomSurface quad(String image, double from, double to, double bottom, double top, double middle,
                         int sidePart)
        {
            final double a = length > 0.0 ? (from - firstColumn) / length : 0.0;
            final double b = length > 0.0 ? (to - firstColumn) / length : 0.0;
            final Vector2Dd p = new Vector2Dd(start.x() + a * (end.x() - start.x()), start.y() + a * (end.y() - start.y()));
            final Vector2Dd q = new Vector2Dd(start.x() + b * (end.x() - start.x()), start.y() + b * (end.y() - start.y()));
            ArrayList<Vector3Dd> vertices = new ArrayList<Vector3Dd>();
            vertices.add(new Vector3Dd(p.x(), p.y(), bottom));
            vertices.add(new Vector3Dd(q.x(), q.y(), bottom));
            vertices.add(new Vector3Dd(q.x(), q.y(), top));
            vertices.add(new Vector3Dd(p.x(), p.y(), top));
            ArrayList<Vector2Dd> texels = new ArrayList<Vector2Dd>();
            texels.add(new Vector2Dd(from, middle - bottom));
            texels.add(new Vector2Dd(to, middle - bottom));
            texels.add(new Vector2Dd(to, middle - top));
            texels.add(new Vector2Dd(from, middle - top));
            return new DoomSurface(DoomSurface.WALL, image, lightLevel, vertices, texels, scrolling,
                sidePart);
        }
    }

    /**
    The surfaces of the whole map, as it is
    */
    public DoomMapSurfaces(DoomMap map, DoomMapMedia media)
    {
        surfaces = new ArrayList<DoomSurface>();
        final DoomMapDynamicState state = new DoomMapDynamicState(map);
        final DoomBspLeafPolygons polygons = new DoomBspLeafPolygons(map);
        build(map, media, state, polygons, indexes(map.getLeaves().size()), indexes(map.getLineSegments().size()));
    }

    /**
    The surfaces of some sub sectors and some segs of a map, with the
    heights, the floor flats and the textures of a state of the map, and
    the polygons of its sub sectors
    */
    public DoomMapSurfaces(DoomMap map, DoomMapMedia media, DoomMapDynamicState state,
                           DoomBspLeafPolygons polygons, ArrayList<Integer> subSectors, ArrayList<Integer> segs)
    {
        surfaces = new ArrayList<DoomSurface>();
        build(map, media, state, polygons, subSectors, segs);
    }

    private DoomMapSurfaces()
    {
        surfaces = new ArrayList<DoomSurface>();
    }

    /**
    The surfaces of the whole wall of one side of a line of a map, as it is, without the cuts of its segs
    @param line the index of the line in DoomMap.getLines()
    @param side the front side (0) or the back side (1), which the line has
    */
    public static DoomMapSurfaces ofLineSide(DoomMap map, DoomMapMedia media, int line, int side)
    {
        final DoomMapSurfaces wall = new DoomMapSurfaces();
        final DoomLine l = map.getLines().get(line);
        final Vector2Di start = map.getVertices().get(side == 0 ? l.getStartVertex() : l.getEndVertex());
        final Vector2Di end = map.getVertices().get(side == 0 ? l.getEndVertex() : l.getStartVertex());
        wall.addWall(map, media, new DoomMapDynamicState(map), line, side, start, end, 0,
            new ArrayList<ColumnRuns>());
        return wall;
    }

    /**
    The surfaces of the wall of one seg of a map, as it is
    @param segIndex the index of the seg in DoomMap.getLineSegments()
    */
    public static DoomMapSurfaces ofLineSegment(DoomMap map, DoomMapMedia media, int segIndex)
    {
        final DoomMapSurfaces wall = new DoomMapSurfaces();
        wall.addSeg(map, media, new DoomMapDynamicState(map), segIndex, new ArrayList<ColumnRuns>());
        return wall;
    }

    /**
    The surfaces of a sector of a map, as it is: the floor and the ceiling of
    each of its sub sectors and the walls of the segs that face it (whose
    front sector it is), which are the walls of the sides of the lines that
    the sector has
    @param sector the index of the sector in DoomMap.getSectors()
    */
    public static DoomMapSurfaces ofSector(DoomMap map, DoomMapMedia media, int sector)
    {
        return ofSectorSet(map, media, listOf(sector), true);
    }

    /**
    The surfaces of a map, as it is, but those that ofSector gives for a sector
    @param sector the index of the sector in DoomMap.getSectors()
    */
    public static DoomMapSurfaces withoutSector(DoomMap map, DoomMapMedia media, int sector)
    {
        return ofSectorSet(map, media, listOf(sector), false);
    }

    /**
    The surfaces of some sectors of a map, as it is: what ofSector gives for
    each one, such as the two sectors of a cell of the REJECT matrix
    (DoomSectorReachPair)
    @param sectors indexes in DoomMap.getSectors()
    */
    public static DoomMapSurfaces ofSectors(DoomMap map, DoomMapMedia media, ArrayList<Integer> sectors)
    {
        return ofSectorSet(map, media, sectors, true);
    }

    /**
    The surfaces of a map, as it is, but those that ofSectors gives for some sectors
    @param sectors indexes in DoomMap.getSectors()
    */
    public static DoomMapSurfaces withoutSectors(DoomMap map, DoomMapMedia media, ArrayList<Integer> sectors)
    {
        return ofSectorSet(map, media, sectors, false);
    }

    /**
    The surfaces of some sub sectors of a map, as it is: the floor and the
    ceiling of each one and the walls of its segs, such as the leaves of a
    subtree of its BSP (DoomBspTree.getSubtreeLeaves)
    @param leaves indexes in DoomMap.getLeaves()
    */
    public static DoomMapSurfaces ofLeaves(DoomMap map, DoomMapMedia media, ArrayList<Integer> leaves)
    {
        return ofLeafSet(map, media, leaves, true);
    }

    /**
    The surfaces of a map, as it is, but those that ofLeaves gives for some sub sectors
    @param leaves indexes in DoomMap.getLeaves()
    */
    public static DoomMapSurfaces withoutLeaves(DoomMap map, DoomMapMedia media, ArrayList<Integer> leaves)
    {
        return ofLeafSet(map, media, leaves, false);
    }

    private static DoomMapSurfaces ofLeafSet(DoomMap map, DoomMapMedia media, ArrayList<Integer> leaves,
                                             boolean inside)
    {
        boolean[] marked = new boolean[map.getLeaves().size()];
        for ( int leaf : leaves ) {
            if ( leaf >= 0 && leaf < marked.length ) {
                marked[leaf] = true;
            }
        }
        ArrayList<Integer> subSectors = new ArrayList<Integer>();
        ArrayList<Integer> segs = new ArrayList<Integer>();
        for ( int i = 0; i < marked.length; i++ ) {
            if ( marked[i] != inside ) {
                continue;
            }
            subSectors.add(i);
            final DoomBspLeaf leaf = map.getLeaves().get(i);
            for ( int k = 0; k < leaf.getLineSegmentCount(); k++ ) {
                segs.add(leaf.getFirstLineSegment() + k);
            }
        }
        return new DoomMapSurfaces(map, media, new DoomMapDynamicState(map), new DoomBspLeafPolygons(map),
            subSectors, segs);
    }

    /**
    The surfaces of the sub sectors and the segs of a sector, or of all the other ones
    */
    private static DoomMapSurfaces ofSectorSet(DoomMap map, DoomMapMedia media, ArrayList<Integer> sectors,
                                               boolean inside)
    {
        final boolean[] marked = new boolean[map.getSectors().size()];
        for ( int i = 0; i < sectors.size(); i++ ) {
            final int sector = sectors.get(i);
            if ( sector >= 0 && sector < marked.length ) {
                marked[sector] = true;
            }
        }
        ArrayList<Integer> subSectors = new ArrayList<Integer>();
        for ( int i = 0; i < map.getLeaves().size(); i++ ) {
            if ( isMarked(marked, map.getLeafSector(i)) == inside ) {
                subSectors.add(i);
            }
        }
        ArrayList<Integer> segs = new ArrayList<Integer>();
        for ( int i = 0; i < map.getLineSegments().size(); i++ ) {
            if ( isMarked(marked, map.getLineSegmentFrontSector(i)) == inside ) {
                segs.add(i);
            }
        }
        return new DoomMapSurfaces(map, media, new DoomMapDynamicState(map), new DoomBspLeafPolygons(map),
            subSectors, segs);
    }

    private static boolean isMarked(boolean[] marked, int sector)
    {
        return sector >= 0 && sector < marked.length && marked[sector];
    }

    private static ArrayList<Integer> listOf(int sector)
    {
        ArrayList<Integer> sectors = new ArrayList<Integer>();
        sectors.add(sector);
        return sectors;
    }

    public int getSurfaceCount()
    {
        return surfaces.size();
    }

    public DoomSurface getSurface(int index)
    {
        return surfaces.get(index);
    }

    private static boolean isSky(DoomMap map, String flat)
    {
        return flat.equalsIgnoreCase(map.getSkyBackground().getFlat());
    }

    private static boolean hasTexture(String name)
    {
        return !name.isEmpty() && !name.equals("-");
    }

    private static double minimum(double a, double b)
    {
        return a < b ? a : b;
    }

    private static double maximum(double a, double b)
    {
        return a > b ? a : b;
    }

    /**
    A height of the state in map units
    */
    private static double unitsOf(int height)
    {
        return height / (double)FRACUNIT;
    }

    private static ArrayList<Integer> indexes(int count)
    {
        ArrayList<Integer> all = new ArrayList<Integer>();
        for ( int i = 0; i < count; i++ ) {
            all.add(i);
        }
        return all;
    }

    private void build(DoomMap map, DoomMapMedia media, DoomMapDynamicState state, DoomBspLeafPolygons polygons,
                       ArrayList<Integer> subSectors, ArrayList<Integer> segs)
    {
        for ( int i = 0; i < subSectors.size(); i++ ) {
            addFlats(map, state, polygons, subSectors.get(i));
        }
        ArrayList<ColumnRuns> runs = new ArrayList<ColumnRuns>();
        for ( int i = 0; i < segs.size(); i++ ) {
            addSeg(map, media, state, segs.get(i), runs);
        }
    }

    private void addFlats(DoomMap map, DoomMapDynamicState state, DoomBspLeafPolygons polygons, int subSector)
    {
        final ArrayList<Vector2Dd> polygon = polygons.getPolygon(subSector);
        final int sectorIndex = map.getLeafSector(subSector);
        if ( polygon.size() < 3 || sectorIndex == DoomMap.NO_SECTOR ) {
            return;
        }
        final DoomSector sector = map.getSectors().get(sectorIndex);
        final int light = sector.getLightLevel() & (LIGHT_LEVELS - 1);
        final double floorHeight = unitsOf(state.getFloorZ(sectorIndex));
        final double ceilingHeight = unitsOf(state.getCeilingZ(sectorIndex));
        final String floorFlat = state.getFloorFlat(sectorIndex);
        ArrayList<Vector3Dd> floor = new ArrayList<Vector3Dd>();
        ArrayList<Vector2Dd> floorTexels = new ArrayList<Vector2Dd>();
        ArrayList<Vector3Dd> ceiling = new ArrayList<Vector3Dd>();
        ArrayList<Vector2Dd> ceilingTexels = new ArrayList<Vector2Dd>();
        for ( int j = 0; j < polygon.size(); j++ ) {
            final Vector2Dd point = polygon.get(j);
            floor.add(new Vector3Dd(point.x(), point.y(), floorHeight));
            floorTexels.add(new Vector2Dd(point.x(), -point.y()));
            // Clockwise seen from above, so that it faces down
            final Vector2Dd reversed = polygon.get(polygon.size() - 1 - j);
            ceiling.add(new Vector3Dd(reversed.x(), reversed.y(), ceilingHeight));
            ceilingTexels.add(new Vector2Dd(reversed.x(), -reversed.y()));
        }
        if ( !isSky(map, floorFlat) ) {
            surfaces.add(new DoomSurface(DoomSurface.FLOOR, floorFlat, light, floor, floorTexels));
        }
        if ( !isSky(map, sector.getCeilingFlat()) ) {
            surfaces.add(new DoomSurface(DoomSurface.CEILING, sector.getCeilingFlat(), light, ceiling,
                ceilingTexels));
        }
    }

    private void addSeg(DoomMap map, DoomMapMedia media, DoomMapDynamicState state, int segIndex,
                        ArrayList<ColumnRuns> runs)
    {
        final DoomBspLineSegment seg = map.getLineSegments().get(segIndex);
        addWall(map, media, state, seg.getLine(), seg.getSide(), map.getVertices().get(seg.getStartVertex()),
            map.getVertices().get(seg.getEndVertex()), seg.getOffset(), runs);
    }

    /**
    The parts of the wall of a side of a line from start to end, which is offset map units after the start of the side
    */
    private void addWall(DoomMap map, DoomMapMedia media, DoomMapDynamicState state, int lineIndex, int sideOfLine,
                         Vector2Di start, Vector2Di end, int offset, ArrayList<ColumnRuns> runs)
    {
        final int frontIndex = map.getLineSector(lineIndex, sideOfLine);
        if ( frontIndex == DoomMap.NO_SECTOR ) {
            return;
        }
        final DoomLine line = map.getLines().get(lineIndex);
        final int sideIndex = line.getSide(sideOfLine);
        final DoomLineSide side = map.getLineSides().get(sideIndex);
        final String upperTexture = state.getTexture(sideIndex, DoomMapDynamicState.UPPER);
        final String middleTexture = state.getTexture(sideIndex, DoomMapDynamicState.MIDDLE);
        final String lowerTexture = state.getTexture(sideIndex, DoomMapDynamicState.LOWER);
        final DoomSector front = map.getSectors().get(frontIndex);
        int light = front.getLightLevel() & (LIGHT_LEVELS - 1);
        if ( start.x() == end.x() ) {
            light += WALL_CONTRAST;
        }
        else if ( start.y() == end.y() ) {
            light -= WALL_CONTRAST;
        }
        light = light < 0 ? 0 : (light >= LIGHT_LEVELS ? LIGHT_LEVELS - 1 : light);
        final SegFrame frame = new SegFrame(new Vector2Dd(start.x(), start.y()), new Vector2Dd(end.x(), end.y()),
            side.getTextureOffset().x() + offset, light,
            sideOfLine == 0 && DoomLineSpecial.SCROLL_FRONT_SIDE.isSpecial(state.getLineSpecial(lineIndex)));
        final double rowOffset = side.getTextureOffset().y();
        final double frontFloor = unitsOf(state.getFloorZ(frontIndex));
        final double frontTop = unitsOf(state.getCeilingZ(frontIndex));
        double frontCeiling = frontTop;
        final int backIndex = map.getLineSector(lineIndex, sideOfLine ^ 1);
        if ( backIndex == DoomMap.NO_SECTOR ) {
            final int height = media.getTexture(middleTexture).getHeight();
            final double middle =
                line.hasFlag(DoomLineFlag.LOWER_TEXTURE_UNPEGGED) ? frontFloor + height : frontCeiling;
            addPart(frame, middleTexture, frontFloor, frontCeiling, middle + rowOffset, DoomMapDynamicState.MIDDLE);
            return;
        }
        final DoomSector back = map.getSectors().get(backIndex);
        final double backFloor = unitsOf(state.getFloorZ(backIndex));
        final double backCeiling = unitsOf(state.getCeilingZ(backIndex));
        // Between two skies, the wall above the lower ceiling is not drawn
        if ( isSky(map, front.getCeilingFlat()) && isSky(map, back.getCeilingFlat()) ) {
            frontCeiling = backCeiling;
        }
        if ( backCeiling < frontCeiling ) {
            final int height = media.getTexture(upperTexture).getHeight();
            final double middle =
                line.hasFlag(DoomLineFlag.UPPER_TEXTURE_UNPEGGED) ? frontCeiling : backCeiling + height;
            addPart(frame, upperTexture, backCeiling, frontCeiling, middle + rowOffset, DoomMapDynamicState.UPPER);
        }
        if ( backFloor > frontFloor ) {
            final double middle =
                line.hasFlag(DoomLineFlag.LOWER_TEXTURE_UNPEGGED) ? frontCeiling : backFloor;
            addPart(frame, lowerTexture, frontFloor, backFloor, middle + rowOffset, DoomMapDynamicState.LOWER);
        }
        if ( hasTexture(middleTexture) ) {
            final ColumnRuns columns = runsOf(runs, media, middleTexture);
            final int height = media.getTexture(middleTexture).getHeight();
            final double low = maximum(frontFloor, backFloor);
            final double high = minimum(frontTop, backCeiling);
            final double middle = line.hasFlag(DoomLineFlag.LOWER_TEXTURE_UNPEGGED) ? low + height : high;
            addMaskedPart(frame, columns, low, high, middle + rowOffset, height);
        }
    }

    /**
    A part of a wall that repeats its texture, empty when it is missing
    */
    private void addPart(SegFrame frame, String texture, double bottom, double top, double middle,
                         int sidePart)
    {
        if ( top <= bottom ) {
            return;
        }
        final String image = hasTexture(texture) ? texture : "";
        surfaces.add(frame.quad(image, frame.getFirstColumn(), frame.getFirstColumn() + frame.getLength(), bottom,
            top, middle, sidePart));
    }

    /**
    The opaque texels of a texture shown once between the heights middle - height and middle, cut to bottom and top
    */
    private void addMaskedPart(SegFrame frame, ColumnRuns runs, double bottom, double top, double middle,
                               int height)
    {
        final int width = runs.getWidth();
        final double first = frame.getFirstColumn();
        final double last = first + frame.getLength();
        if ( width == 0 || top <= bottom || height <= 0 || last <= first ) {
            return;
        }
        double from = first;
        while ( from < last ) {
            // The columns from "from" up to "to" with the same runs as the column of "from"
            final int column = (((int)Math.floor(from) % width) + width) % width;
            double to = minimum(Math.floor(from) + 1.0, last);
            while ( to < last && runs.sameRuns(column, (((int)Math.floor(to) % width) + width) % width) ) {
                to = minimum(to + 1.0, last);
            }
            final ArrayList<Integer> columnRuns = runs.getRuns(column);
            for ( int r = 0; r + 1 < columnRuns.size(); r += 2 ) {
                final double runTop = minimum(middle - columnRuns.get(r), top);
                final double runBottom = maximum(middle - columnRuns.get(r + 1), bottom);
                if ( runBottom < runTop ) {
                    surfaces.add(frame.quad(runs.getName(), from, to, runBottom, runTop, middle,
                        DoomMapDynamicState.MIDDLE));
                }
            }
            from = to;
        }
    }

    private static ColumnRuns runsOf(ArrayList<ColumnRuns> runs, DoomMapMedia media, String texture)
    {
        for ( int i = 0; i < runs.size(); i++ ) {
            if ( runs.get(i).getName().equalsIgnoreCase(texture) ) {
                return runs.get(i);
            }
        }
        runs.add(new ColumnRuns(texture, media.getTexture(texture)));
        return runs.get(runs.size() - 1);
    }
}
