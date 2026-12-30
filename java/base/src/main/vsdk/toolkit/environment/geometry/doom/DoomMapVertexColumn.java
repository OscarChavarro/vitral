package vsdk.toolkit.environment.geometry.doom;

// Java classes
import java.util.ArrayList;
import java.util.Collections;

// VSDK classes
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;

/**
The vertices of the 3D model of a map of the Doom engine that come from one vertex of its VERTEXES lump. The map is
2.5D: a vertex is only a point (x, y) of the plan, and the walls that meet at it give it one 3D vertex for each
different height of a floor or a ceiling of the sectors around it, all with the same x and y. The column keeps those
heights, from the lowest to the highest one.
*/
public class DoomMapVertexColumn
{
    private final int index;
    private final Vector2Di position;
    private final ArrayList<Integer> heights;

    /**
    @param inIndex the index of the vertex in DoomMap.getVertices()
    @param inPosition where the vertex is in the plan, in map units
    @param inHeights the heights of its 3D vertices, at least one, in any order and maybe repeated
    */
    public DoomMapVertexColumn(int inIndex, Vector2Di inPosition, ArrayList<Integer> inHeights)
    {
        index = inIndex;
        position = inPosition;
        heights = new ArrayList<Integer>();
        for ( int i = 0; i < inHeights.size(); i++ ) {
            if ( !heights.contains(inHeights.get(i)) ) {
                heights.add(inHeights.get(i));
            }
        }
        Collections.sort(heights);
    }

    /**
    The columns of all the vertices of a map, in their order. A vertex that no line segment uses takes the floor and
    the ceiling of the sector where it is.
    */
    public static ArrayList<DoomMapVertexColumn> columnsOf(DoomMap map)
    {
        final int count = map.getVertices().size();
        final ArrayList<ArrayList<Integer>> heights = new ArrayList<ArrayList<Integer>>();
        for ( int i = 0; i < count; i++ ) {
            heights.add(new ArrayList<Integer>());
        }
        for ( int i = 0; i < map.getLineSegments().size(); i++ ) {
            final DoomBspLineSegment segment = map.getLineSegments().get(i);
            final int front = map.getLineSegmentFrontSector(i);
            final int back = map.getLineSegmentBackSector(i);
            addHeights(map, front, heights.get(segment.getStartVertex()));
            addHeights(map, back, heights.get(segment.getStartVertex()));
            addHeights(map, front, heights.get(segment.getEndVertex()));
            addHeights(map, back, heights.get(segment.getEndVertex()));
        }
        final ArrayList<DoomMapVertexColumn> columns = new ArrayList<DoomMapVertexColumn>();
        for ( int i = 0; i < count; i++ ) {
            final Vector2Di position = map.getVertices().get(i);
            if ( heights.get(i).isEmpty() && map.getLeaves().size() > 0 ) {
                addHeights(map, map.getLeafSector(map.leafAt(position)), heights.get(i));
            }
            if ( heights.get(i).isEmpty() ) {
                heights.get(i).add(0);
            }
            columns.add(new DoomMapVertexColumn(i, position, heights.get(i)));
        }
        return columns;
    }

    private static void addHeights(DoomMap map, int sector, ArrayList<Integer> heights)
    {
        if ( sector == DoomMap.NO_SECTOR ) {
            return;
        }
        heights.add(map.getSectors().get(sector).getFloorHeight());
        heights.add(map.getSectors().get(sector).getCeilingHeight());
    }

    public int getIndex()
    {
        return index;
    }

    public Vector2Di getPosition()
    {
        return position;
    }

    /**
    The number of 3D vertices of the column
    */
    public int getHeightCount()
    {
        return heights.size();
    }

    public int getHeight(int i)
    {
        return heights.get(i);
    }

    public int getLowest()
    {
        return heights.get(0);
    }

    public int getHighest()
    {
        return heights.get(heights.size() - 1);
    }
}
