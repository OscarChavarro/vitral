package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.spatialIndex.PrimitiveRayTest;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialIndexWorkspace;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialQueryMode;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialQueryResult;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;

/**
One query of a `BinarySpacePartitionSpatialIndex`: the way of a ray through the
leaves of its tree, and the hit accepted so far.

The planes are not exact for a ray, because its points and their distances are
rounded: near a plane, the ray is at both sides.
Mutable: it lives as long as its query.
*/
final class _BinarySpacePartitionRayWalk {
    /// BORROW: tree of the index.
    private final BinarySpacePartitionTree tree;
    /// BORROW: lists of the index.
    private final BinarySpacePartitionLeafObjects objects;
    /// BORROW: ray of the caller of the query.
    private final Ray ray;
    /// BORROW: exact test of the caller of the query.
    private final PrimitiveRayTest test;
    /// BORROW: workspace of the caller of the query.
    private final SpatialIndexWorkspace workspace;
    private final SpatialQueryMode mode;
    private final double minimumT;
    private double nearestT;
    private SpatialQueryResult result;

    _BinarySpacePartitionRayWalk(BinarySpacePartitionTree tree, BinarySpacePartitionLeafObjects objects,
        Ray ray, double minimumT, double maximumT, SpatialQueryMode mode, PrimitiveRayTest test,
        SpatialIndexWorkspace workspace)
    {
        this.tree = tree;
        this.objects = objects;
        this.ray = ray;
        this.test = test;
        this.workspace = workspace;
        this.mode = mode;
        this.minimumT = minimumT;
        nearestT = maximumT;
        result = new SpatialQueryResult();
    }

    /** @return true if the query ends: any hit is good, and there is one */
    boolean testPrimitive(int primitive)
    {
        final double[] hitT = new double[1];
        workspace.addPrimitiveTests(1);
        if ( !test.test(primitive, minimumT, nearestT, hitT) ) {
            return false;
        }
        nearestT = hitT[0];
        result = new SpatialQueryResult(primitive, hitT[0]);
        return mode == SpatialQueryMode.ANY_HIT;
    }

    private boolean testList(int list)
    {
        final int count = objects.getCount(list);
        for ( int i = 0; i < count; i++ ) {
            final int primitive = objects.getObject(list, i);
            if ( workspace.firstVisit(primitive) && testPrimitive(primitive) ) {
                return true;
            }
        }
        return false;
    }

    private static double sumOfSizes(Vector3Dd a, Vector3Dd b)
    {
        return Math.abs(a.x()*b.x()) + Math.abs(a.y()*b.y()) + Math.abs(a.z()*b.z());
    }

    SpatialQueryResult getResult()
    {
        return result;
    }

    /** The part of the ray from `entry` to `exit`, in the whole tree */
    void walk(double entry, double exit)
    {
        exit = Math.min(exit, nearestT);
        if ( exit < entry ) {
            return;
        }
        final BinarySpacePartitionElement root = tree.getRoot();
        if ( root.isNode() ) {
            walk(root.getIndex(), entry, exit);
        } else {
            testList(0);
        }
    }

    /**
    What is at a side of a node
    */
    private boolean walkSide(int node, int side, double entry, double exit)
    {
        final int list = objects.getList(node, side);
        return list == BinarySpacePartitionLeafObjects.NO_LIST ?
            walk(tree.getChild(BinarySpacePartitionElement.ofNode(node), side).getIndex(), entry, exit) :
            testList(list);
    }

    /**
    The part of the ray from `entry` to `exit`, in the branch of a node
    @return as `testPrimitive`
    */
    private boolean walk(int node, double entry, double exit)
    {
        final double ROUNDING = 1e-14;
        workspace.addNodeVisits(1);

        // The height over the plane is `atOrigin + slope*t`, and its error, `error + errorSlope*t`
        final InfinitePlane plane = tree.getPlaneOf(BinarySpacePartitionElement.ofNode(node));
        final Vector3Dd normal = plane.getCoefficients();
        final double atOrigin = normal.dotProduct(ray.getOrigin()) + plane.getConstantCoefficient();
        final double slope = normal.dotProduct(ray.getDirection());
        final double error = ROUNDING*(sumOfSizes(normal, ray.getOrigin()) +
            Math.abs(plane.getConstantCoefficient()));
        final double errorSlope = ROUNDING*sumOfSizes(normal, ray.getDirection());
        final double first = atOrigin + slope*entry;
        final double last = atOrigin + slope*exit;
        final double firstError = error + errorSlope*entry;
        final double lastError = error + errorSlope*exit;
        if ( first > firstError && last > lastError ) {
            return walkSide(node, 0, entry, exit);
        }
        if ( first < -firstError && last < -lastError ) {
            return walkSide(node, 1, entry, exit);
        }

        // Without a number for the crossing, as in a ray along the plane, each side has all the part
        final double crossing = -atOrigin/slope;
        final double margin = (error + errorSlope*Math.abs(crossing))/Math.abs(slope);
        final double nearExit = crossing + margin < exit ? Math.max(crossing + margin, entry) : exit;
        final double farEntry = crossing - margin > entry ? Math.min(crossing - margin, exit) : entry;
        final int nearSide = slope < 0 ? 0 : 1;
        if ( walkSide(node, nearSide, entry, nearExit) ) {
            return true;
        }
        // A hit at the entry can still be the one that the test prefers
        final double farExit = Math.min(exit, nearestT);
        return farEntry <= farExit && walkSide(node, 1 - nearSide, farEntry, farExit);
    }
}
