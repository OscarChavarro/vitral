package vsdk.toolkit.environment.geometry.doom;

// Java classes
import java.util.ArrayList;

// VSDK classes
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;

/**
A line of a map of the Doom engine in its 3D model. A record of the LINEDEFS lump is a segment of the plan between two
vertices, without heights; in 3D it is an upright frame: the segment at each different height of the floor and of the
ceiling of the sectors at its sides, and a vertical line at each of its two ends, from the lowest height to the highest
one. The ends are columns (DoomMapVertexColumn) with the heights of the line, which may be less than those of the
vertex, where other lines meet.
*/
public class DoomMapLineFrame
{
    private final int index;
    private final DoomMapVertexColumn start;
    private final DoomMapVertexColumn end;

    /**
    @param inIndex the index of the line in DoomMap.getLines()
    @param inStart the vertex where the line starts, with the heights of the line
    @param inEnd the vertex where the line ends, with the same heights
    */
    public DoomMapLineFrame(int inIndex, DoomMapVertexColumn inStart, DoomMapVertexColumn inEnd)
    {
        index = inIndex;
        start = inStart;
        end = inEnd;
    }

    /**
    The frames of all the lines of a map, in their order. A line without sides is at the height 0.
    */
    public static ArrayList<DoomMapLineFrame> framesOf(DoomMap map)
    {
        final ArrayList<DoomMapLineFrame> frames = new ArrayList<DoomMapLineFrame>();
        for ( int i = 0; i < map.getLines().size(); i++ ) {
            final DoomLine line = map.getLines().get(i);
            final ArrayList<Integer> heights = new ArrayList<Integer>();
            for ( int side = 0; side < 2; side++ ) {
                final int sector = map.getLineSector(i, side);
                if ( sector != DoomMap.NO_SECTOR ) {
                    heights.add(map.getSectors().get(sector).getFloorHeight());
                    heights.add(map.getSectors().get(sector).getCeilingHeight());
                }
            }
            if ( heights.isEmpty() ) {
                heights.add(0);
            }
            final Vector2Di startPosition = map.getVertices().get(line.getStartVertex());
            final Vector2Di endPosition = map.getVertices().get(line.getEndVertex());
            frames.add(new DoomMapLineFrame(i,
                new DoomMapVertexColumn(line.getStartVertex(), startPosition, heights),
                new DoomMapVertexColumn(line.getEndVertex(), endPosition, heights)));
        }
        return frames;
    }

    public int getIndex()
    {
        return index;
    }

    public DoomMapVertexColumn getStart()
    {
        return start;
    }

    public DoomMapVertexColumn getEnd()
    {
        return end;
    }

    /**
    The number of horizontal segments of the frame
    */
    public int getHeightCount()
    {
        return start.getHeightCount();
    }

    public int getHeight(int i)
    {
        return start.getHeight(i);
    }
}
