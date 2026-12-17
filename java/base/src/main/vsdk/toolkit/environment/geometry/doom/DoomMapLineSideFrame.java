package vsdk.toolkit.environment.geometry.doom;

// Java classes
import java.util.ArrayList;

/**
An oriented edge of a map of the Doom engine in its 3D model: one side of a line (a record of the SIDEDEFS lump), run in
the direction that leaves its sector at the right. A line is a segment between two vertices; as the boundary of the
sectors beside it, it has one edge for each one, as the two half edges of a boundary representation: the front side runs
from the start to the end of the line, and the back side from the end to the start.

The frame of the edge (DoomMapLineFrame) starts and ends in the order of the edge, and has only the heights of the floor
and of the ceiling of its sector.
*/
public class DoomMapLineSideFrame
{
    private final int lineSide;
    private final int sector;
    private final DoomMapLineFrame frame;

    /**
    @param inLineSide the index of the side in DoomMap.getLineSides()
    @param inSector the index of its sector in DoomMap.getSectors()
    @param inFrame the frame of its line, in the direction of the edge
    */
    public DoomMapLineSideFrame(int inLineSide, int inSector, DoomMapLineFrame inFrame)
    {
        lineSide = inLineSide;
        sector = inSector;
        frame = inFrame;
    }

    /**
    The edges of all the lines of a map, in the order of the lines, the front one first. A WAD may save room with a side
    that several lines share: it has an edge in each one of them.
    */
    public static ArrayList<DoomMapLineSideFrame> framesOf(DoomMap map)
    {
        final ArrayList<DoomMapLineSideFrame> frames = new ArrayList<DoomMapLineSideFrame>();
        for ( int i = 0; i < map.getLines().size(); i++ ) {
            final DoomLine line = map.getLines().get(i);
            for ( int side = 0; side < 2; side++ ) {
                if ( !line.hasSide(side) ) {
                    continue;
                }
                final int sector = map.getLineSector(i, side);
                final int start = side == 0 ? line.getStartVertex() : line.getEndVertex();
                final int end = side == 0 ? line.getEndVertex() : line.getStartVertex();
                final ArrayList<Integer> heights = new ArrayList<Integer>();
                heights.add(map.getSectors().get(sector).getFloorHeight());
                heights.add(map.getSectors().get(sector).getCeilingHeight());
                frames.add(new DoomMapLineSideFrame(line.getSide(side), sector, new DoomMapLineFrame(i,
                    new DoomMapVertexColumn(start, map.getVertices().get(start), heights),
                    new DoomMapVertexColumn(end, map.getVertices().get(end), heights))));
            }
        }
        return frames;
    }

    /**
    The oriented edge of a line segment (DoomBspLineSegment): the part of the edge of the side of its line that it runs
    along, from its start to its end vertex, which has the sector of that side at its right
    @param lineSegment the index of the line segment in DoomMap.getLineSegments()
    */
    public static DoomMapLineSideFrame ofLineSegment(DoomMap map, int lineSegment)
    {
        final DoomBspLineSegment seg = map.getLineSegments().get(lineSegment);
        final int sector = map.getLineSegmentFrontSector(lineSegment);
        final ArrayList<Integer> heights = new ArrayList<Integer>();
        heights.add(map.getSectors().get(sector).getFloorHeight());
        heights.add(map.getSectors().get(sector).getCeilingHeight());
        return new DoomMapLineSideFrame(map.getLines().get(seg.getLine()).getSide(seg.getSide()), sector,
            new DoomMapLineFrame(seg.getLine(),
                new DoomMapVertexColumn(seg.getStartVertex(), map.getVertices().get(seg.getStartVertex()), heights),
                new DoomMapVertexColumn(seg.getEndVertex(), map.getVertices().get(seg.getEndVertex()), heights)));
    }

    /**
    The oriented edges of all the line segments of a map, in their order
    */
    public static ArrayList<DoomMapLineSideFrame> framesOfLineSegments(DoomMap map)
    {
        final ArrayList<DoomMapLineSideFrame> frames = new ArrayList<DoomMapLineSideFrame>();
        for ( int i = 0; i < map.getLineSegments().size(); i++ ) {
            frames.add(ofLineSegment(map, i));
        }
        return frames;
    }

    public int getLineSide()
    {
        return lineSide;
    }

    public int getSector()
    {
        return sector;
    }

    public DoomMapLineFrame getFrame()
    {
        return frame;
    }
}
