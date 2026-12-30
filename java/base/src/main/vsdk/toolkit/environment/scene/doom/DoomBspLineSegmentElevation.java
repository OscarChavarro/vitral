package vsdk.toolkit.environment.scene.doom;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.environment.geometry.doom.DoomBspLineSegment;
import vsdk.toolkit.environment.geometry.doom.DoomLine;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.media.doom.DoomMapMedia;

/**
The elevation of a line segment of the BSP of a map of the Doom engine (DoomBspLineSegment): the wall of the side of
its line that it runs along, seen from the front (DoomLineSideElevation), and the part of it that the line segment has,
its span, from its start to its end, in map units from the start of the side. The other line segments of the same side
cut the wall where the partition lines of the BSP cut the line; those cuts are kept too.

The span is where the vertices of the line segment are, projected on the line: the WAD rounds the vertices where the BSP
cuts a line, so the offset of the record, which places the textures, may differ from it by a map unit.
*/
public class DoomBspLineSegmentElevation
{
    /// Two positions nearer than this are the same one, in map units
    private static final double SAME_PLACE = 0.5;

    private final int lineSegment;
    private final int offset;
    private final DoomLineSideElevation side;
    private final double spanStart;
    private final double spanEnd;
    private final ArrayList<Double> cuts;

    /**
    @param inLineSegment the index of the line segment in DoomMap.getLineSegments()
    */
    public DoomBspLineSegmentElevation(DoomMap map, DoomMapMedia media, int inLineSegment)
    {
        final DoomBspLineSegment seg = map.getLineSegments().get(inLineSegment);
        lineSegment = inLineSegment;
        offset = seg.getOffset();
        side = new DoomLineSideElevation(map, media, seg.getLine(), seg.getSide());
        spanStart = positionOf(map, seg.getLine(), seg.getSide(), seg.getStartVertex());
        spanEnd = positionOf(map, seg.getLine(), seg.getSide(), seg.getEndVertex());
        cuts = new ArrayList<Double>();
        for ( int i = 0; i < map.getLineSegments().size(); i++ ) {
            final DoomBspLineSegment other = map.getLineSegments().get(i);
            if ( other.getLine() == seg.getLine() && other.getSide() == seg.getSide() ) {
                addCut(positionOf(map, seg.getLine(), seg.getSide(), other.getStartVertex()));
                addCut(positionOf(map, seg.getLine(), seg.getSide(), other.getEndVertex()));
            }
        }
        cuts.sort(null);
    }

    /**
    The distance from the start of a side of a line to a vertex projected on it, inside the side
    */
    private static double positionOf(DoomMap map, int line, int sideOfLine, int vertex)
    {
        final DoomLine l = map.getLines().get(line);
        final Vector2Di start = map.getVertices().get(sideOfLine == 0 ? l.getStartVertex() : l.getEndVertex());
        final Vector2Di end = map.getVertices().get(sideOfLine == 0 ? l.getEndVertex() : l.getStartVertex());
        final Vector2Di point = map.getVertices().get(vertex);
        final double alongX = end.x() - start.x();
        final double alongY = end.y() - start.y();
        final double length = Math.sqrt(alongX * alongX + alongY * alongY);
        if ( length <= 0.0 ) {
            return 0.0;
        }
        final double position = ((point.x() - start.x()) * alongX + (point.y() - start.y()) * alongY) / length;
        return position < 0.0 ? 0.0 : (position > length ? length : position);
    }

    /**
    Keeps a position strictly inside the side, once
    */
    private void addCut(double position)
    {
        if ( position < SAME_PLACE || position > side.getLength() - SAME_PLACE ) {
            return;
        }
        for ( int i = 0; i < cuts.size(); i++ ) {
            if ( Math.abs(cuts.get(i) - position) < SAME_PLACE ) {
                return;
            }
        }
        cuts.add(position);
    }

    /**
    The index of the line segment in DoomMap.getLineSegments()
    */
    public int getLineSegment()
    {
        return lineSegment;
    }

    /**
    The offset of the record of the line segment: its distance from the start of the side, in map units
    */
    public int getOffset()
    {
        return offset;
    }

    /**
    The wall of the whole side of the line that the line segment runs along
    */
    public DoomLineSideElevation getSide()
    {
        return side;
    }

    public double getSpanStart()
    {
        return spanStart;
    }

    public double getSpanEnd()
    {
        return spanEnd;
    }

    public double getSpanLength()
    {
        return spanEnd - spanStart;
    }

    /**
    Where the line segments of the side start and end inside it, from its start, in map units, in increasing order
    */
    public ArrayList<Double> getCuts()
    {
        return cuts;
    }
}
