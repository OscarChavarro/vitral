package vsdk.toolkit.environment.geometry.doom;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;

/**
The boundary of a leaf of the BSP of a map (DoomBspLeaf, a sub sector): the
edges of its convex polygon (DoomBspLeafPolygons), counterclockwise seen from
above, each one a wall or an opening.

A wall is an edge on the line of one of the line segments of the leaf. An
opening is an edge where the leaf touches another leaf without a wall, which
the SSECTORS and SEGS lumps do not store: it comes from a cut of the BSP, and
lies on the partition line of a node above the leaf. Each opening names the
nearest of those nodes, or none (DoomBspTree.NO_NODE) for an edge of the box
of the vertices of the map that no node cut. An edge on the line of a line
segment is a wall also when it lies on a partition line, as the node builders
take the lines of the segs as partition lines.
*/
public class DoomBspLeafBoundary
{
    /** What getEdgeLineSegment gives for an opening */
    public static final int NO_LINE_SEGMENT = -1;
    /** Distance, in map units, under which a corner is on a line: the corners of the polygons are rounded */
    public static final double ON_LINE = 0.01;

    private final int leaf;
    private final ArrayList<Vector2Dd> corners;
    private final int[] lineSegments;
    private final int[] partitionNodes;

    /**
    @param map the map of the leaf
    @param tree the nodes of the map as a tree
    @param polygon the polygon of the leaf (DoomBspLeafPolygons.getPolygon), empty for a leaf without area
    @param inLeaf the index of the leaf in DoomMap.getLeaves()
    */
    public DoomBspLeafBoundary(DoomMap map, DoomBspTree tree, ArrayList<Vector2Dd> polygon, int inLeaf)
    {
        leaf = inLeaf;
        corners = new ArrayList<Vector2Dd>(polygon);
        lineSegments = new int[corners.size()];
        partitionNodes = new int[corners.size()];
        for ( int i = 0; i < corners.size(); i++ ) {
            final Vector2Dd start = corners.get(i);
            final Vector2Dd end = corners.get((i + 1) % corners.size());
            lineSegments[i] = findLineSegment(map, start, end);
            partitionNodes[i] = lineSegments[i] == NO_LINE_SEGMENT ?
                findPartitionNode(tree, start, end) : DoomBspTree.NO_NODE;
        }
    }

    public int getLeaf()
    {
        return leaf;
    }

    public int getEdgeCount()
    {
        return corners.size();
    }

    public Vector2Dd getEdgeStart(int edge)
    {
        return corners.get(edge);
    }

    public Vector2Dd getEdgeEnd(int edge)
    {
        return corners.get((edge + 1) % corners.size());
    }

    public boolean isWall(int edge)
    {
        return lineSegments[edge] != NO_LINE_SEGMENT;
    }

    /**
    The line segment on whose line a wall lies, an index in DoomMap.getLineSegments(), or NO_LINE_SEGMENT for an opening
    */
    public int getEdgeLineSegment(int edge)
    {
        return lineSegments[edge];
    }

    /**
    The nearest node above the leaf on whose partition line an opening lies, or DoomBspTree.NO_NODE for a wall or an
    edge of the box of the map
    */
    public int getEdgePartitionNode(int edge)
    {
        return partitionNodes[edge];
    }

    /**
    The mean of the corners of the polygon, which is inside it, or the origin for a leaf without area
    */
    public Vector2Dd getCenter()
    {
        if ( corners.size() == 0 ) {
            return new Vector2Dd(0.0, 0.0);
        }
        double x = 0.0;
        double y = 0.0;
        for ( int i = 0; i < corners.size(); i++ ) {
            x += corners.get(i).x();
            y += corners.get(i).y();
        }
        return new Vector2Dd(x / corners.size(), y / corners.size());
    }

    private int findLineSegment(DoomMap map, Vector2Dd start, Vector2Dd end)
    {
        final DoomBspLeaf l = map.getLeaves().get(leaf);
        for ( int i = 0; i < l.getLineSegmentCount(); i++ ) {
            final int index = l.getFirstLineSegment() + i;
            if ( index >= map.getLineSegments().size() ) {
                break;
            }
            final DoomBspLineSegment seg = map.getLineSegments().get(index);
            final Vector2Di origin = map.getVertices().get(seg.getStartVertex());
            final Vector2Di direction = map.getVertices().get(seg.getEndVertex()).subtract(origin);
            if ( isOnLine(start, origin, direction) && isOnLine(end, origin, direction) ) {
                return index;
            }
        }
        return NO_LINE_SEGMENT;
    }

    private int findPartitionNode(DoomBspTree tree, Vector2Dd start, Vector2Dd end)
    {
        int node = tree.getLeafParent(leaf);
        for ( int steps = 0; node != DoomBspTree.NO_NODE && steps <= tree.getNumberOfNodes(); steps++ ) {
            final DoomBspNode n = tree.getNode(node);
            if ( isOnLine(start, n.getPartitionOrigin(), n.getPartitionDirection()) &&
                 isOnLine(end, n.getPartitionOrigin(), n.getPartitionDirection()) ) {
                return node;
            }
            node = tree.getParent(node);
        }
        return DoomBspTree.NO_NODE;
    }

    private static boolean isOnLine(Vector2Dd point, Vector2Di origin, Vector2Di direction)
    {
        final double length = Math.sqrt((double)direction.x() * direction.x() +
            (double)direction.y() * direction.y());
        if ( length == 0.0 ) {
            return false;
        }
        final double cross = direction.x() * (point.y() - origin.y()) - direction.y() * (point.x() - origin.x());
        return Math.abs(cross) / length <= ON_LINE;
    }
}
