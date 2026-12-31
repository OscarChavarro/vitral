package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;

/**
The convex polyhedron of a part of a `BinarySpacePartitionTree`: what the
planes of a branch leave of the box of its root. The tree has it only
implicitly, and the program makes it when it needs it.

Each wall is a convex polygon, with its corners counterclockwise for who looks
from out of the cell, and the index of the plane of the tree that made it, or
`NO_PLANE` if it is a side of the box.

The tolerance is a length, in the units of the scene. What is nearer than it to
a plane is on the plane, so a plane that only touches a cell does not cut it, and
a wall that is thinner disappears. A cell that is thinner is empty.
Immutable value.
*/
public final class BinarySpacePartitionCell {
    /** The plane of the walls that are of the box */
    public static final int NO_PLANE = -1;

    private final double tolerance;
    private final ArrayList<_BinarySpacePartitionWall> walls;

    private BinarySpacePartitionCell(double tolerance)
    {
        if ( !(tolerance > 0) ) {
            throw new IllegalArgumentException("The tolerance of a cell is a positive length");
        }
        this.tolerance = tolerance;
        walls = new ArrayList<>();
    }

    private static double lengthOfNormal(InfinitePlane plane)
    {
        final double length = plane.getCoefficients().length();
        if ( !(length > 0) ) {
            throw new IllegalArgumentException("A plane without a normal does not divide a cell");
        }
        return length;
    }

    /** @throws IllegalArgumentException if the tolerance is not positive, as the next one */
    public static BinarySpacePartitionCell ofBox(AxisAlignedBoundingBox box, double tolerance)
    {
        final BinarySpacePartitionCell cell = new BinarySpacePartitionCell(tolerance);
        if ( box.extent(0) <= tolerance || box.extent(1) <= tolerance || box.extent(2) <= tolerance ) {
            return cell;
        }
        final Vector3Dd[] ends = {box.getMin(), box.getMax()};
        for ( int i = 0; i < 6; i++ ) {
            final int axis = i / 2;
            final int across = (axis + 1) % 3;
            final int up = (axis + 2) % 3;
            final int end = i % 2;
            final ArrayList<Vector3Dd> polygon = new ArrayList<>(4);
            for ( int k = 0; k < 4; k++ ) {
                // The other way around in the minimum, which is seen from its other side
                final int corner = end == 0 ? 3 - k : k;
                final int isAcross = corner == 1 || corner == 2 ? 1 : 0;
                final int isUp = corner >= 2 ? 1 : 0;
                polygon.add(ends[end].withComponent(across, ends[isAcross].component(across))
                    .withComponent(up, ends[isUp].component(up)));
            }
            final double sign = end == 0 ? -1 : 1;
            cell.walls.add(new _BinarySpacePartitionWall(new Vector3Dd().withComponent(axis, sign),
                sign*ends[end].component(axis), NO_PLANE, polygon));
        }
        return cell;
    }

    /**
    What the branch from the root to a node or to a leaf leaves of the box of
    that root. A leaf that several nodes share is not a convex cell: this is the
    part of its parent, and `cut` gives the one of any other node.
    */
    public static BinarySpacePartitionCell ofElement(BinarySpacePartitionTree tree,
        BinarySpacePartitionElement element, double tolerance)
    {
        // From the element to the root
        final ArrayList<BinarySpacePartitionElement> path = new ArrayList<>();
        path.add(element);
        for ( BinarySpacePartitionElement node = tree.getParent(element); !node.isNone();
              node = tree.getParent(node) ) {
            path.add(node);
        }
        BinarySpacePartitionCell cell = ofBox(tree.getBounds(path.get(path.size() - 1)), tolerance);
        for ( int i = path.size() - 1; i > 0; i-- ) {
            cell = cell.cut(tree, path.get(i), tree.getChild(path.get(i), 0).equals(path.get(i - 1)) ? 0 : 1);
        }
        return cell;
    }

    /**
    The part of this cell that is at a side of the plane of a node
    @param side 0 for the front of the plane, 1 for its back
    @throws IllegalArgumentException if the plane has no normal, as the next one
    */
    public BinarySpacePartitionCell cut(BinarySpacePartitionTree tree, BinarySpacePartitionElement node, int side)
    {
        final InfinitePlane plane = tree.getPlaneOf(node);
        // The new wall looks to the side that goes away
        final double scale = (side == 0 ? -1 : 1)/lengthOfNormal(plane);
        return cut(plane.getCoefficients().multiply(scale), -scale*plane.getConstantCoefficient(),
            tree.getPlaneIndexOf(node));
    }

    /**
    If a corner is out of the half-space `normal . p <= distance`
    */
    private boolean goesOver(Vector3Dd normal, double distance)
    {
        for ( int i = 0; i < walls.size(); i++ ) {
            final ArrayList<Vector3Dd> polygon = walls.get(i).getPolygon();
            for ( int k = 0; k < polygon.size(); k++ ) {
                if ( polygon.get(k).dotProduct(normal) > distance + tolerance ) {
                    return true;
                }
            }
        }
        return false;
    }

    /**
    The part where `normal . p <= distance`
    */
    private BinarySpacePartitionCell cut(Vector3Dd normal, double distance, int planeIndex)
    {
        if ( !goesOver(normal, distance) ) {
            return this;
        }
        final BinarySpacePartitionCell part = new BinarySpacePartitionCell(tolerance);
        for ( int i = 0; i < walls.size(); i++ ) {
            final _BinarySpacePartitionWall wall = walls.get(i);
            final ArrayList<Vector3Dd> polygon = clip(wall.getPolygon(), normal, distance);
            if ( !polygon.isEmpty() ) {
                part.walls.add(new _BinarySpacePartitionWall(wall.getNormal(), wall.getDistance(),
                    wall.getPlaneIndex(), polygon));
            }
        }
        if ( !part.walls.isEmpty() ) {
            final ArrayList<Vector3Dd> section = getSection(normal, distance);
            if ( !section.isEmpty() ) {
                part.walls.add(new _BinarySpacePartitionWall(normal, distance, planeIndex, section));
            }
        }
        // Less than a tetrahedron does not close any space
        if ( part.walls.size() < 4 ) {
            part.walls.clear();
        }
        return part;
    }

    /**
    The part of a plane that is inside, counterclockwise for who looks at its
    front. It has no corners if the plane does not enter the cell
    */
    public ArrayList<Vector3Dd> getSection(InfinitePlane plane)
    {
        final double scale = 1/lengthOfNormal(plane);
        return getSection(plane.getCoefficients().multiply(scale), -scale*plane.getConstantCoefficient());
    }

    /**
    A square over the plane, larger than the cell, that all the walls cut
    */
    private ArrayList<Vector3Dd> getSection(Vector3Dd normal, double distance)
    {
        ArrayList<Vector3Dd> polygon = new ArrayList<>(4);
        if ( isEmpty() ) {
            return polygon;
        }
        final AxisAlignedBoundingBox bounds = getBounds();
        final Vector3Dd center = bounds.centroid();
        final Vector3Dd middle = center.subtract(normal.multiply(center.dotProduct(normal) - distance));
        int axis = 0;  // The one that is the farthest from the normal
        for ( int i = 1; i < 3; i++ ) {
            if ( Math.abs(normal.component(i)) < Math.abs(normal.component(axis)) ) {
                axis = i;
            }
        }
        final Vector3Dd across = new Vector3Dd().withComponent(axis, 1).crossProduct(normal).normalizedFast()
            .multiply(2*bounds.getMin().distance(bounds.getMax()));
        final Vector3Dd up = normal.crossProduct(across);
        polygon.add(middle.subtract(across).subtract(up));
        polygon.add(middle.add(across).subtract(up));
        polygon.add(middle.add(across).add(up));
        polygon.add(middle.subtract(across).add(up));
        for ( int i = 0; i < walls.size() && !polygon.isEmpty(); i++ ) {
            polygon = clip(polygon, walls.get(i).getNormal(), walls.get(i).getDistance());
        }
        return polygon;
    }

    /**
    The part of a convex polygon where `normal . p <= distance`, without corners if
    it is too thin
    */
    private ArrayList<Vector3Dd> clip(ArrayList<Vector3Dd> polygon, Vector3Dd normal, double distance)
    {
        final ArrayList<Vector3Dd> kept = new ArrayList<>(polygon.size() + 1);
        for ( int i = 0; i < polygon.size(); i++ ) {
            final Vector3Dd corner = polygon.get(i);
            final Vector3Dd next = polygon.get((i + 1) % polygon.size());
            final double height = corner.dotProduct(normal) - distance;
            final double nextHeight = next.dotProduct(normal) - distance;
            final boolean isInside = height <= tolerance;
            if ( isInside ) {
                kept.add(corner);
            }
            // An edge that ends on the plane has its corner already
            if ( isInside != (nextHeight <= tolerance) && Math.min(height, nextHeight) < -tolerance ) {
                kept.add(corner.add(next.subtract(corner).multiply(height/(height - nextHeight))));
            }
        }
        final ArrayList<Vector3Dd> corners = new ArrayList<>(kept.size());
        for ( int i = 0; i < kept.size(); i++ ) {
            if ( kept.get(i).distance(kept.get((i + 1) % kept.size())) > tolerance ) {
                corners.add(kept.get(i));
            }
        }
        if ( corners.size() < 3 || isThin(corners) ) {
            corners.clear();
        }
        return corners;
    }

    private boolean isThin(ArrayList<Vector3Dd> polygon)
    {
        Vector3Dd doubleArea = new Vector3Dd();
        double longest = 0;
        for ( int i = 0; i < polygon.size(); i++ ) {
            final Vector3Dd corner = polygon.get(i).subtract(polygon.get(0));
            final Vector3Dd next = polygon.get((i + 1) % polygon.size()).subtract(polygon.get(0));
            doubleArea = doubleArea.add(corner.crossProduct(next));
            longest = Math.max(longest, corner.distance(next));
        }
        return doubleArea.length() <= 2*tolerance*longest;
    }

    public boolean isEmpty()
    {
        return walls.isEmpty();
    }

    public int getWallCount()
    {
        return walls.size();
    }

    /** The unit normal of a wall, to out of the cell */
    public Vector3Dd getWallNormal(int wall)
    {
        return walls.get(wall).getNormal();
    }

    public int getWallPlaneIndex(int wall)
    {
        return walls.get(wall).getPlaneIndex();
    }

    /** The polygon of the cell itself: only to be read */
    public ArrayList<Vector3Dd> getWallPolygon(int wall)
    {
        return walls.get(wall).getPolygon();
    }

    /** The box around it, or `AxisAlignedBoundingBox.empty()` if it is empty */
    public AxisAlignedBoundingBox getBounds()
    {
        AxisAlignedBoundingBox bounds = AxisAlignedBoundingBox.empty();
        for ( int i = 0; i < walls.size(); i++ ) {
            final ArrayList<Vector3Dd> polygon = walls.get(i).getPolygon();
            for ( int k = 0; k < polygon.size(); k++ ) {
                bounds = bounds.expandedBy(polygon.get(k));
            }
        }
        return bounds;
    }

    public double getVolume()
    {
        double volume = 0;
        // The pyramids from the center of the box to each wall
        final Vector3Dd center = getBounds().centroid();
        for ( int i = 0; i < walls.size(); i++ ) {
            final ArrayList<Vector3Dd> polygon = walls.get(i).getPolygon();
            final Vector3Dd first = polygon.get(0).subtract(center);
            for ( int k = 1; k + 1 < polygon.size(); k++ ) {
                volume += first.dotProduct(polygon.get(k).subtract(center)
                    .crossProduct(polygon.get(k + 1).subtract(center)))/6;
            }
        }
        return volume;
    }
}
