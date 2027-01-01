package vsdk.toolkit.environment.geometry.doom;

import vsdk.toolkit.mathCore.linealAlgebra.Bounds2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.convexPolygonClipper.ConvexWindowPolygonClipper;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.convexPolygonClipper.HomogeneousHalfSpace;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.convexPolygonClipper.PolygonVertex;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.convexPolygonClipper.ScreenPolygon;

/**
The part of the partition line of a node of the BSP (`DoomBspNode`) that is
inside a rectangular window of the XY plane, such as the box of the vertices
of its map (`DoomMap.calculateVertexBounds`): the line through
`partitionOrigin` in the direction of `partitionDirection` is infinite, so it
is drawn only inside the window.

`clip` takes a segment of the line longer than the window, as a polygon of two
vertices that goes and comes back, and clips it with ConvexWindowPolygonClipper
against the four half planes of the window, in homogeneous coordinates
(x, y, 0, 1). The ends of the part are the first and the last vertex of the
result along the direction, so `start` to `end` keeps the direction of the
partition.
*/
public class DoomBspPartitionLine
{
    private static final long MASK = ScreenPolygon.attributeBit(PolygonVertex.SX) |
        ScreenPolygon.attributeBit(PolygonVertex.SY) | ScreenPolygon.attributeBit(PolygonVertex.SW);

    private final Vector2Dd start;
    private final Vector2Dd end;

    public DoomBspPartitionLine(Vector2Dd inStart, Vector2Dd inEnd)
    {
        start = inStart;
        end = inEnd;
    }

    public Vector2Dd getStart()
    {
        return start;
    }

    public Vector2Dd getEnd()
    {
        return end;
    }

    /**
    @param node the node whose partition line is clipped
    @param window the rectangle that keeps the part of the line, its sides included
    @return the part of the line inside the window, or null when the line does not touch the window or the node has
    no direction
    */
    /// OWN (return): new object; the caller holds it.
    public static DoomBspPartitionLine clip(DoomBspNode node, Bounds2Di window)
    {
        final Vector2Di origin = node.getPartitionOrigin();
        final Vector2Di direction = node.getPartitionDirection();
        final double length = Math.hypot(direction.x(), direction.y());
        if ( length == 0.0 ) {
            return null;
        }
        final Vector2Dd unit = new Vector2Dd(direction.x() / length, direction.y() / length);
        final Vector2Di minimum = window.getMinimum();
        final Vector2Di maximum = window.getMaximum();
        // Every point of the window projects on the line nearer to the origin than this
        final double reach = Math.hypot((minimum.x() + maximum.x()) / 2.0 - origin.x(),
            (minimum.y() + maximum.y()) / 2.0 - origin.y()) +
            Math.hypot(maximum.x() - minimum.x(), maximum.y() - minimum.y()) + 1.0;

        final PolygonVertex[] ends = new PolygonVertex[] {
            vertexAt(origin.x() - reach * unit.x(), origin.y() - reach * unit.y()),
            vertexAt(origin.x() + reach * unit.x(), origin.y() + reach * unit.y())
        };
        final HomogeneousHalfSpace[] sides = new HomogeneousHalfSpace[] {
            new HomogeneousHalfSpace(-1.0, 0.0, 0.0, minimum.x()),
            new HomogeneousHalfSpace(1.0, 0.0, 0.0, -maximum.x()),
            new HomogeneousHalfSpace(0.0, -1.0, 0.0, minimum.y()),
            new HomogeneousHalfSpace(0.0, 1.0, 0.0, -maximum.y())
        };
        final ScreenPolygon clipped =
            ConvexWindowPolygonClipper.clipToHalfSpaces(new ScreenPolygon(2, MASK, ends), sides, sides.length);
        if ( clipped.getNumberOfVertices() == 0 ) {
            return null;
        }

        Vector2Dd first = null;
        Vector2Dd last = null;
        double firstDistance = Double.POSITIVE_INFINITY;
        double lastDistance = Double.NEGATIVE_INFINITY;
        for ( int i = 0; i < clipped.getNumberOfVertices(); i++ ) {
            final PolygonVertex vertex = clipped.getVertex(i);
            final Vector2Dd point = new Vector2Dd(vertex.getSx() / vertex.getSw(), vertex.getSy() / vertex.getSw());
            final double distance = (point.x() - origin.x()) * unit.x() + (point.y() - origin.y()) * unit.y();
            if ( distance < firstDistance ) {
                firstDistance = distance;
                first = point;
            }
            if ( distance > lastDistance ) {
                lastDistance = distance;
                last = point;
            }
        }
        return new DoomBspPartitionLine(first, last);
    }

    private static PolygonVertex vertexAt(double x, double y)
    {
        return new PolygonVertex(x, y, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0);
    }
}
