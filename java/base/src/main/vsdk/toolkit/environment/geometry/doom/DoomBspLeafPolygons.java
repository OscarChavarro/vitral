package vsdk.toolkit.environment.geometry.doom;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Bounds2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.planarPolygonClipper.PlanarPolygonClipper;

/**
The floor of each leaf of a map, as a convex polygon in map units: the
region the BSP gives to the leaf (the bounds of the vertices of the map,
cut on the way from the root by the partition line of each node), cut by the
line of each of its line segments, whose right side faces the leaf.
The vertices go counterclockwise seen from above. A leaf that the cuts
leave without area has an empty polygon.

The WAD does not store these polygons: the engine draws floors and ceilings
column by column, and a polygon is what a mesh needs.
*/
public class DoomBspLeafPolygons
{
    // Distance, in map units, under which a point is on a line
    public static final double ON_LINE = 0.001;

    private final ArrayList<ArrayList<Vector2Dd>> polygons;

    public DoomBspLeafPolygons(DoomMap map)
    {
        polygons = new ArrayList<ArrayList<Vector2Dd>>();
        final ArrayList<Vector2Di> vertices = map.getVertices();
        for ( int i = 0; i < map.getLeaves().size(); i++ ) {
            polygons.add(new ArrayList<Vector2Dd>());
        }
        if ( vertices.size() == 0 || map.getLeaves().size() == 0 ) {
            return;
        }
        Vector2Di minimum = vertices.get(0);
        Vector2Di maximum = vertices.get(0);
        for ( int i = 1; i < vertices.size(); i++ ) {
            final Vector2Di vertex = vertices.get(i);
            minimum = new Vector2Di(vertex.x() < minimum.x() ? vertex.x() : minimum.x(),
                                    vertex.y() < minimum.y() ? vertex.y() : minimum.y());
            maximum = new Vector2Di(vertex.x() > maximum.x() ? vertex.x() : maximum.x(),
                                    vertex.y() > maximum.y() ? vertex.y() : maximum.y());
        }
        final ArrayList<Vector2Dd> bounds = boxPolygon(new Bounds2Di(minimum, maximum));
        // A map with a single leaf has no nodes
        if ( map.getNodes().size() == 0 ) {
            cutLeaf(map, 0, bounds);
            return;
        }
        cutNode(map, map.getNodes().size() - 1, bounds);
    }

    public int getPolygonCount()
    {
        return polygons.size();
    }

    /**
    The polygon of a leaf: an index in DoomMap.getLeaves()
    */
    public ArrayList<Vector2Dd> getPolygon(int leaf)
    {
        return polygons.get(leaf);
    }

    /**
    Gives each side of the node its part of the region, down to the leaves.
    The boxes of the node do not cut it: they hold the segs of each side, not its
    region.
    */
    private void cutNode(DoomMap map, int child, ArrayList<Vector2Dd> region)
    {
        if ( DoomBspNode.isLeaf(child) ) {
            cutLeaf(map, DoomBspNode.indexOf(child), region);
            return;
        }
        if ( child >= map.getNodes().size() ) {
            return;
        }
        final DoomBspNode node = map.getNodes().get(child);
        final Vector2Dd origin = new Vector2Dd(node.getPartitionOrigin().x(), node.getPartitionOrigin().y());
        final Vector2Dd direction = new Vector2Dd(node.getPartitionDirection().x(),
            node.getPartitionDirection().y());
        // The right side (0) is where the cross product of the direction and the point is negative
        cutNode(map, node.getRightChild(),
            PlanarPolygonClipper.clipToRightSide(region, origin, direction, ON_LINE));
        cutNode(map, node.getLeftChild(),
            PlanarPolygonClipper.clipToRightSide(region, origin, direction.multiply(-1.0), ON_LINE));
    }

    private void cutLeaf(DoomMap map, int leafIndex, ArrayList<Vector2Dd> region)
    {
        if ( leafIndex >= polygons.size() ) {
            return;
        }
        final DoomBspLeaf leaf = map.getLeaves().get(leafIndex);
        ArrayList<Vector2Dd> polygon = region;
        for ( int i = 0; i < leaf.getLineSegmentCount() && polygon.size() >= 3; i++ ) {
            final int index = leaf.getFirstLineSegment() + i;
            if ( index >= map.getLineSegments().size() ) {
                break;
            }
            final DoomBspLineSegment seg = map.getLineSegments().get(index);
            final Vector2Di start = map.getVertices().get(seg.getStartVertex());
            final Vector2Di end = map.getVertices().get(seg.getEndVertex());
            final Vector2Dd origin = new Vector2Dd(start.x(), start.y());
            polygon = PlanarPolygonClipper.clipToRightSide(polygon, origin,
                new Vector2Dd(end.x(), end.y()).subtract(origin), ON_LINE);
        }
        polygons.set(leafIndex, polygon.size() >= 3 ? new ArrayList<Vector2Dd>(polygon) :
            new ArrayList<Vector2Dd>());
    }

    private static ArrayList<Vector2Dd> boxPolygon(Bounds2Di box)
    {
        ArrayList<Vector2Dd> polygon = new ArrayList<Vector2Dd>();
        polygon.add(new Vector2Dd(box.getMinimum().x(), box.getMinimum().y()));
        polygon.add(new Vector2Dd(box.getMaximum().x(), box.getMinimum().y()));
        polygon.add(new Vector2Dd(box.getMaximum().x(), box.getMaximum().y()));
        polygon.add(new Vector2Dd(box.getMinimum().x(), box.getMaximum().y()));
        return polygon;
    }
}
