//= References:                                                             =
//= [FUCH1980] Fuchs, Henry; Kedem, Zvi M.; Naylor, Bruce F. "On Visible   =
//=     Surface Generation by a Priori Tree Structures", Computer Graphics  =
//=     14(3) (SIGGRAPH '80), 124-133, 1980. DOI: 10.1145/800250.807481.    =
//= [FUNK1998] Funkhouser, Thomas; Carlbom, Ingrid; Elko, Gary; Pingali,    =
//=     Gopal; Sondhi, Mohan; West, Jim. "A Beam Tracing Approach to        =
//=     Acoustic Modeling for Interactive Virtual Environments", SIGGRAPH   =
//=     98, 21-32, 1998. DOI: 10.1145/280814.280818.                        =

package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.convexPolygonClipper.ReentrantPolygonClipper;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;

/**
Divides a box with the planes of some convex polygons, until no polygon crosses
the inside of a cell ([FUCH1980]). The cells are all the space of the box: the
air, what is inside of the walls and what is out of them, as the spatial
subdivision of [FUNK1998].

Each part is divided by the plane of one of the polygons that cross it, the one
with the lowest cost: how many polygons it cuts, each one `splitWeight` times,
and how different are the counts of its two sides, less the polygons that are on
it, which are done. With the same cost, the plane of the first polygon wins, so
the same list gives always the same tree.

The tolerance is the one of `BinarySpacePartitionCell`. Polygons nearer than it
to one plane have the same one, and it is the plane of the largest of them,
because the one of a small polygon is less exact.
*/
public final class BinarySpacePartitionPolygonBuilder {
    /** The cost of a cut that makes few cells in buildings */
    public static final double DEFAULT_SPLIT_WEIGHT = 16;

    /** A polygon, or the part of it that is in a part of space */
    private static final class Fragment {
        private final int polygon;
        /// OWN
        private final ArrayList<Vector3Dd> corners;

        Fragment(int polygon, ArrayList<Vector3Dd> corners)
        {
            this.polygon = polygon;
            this.corners = corners;
        }

        int getPolygon()
        {
            return polygon;
        }

        ArrayList<Vector3Dd> getCorners()
        {
            return corners;
        }
    }

    /** A part of space that is or will be an element of the tree */
    private static final class Part {
        private final BinarySpacePartitionCell cell;
        private final int parentNode;
        private final int side;
        /** The ones that cross it */
        private final ArrayList<Fragment> inner;
        /** The ones on its walls */
        private final ArrayList<Fragment> border;

        /** @param parentNode -1 for the whole box */
        Part(BinarySpacePartitionCell cell, int parentNode, int side)
        {
            this.cell = cell;
            this.parentNode = parentNode;
            this.side = side;
            inner = new ArrayList<>();
            border = new ArrayList<>();
        }

        BinarySpacePartitionCell getCell()
        {
            return cell;
        }

        int getParentNode()
        {
            return parentNode;
        }

        int getSide()
        {
            return side;
        }

        ArrayList<Fragment> getInner()
        {
            return inner;
        }

        ArrayList<Fragment> getBorder()
        {
            return border;
        }
    }

    private static final int ON = 0;
    private static final int FRONT = 1;
    private static final int BACK = 2;
    private static final int BOTH = 3;
    /** Two normals are the same one when the sine of their angle is less than this */
    private static final double ANGLE_TOLERANCE = 1.0e-3;

    private final AxisAlignedBoundingBox domain;
    private final double tolerance;
    private final double splitWeight;
    private final ArrayList<InfinitePlane> planes;
    private final ArrayList<Integer> polygonPlanes;
    // For each node, in the order of their index
    private final ArrayList<Integer> nodePlanes;
    private final ArrayList<BinarySpacePartitionElement[]> nodeChildren;
    private final ArrayList<AxisAlignedBoundingBox> nodeBounds;
    private final ArrayList<AxisAlignedBoundingBox> leafBounds;
    private final ArrayList<ArrayList<Integer>> leafPolygons;

    private BinarySpacePartitionPolygonBuilder(AxisAlignedBoundingBox domain, double tolerance, double splitWeight)
    {
        this.domain = domain;
        this.tolerance = tolerance;
        this.splitWeight = splitWeight;
        planes = new ArrayList<>();
        polygonPlanes = new ArrayList<>();
        nodePlanes = new ArrayList<>();
        nodeChildren = new ArrayList<>();
        nodeBounds = new ArrayList<>();
        leafBounds = new ArrayList<>();
        leafPolygons = new ArrayList<>();
    }

    /**
    @param polygons convex and plane, inside of the domain; they can cross each
    other, and be one over the other
    @param domain the space that is divided, with its border out of all of them
    when what is around them has to be a cell
    @param tolerance a positive length
    @param splitWeight the cost of cutting a polygon; `DEFAULT_SPLIT_WEIGHT`
    @throws IllegalArgumentException if the tolerance is not positive, if the
    domain is thinner than it, or with the index of a polygon that has no area,
    is not plane, or goes out of the domain
    */
    /// BORROW: `polygons`: valid during the call.
    public static BinarySpacePartitionSubdivision build(ArrayList<ArrayList<Vector3Dd>> polygons,
        AxisAlignedBoundingBox domain, double tolerance, double splitWeight)
    {
        return new BinarySpacePartitionPolygonBuilder(domain, tolerance, splitWeight).build(polygons);
    }

    private BinarySpacePartitionSubdivision build(ArrayList<ArrayList<Vector3Dd>> polygons)
    {
        final Part whole = new Part(BinarySpacePartitionCell.ofBox(domain, tolerance), -1, 0);
        if ( whole.getCell().isEmpty() ) {
            throw new IllegalArgumentException("The domain of a subdivision is thinner than its tolerance");
        }
        findPlanes(polygons);
        for ( int i = 0; i < polygons.size(); i++ ) {
            whole.getInner().add(new Fragment(i, polygons.get(i)));
        }

        // The front of each node goes first, and then the nodes have the order of a walk
        final ArrayList<Part> pending = new ArrayList<>();
        pending.add(whole);
        while ( !pending.isEmpty() ) {
            divide(pending.remove(pending.size() - 1), pending);
        }
        return new BinarySpacePartitionSubdivision(makeTree(), tolerance, polygonPlanes, leafPolygons);
    }

    private BinarySpacePartitionTree makeTree()
    {
        final BinarySpacePartitionTree tree = new BinarySpacePartitionTree();
        for ( int i = 0; i < planes.size(); i++ ) {
            tree.addPlane(planes.get(i));
        }
        for ( int i = 0; i < nodePlanes.size(); i++ ) {
            tree.addNode(nodePlanes.get(i), nodeChildren.get(i)[0], nodeChildren.get(i)[1], nodeBounds.get(i));
        }
        for ( int i = 0; i < leafBounds.size(); i++ ) {
            tree.addLeaf(leafBounds.get(i));
        }
        tree.finish();
        return tree;
    }

    // Planes
    private static Vector3Dd doubleAreaOf(ArrayList<Vector3Dd> polygon)
    {
        Vector3Dd sum = new Vector3Dd();
        for ( int i = 2; i < polygon.size(); i++ ) {
            final Vector3Dd first = polygon.get(i - 1).subtract(polygon.get(0));
            sum = sum.add(first.crossProduct(polygon.get(i).subtract(polygon.get(0))));
        }
        return sum;
    }

    /** The plane through the middle of a polygon. Its first component that is not zero is positive */
    private static InfinitePlane planeOf(ArrayList<Vector3Dd> polygon, Vector3Dd doubleArea)
    {
        Vector3Dd normal = doubleArea.normalized();
        for ( int i = 0; i < 3; i++ ) {
            if ( Math.abs(normal.component(i)) > ANGLE_TOLERANCE ) {
                normal = normal.component(i) > 0 ? normal : normal.multiply(-1);
                break;
            }
        }
        Vector3Dd middle = new Vector3Dd();
        for ( int i = 0; i < polygon.size(); i++ ) {
            middle = middle.add(polygon.get(i));
        }
        return new InfinitePlane(normal, middle.multiply(1.0/polygon.size()));
    }

    private void findPlanes(ArrayList<ArrayList<Vector3Dd>> polygons)
    {
        final ArrayList<Integer> order = new ArrayList<>();
        final ArrayList<Vector3Dd> doubleAreas = new ArrayList<>();
        for ( int i = 0; i < polygons.size(); i++ ) {
            final Vector3Dd doubleArea = doubleAreaOf(polygons.get(i));
            if ( !(doubleArea.length() > tolerance*tolerance) ) {
                throw new IllegalArgumentException(String.format("The polygon %d has no area", i));
            }
            doubleAreas.add(doubleArea);
            order.add(i);
            polygonPlanes.add(-1);
        }
        // Stable: of the ones with the same area, the first one
        order.sort((first, second) -> Double.compare(
            doubleAreas.get(second).length(), doubleAreas.get(first).length()));
        for ( int i = 0; i < order.size(); i++ ) {
            final int polygon = order.get(i);
            polygonPlanes.set(polygon, findPlane(polygon, polygons.get(polygon), doubleAreas.get(polygon)));
        }
    }

    private int findPlane(int polygon, ArrayList<Vector3Dd> corners, Vector3Dd doubleArea)
    {
        final Vector3Dd normal = doubleArea.normalized();
        for ( int i = 0; i < planes.size(); i++ ) {
            if ( planes.get(i).getCoefficients().crossProduct(normal).length() < ANGLE_TOLERANCE &&
                 sideOf(corners, planes.get(i)) == ON ) {
                return i;
            }
        }
        final InfinitePlane plane = planeOf(corners, doubleArea);
        if ( sideOf(corners, plane) != ON ) {
            throw new IllegalArgumentException(String.format("The polygon %d is not plane", polygon));
        }
        for ( int i = 0; i < corners.size(); i++ ) {
            for ( int axis = 0; axis < 3; axis++ ) {
                if ( corners.get(i).component(axis) < domain.getMin().component(axis) - tolerance ||
                     corners.get(i).component(axis) > domain.getMax().component(axis) + tolerance ) {
                    throw new IllegalArgumentException(
                        String.format("The polygon %d goes out of the domain", polygon));
                }
            }
        }
        planes.add(plane);
        return planes.size() - 1;
    }

    /** `ON`, `FRONT` or `BACK` when all the corners are there, or `BOTH` */
    private int sideOf(ArrayList<Vector3Dd> corners, InfinitePlane plane)
    {
        final Vector3Dd normal = plane.getCoefficients();
        final double constant = plane.getConstantCoefficient();
        int sides = ON;
        for ( int i = 0; i < corners.size(); i++ ) {
            final double height = corners.get(i).dotProduct(normal) + constant;
            if ( height > tolerance ) {
                sides |= FRONT;
            }
            else if ( height < -tolerance ) {
                sides |= BACK;
            }
        }
        return sides;
    }

    // Division
    private void divide(Part part, ArrayList<Part> pending)
    {
        final ArrayList<Integer> candidates = new ArrayList<>();
        for ( int i = 0; i < part.getInner().size(); i++ ) {
            final int plane = polygonPlanes.get(part.getInner().get(i).getPolygon());
            if ( !candidates.contains(plane) ) {
                candidates.add(plane);
            }
        }
        while ( !candidates.isEmpty() ) {
            final int plane = takeBest(part, candidates);
            if ( !crosses(part.getCell(), planes.get(plane)) ) {
                continue;
            }
            final BinarySpacePartitionCell front = part.getCell().cut(planes.get(plane), plane, 0);
            final BinarySpacePartitionCell back = part.getCell().cut(planes.get(plane), plane, 1);
            if ( !front.isEmpty() && !back.isEmpty() ) {
                split(part, plane, front, back, pending);
                return;
            }
        }
        addLeaf(part);
    }

    /** The candidate of the lowest cost, which is not a candidate anymore */
    private int takeBest(Part part, ArrayList<Integer> candidates)
    {
        int best = 0;
        double leastCost = Double.MAX_VALUE;
        for ( int i = 0; i < candidates.size(); i++ ) {
            final double cost = costOf(part, candidates.get(i));
            if ( cost < leastCost ) {
                leastCost = cost;
                best = i;
            }
        }
        return candidates.remove(best);
    }

    private double costOf(Part part, int plane)
    {
        int cuts = 0;
        int done = 0;
        int difference = 0;
        for ( int i = 0; i < part.getInner().size(); i++ ) {
            final Fragment fragment = part.getInner().get(i);
            final int side = polygonPlanes.get(fragment.getPolygon()) == plane ? ON :
                sideOf(fragment.getCorners(), planes.get(plane));
            if ( side == ON ) {
                done++;
            }
            else if ( side == BOTH ) {
                cuts++;
            }
            else {
                difference += side == FRONT ? 1 : -1;
            }
        }
        return splitWeight*cuts + Math.abs(difference) - done;
    }

    private boolean crosses(BinarySpacePartitionCell cell, InfinitePlane plane)
    {
        int sides = ON;
        for ( int i = 0; i < cell.getWallCount(); i++ ) {
            sides |= sideOf(cell.getWallPolygon(i), plane);
        }
        return sides == BOTH;
    }

    private void split(Part part, int plane, BinarySpacePartitionCell front, BinarySpacePartitionCell back,
        ArrayList<Part> pending)
    {
        final int node = nodePlanes.size();
        setChild(part, BinarySpacePartitionElement.ofNode(node));
        nodePlanes.add(plane);
        nodeChildren.add(new BinarySpacePartitionElement[2]);
        nodeBounds.add(part.getCell().getBounds());

        final Part[] sides = {new Part(front, node, 0), new Part(back, node, 1)};
        for ( int i = 0; i < part.getInner().size(); i++ ) {
            final Fragment fragment = part.getInner().get(i);
            final boolean isOn = polygonPlanes.get(fragment.getPolygon()) == plane ||
                sideOf(fragment.getCorners(), planes.get(plane)) == ON;
            for ( int side = 0; side < 2; side++ ) {
                if ( isOn ) {
                    sides[side].getBorder().add(fragment);
                }
                else {
                    clip(fragment, planes.get(plane), side, sides[side].getInner());
                }
            }
        }
        for ( int i = 0; i < part.getBorder().size(); i++ ) {
            for ( int side = 0; side < 2; side++ ) {
                clip(part.getBorder().get(i), planes.get(plane), side, sides[side].getBorder());
            }
        }
        pending.add(sides[1]);
        pending.add(sides[0]);
    }

    /** Adds the part of a fragment at a side of a plane, when it has one */
    private void clip(Fragment fragment, InfinitePlane plane, int side, ArrayList<Fragment> result)
    {
        final int where = sideOf(fragment.getCorners(), plane);
        if ( where == (side == 0 ? FRONT : BACK) ) {
            result.add(fragment);
        }
        else if ( where == BOTH ) {
            final double sign = side == 0 ? -1 : 1;
            final ArrayList<Vector3Dd> corners = ReentrantPolygonClipper.clipToHalfSpace(fragment.getCorners(),
                plane.getCoefficients().multiply(sign), -sign*plane.getConstantCoefficient(), tolerance);
            if ( !corners.isEmpty() ) {
                result.add(new Fragment(fragment.getPolygon(), corners));
            }
        }
    }

    /** What still is inside of a leaf has a plane that only touches it, so it is on its walls */
    private void addLeaf(Part part)
    {
        setChild(part, BinarySpacePartitionElement.ofLeaf(leafBounds.size()));
        leafBounds.add(part.getCell().getBounds());
        final ArrayList<Integer> found = new ArrayList<>();
        addPolygons(part.getInner(), found);
        addPolygons(part.getBorder(), found);
        found.sort((first, second) -> Integer.compare(first, second));
        leafPolygons.add(found);
    }

    private static void addPolygons(ArrayList<Fragment> fragments, ArrayList<Integer> found)
    {
        for ( int i = 0; i < fragments.size(); i++ ) {
            if ( !found.contains(fragments.get(i).getPolygon()) ) {
                found.add(fragments.get(i).getPolygon());
            }
        }
    }

    private void setChild(Part part, BinarySpacePartitionElement child)
    {
        if ( part.getParentNode() >= 0 ) {
            nodeChildren.get(part.getParentNode())[part.getSide()] = child;
        }
    }
}
