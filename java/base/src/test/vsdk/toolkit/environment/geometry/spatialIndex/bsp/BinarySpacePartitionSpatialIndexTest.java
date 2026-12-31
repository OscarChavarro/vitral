package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import java.util.ArrayList;
import java.util.Random;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.spatialIndex.LinearSpatialIndex;
import vsdk.toolkit.environment.geometry.spatialIndex.PrimitiveRayTest;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialIndex;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialIndexWorkspace;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialQueryMode;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialQueryResult;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectGe;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectLe;
import static vsdk.toolkit.GTestAssertions.expectLt;
import static vsdk.toolkit.GTestAssertions.expectNe;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionSpatialIndexTest.cpp`;
each test method has the name of its cpp test, except the one of the flat boxes on a plane and
the one of the boxes that are empty in one axis.
*/
class BinarySpacePartitionSpatialIndexTest
{
    private static final AxisAlignedBoundingBox BOX =
        new AxisAlignedBoundingBox(new Vector3Dd(-8, -8, -8), new Vector3Dd(8, 8, 8));
    private static final double INFINITE = Double.POSITIVE_INFINITY;

    private static BinarySpacePartitionElement node(int index)
    {
        return BinarySpacePartitionElement.ofNode(index);
    }

    private static BinarySpacePartitionElement leaf(int index)
    {
        return BinarySpacePartitionElement.ofLeaf(index);
    }

    /* Balls, and flat rectangles across an axis, which can be on the planes of a tree */
    private static final class Scene
    {
        private final ArrayList<Vector3Dd> places = new ArrayList<>();
        private final ArrayList<Double> radii = new ArrayList<>();
        // The axis across a rectangle, or -1 for a ball
        private final ArrayList<Integer> axes = new ArrayList<>();
        private final ArrayList<Double> boxes = new ArrayList<>();

        void add(Vector3Dd place, double radius, int axis)
        {
            places.add(place);
            radii.add(radius);
            axes.add(axis);
            for ( int k = 0; k < 6; k++ ) {
                final double size = k%3 == axis ? 0 : radius;
                boxes.add(place.component(k%3) + (k < 3 ? -size : size) + (k < 3 ? -1e-9 : 1e-9));
            }
        }

        int getCount()
        {
            return places.size();
        }

        ArrayList<Double> getBoxes()
        {
            return boxes;
        }

        /* The first place where a ray crosses an object, from `minimumT` */
        boolean cross(int object, Ray ray, double minimumT, double[] tRef)
        {
            final Vector3Dd way = ray.getOrigin().subtract(places.get(object));
            final Vector3Dd direction = ray.getDirection();
            final double radius = radii.get(object);
            final int axis = axes.get(object);
            if ( axis >= 0 ) {
                if ( direction.component(axis) == 0 ) {
                    return false;
                }
                tRef[0] = -way.component(axis)/direction.component(axis);
                final Vector3Dd point = way.add(direction.multiply(tRef[0]));
                return tRef[0] >= minimumT && Math.abs(point.component((axis + 1)%3)) <= radius &&
                    Math.abs(point.component((axis + 2)%3)) <= radius;
            }
            final double a = direction.dotProduct(direction);
            final double b = way.dotProduct(direction);
            final double discriminant = b*b - a*(way.dotProduct(way) - radius*radius);
            if ( discriminant < 0 || a == 0 ) {
                return false;
            }
            final double half = Math.sqrt(discriminant);
            tRef[0] = (-b - half)/a >= minimumT ? (-b - half)/a : (-b + half)/a;
            return tRef[0] >= minimumT;
        }
    }

    /* The one with the lowest number wins when several are at the same distance */
    private static final class SceneTest implements PrimitiveRayTest
    {
        private final Scene scene;
        private final Ray ray;
        private int accepted;
        private final ArrayList<Integer> tested = new ArrayList<>();

        SceneTest(Scene scene, Ray ray)
        {
            this.scene = scene;
            this.ray = ray;
            accepted = -1;
        }

        ArrayList<Integer> getTested()
        {
            return tested;
        }

        @Override
        public boolean test(int primitive, double minimumT, double maximumT, double[] hitTRef)
        {
            tested.add(primitive);
            final double[] t = new double[1];
            if ( !scene.cross(primitive, ray, minimumT, t) || t[0] > maximumT ||
                 (t[0] == maximumT && accepted >= 0 && primitive > accepted) ) {
                return false;
            }
            accepted = primitive;
            hitTRef[0] = t[0];
            return true;
        }
    }

    private static double coordinate(Random random)
    {
        return 16*random.nextDouble() - 8;
    }

    private static Vector3Dd randomPoint(Random random)
    {
        return new Vector3Dd(coordinate(random), coordinate(random), coordinate(random));
    }

    private static Vector3Dd wholePoint(Random random)
    {
        return new Vector3Dd(random.nextInt(17) - 8, random.nextInt(17) - 8, random.nextInt(17) - 8);
    }

    private static void fill(Scene scene, Random random, int count)
    {
        for ( int i = 0; i < count; i++ ) {
            if ( i%2 == 0 ) {
                scene.add(randomPoint(random), 0.2 + random.nextDouble(), -1);
            } else {
                scene.add(wholePoint(random), 1 + random.nextInt(2), random.nextInt(3));
            }
        }
    }

    /* Half of the planes are across an axis at a whole number, where the rectangles are. Two branches share a leaf */
    private static void buildRandomTree(BinarySpacePartitionTree tree, Random random)
    {
        final int NODES = 63;
        for ( int i = 0; i < NODES; i++ ) {
            final boolean isAcross = i%2 == 0;
            tree.addPlane(new InfinitePlane(isAcross ?
                new Vector3Dd().withComponent(random.nextInt(3), i%4 == 0 ? 1 : -1) : randomPoint(random),
                isAcross ? wholePoint(random) : randomPoint(random)));
            final int child = 2*i + 1;
            tree.addNode(i, child < NODES ? node(child) : leaf(child == 2*NODES - 1 ? 0 : child - NODES),
                child < NODES ? node(child + 1) : leaf(child + 1 == 2*NODES ? 0 : child + 1 - NODES), BOX);
        }
        for ( int i = 0; i <= NODES; i++ ) {
            tree.addLeaf(BOX);
        }
        tree.finish();
    }

    /* In any direction, or along the axes and the planes, from out of the scene or from inside */
    private static Ray randomRay(Random random)
    {
        final int kind = random.nextInt(4);
        if ( kind == 0 ) {
            return Ray.fromAffine(wholePoint(random),
                new Vector3Dd().withComponent(random.nextInt(3), random.nextInt(2)*2 - 1));
        }
        if ( kind == 1 ) {
            return Ray.fromAffine(wholePoint(random), wholePoint(random).subtract(wholePoint(random)));
        }
        return Ray.fromAffine(randomPoint(random).multiply(kind == 2 ? 1 : 3), randomPoint(random));
    }

    private static void expectAnswersOfLinearIndex(Scene scene, SpatialIndex index, Random random,
        long[] testsRef)
    {
        // 1. Arrange
        final LinearSpatialIndex linear = new LinearSpatialIndex(scene.getCount());
        final SpatialIndexWorkspace linearWorkspace = new SpatialIndexWorkspace(linear.getWorkspaceSize());
        final SpatialIndexWorkspace workspace = new SpatialIndexWorkspace(index.getWorkspaceSize());
        expectEq(scene.getCount(), index.getNumberOfPrimitives());
        int hits = 0;
        final int RAYS = 1000;
        for ( int i = 0; i < RAYS; i++ ) {
            final Ray ray = randomRay(random);
            final double minimumT = i%3 == 0 ? 0.25 : 0;
            final double maximumT = i%5 == 0 ? 1.5 : i%5 == 1 ? 1e30 : INFINITE;
            final SceneTest linearTest = new SceneTest(scene, ray);
            final SceneTest closestTest = new SceneTest(scene, ray);
            final SceneTest anyTest = new SceneTest(scene, ray);

            // 2. Action
            final SpatialQueryResult expected = linear.query(ray, minimumT, maximumT, SpatialQueryMode.CLOSEST_HIT,
                linearTest, linearWorkspace);
            final SpatialQueryResult closest = index.query(ray, minimumT, maximumT, SpatialQueryMode.CLOSEST_HIT,
                closestTest, workspace);
            final SpatialQueryResult any = index.query(ray, minimumT, maximumT, SpatialQueryMode.ANY_HIT, anyTest,
                workspace);

            // 3. Assert
            expectEq(expected.getPrimitive(), closest.getPrimitive(), "ray " + i);
            expectEq(expected.hasHit(), any.hasHit(), "ray " + i);
            if ( expected.hasHit() ) {
                hits++;
                expectEq(expected.getParameter(), closest.getParameter());
                expectGe(any.getParameter(), expected.getParameter());
            }
            final ArrayList<Boolean> isTested = new ArrayList<>(scene.getCount());
            for ( int k = 0; k < scene.getCount(); k++ ) {
                isTested.add(false);
            }
            for ( int k = 0; k < closestTest.getTested().size(); k++ ) {
                expectFalse(isTested.get(closestTest.getTested().get(k)), "a primitive is tested twice");
                isTested.set(closestTest.getTested().get(k), true);
            }
        }
        expectGt(hits, RAYS/10);
        testsRef[0] += workspace.getPrimitiveTests();
        expectGt(workspace.getNodeVisits(), 0);
    }

    @Test
    void given_aTreeOfTheProgram_when_raysAreAsked_then_itAnswersAsTheLinearIndex()
    {
        final long[] tests = {0};
        for ( int seed = 0; seed < 20; seed++ ) {
            final Random random = new Random(seed);
            final Scene scene = new Scene();
            fill(scene, random, 200);
            final BinarySpacePartitionTree tree = new BinarySpacePartitionTree();
            buildRandomTree(tree, random);
            final BinarySpacePartitionSpatialIndex index =
                new BinarySpacePartitionSpatialIndex(tree, scene.getBoxes(), new ArrayList<>());
            expectTrue(tree == index.getTree());
            expectAnswersOfLinearIndex(scene, index, random, tests);
        }
        // 2 queries, 1000 rays, 200 objects and 20 scenes: it does not test half of them
        expectLt(tests[0], 2L*1000*200*20/2);
    }

    @Test
    void given_aTreeMadeForTheBoxes_when_raysAreAsked_then_itAnswersAsTheLinearIndex()
    {
        final long[] tests = {0};
        for ( int seed = 0; seed < 20; seed++ ) {
            final Random random = new Random(seed);
            final Scene scene = new Scene();
            fill(scene, random, 200);
            final BinarySpacePartitionSpatialIndex index =
                new BinarySpacePartitionSpatialIndex(scene.getBoxes(), new ArrayList<>(), 1 + seed%5);
            expectAnswersOfLinearIndex(scene, index, random, tests);
        }
        // It tests less than one of each ten
        expectLt(tests[0], 2L*1000*200*20/10);
    }

    @Test
    void given_someObjectsWithoutABox_when_raysAreAsked_then_theyAreTestedFirst()
    {
        // 1. Arrange
        final Random random = new Random(7);
        final Scene scene = new Scene();
        fill(scene, random, 60);
        final ArrayList<Integer> unbounded = new ArrayList<>();
        unbounded.add(5);
        unbounded.add(3);
        unbounded.add(5);
        unbounded.add(-1);
        unbounded.add(60);
        final BinarySpacePartitionSpatialIndex index =
            new BinarySpacePartitionSpatialIndex(scene.getBoxes(), unbounded);
        final SpatialIndexWorkspace workspace = new SpatialIndexWorkspace(index.getWorkspaceSize());
        final Ray away = Ray.fromAffine(new Vector3Dd(100, 100, 100), new Vector3Dd(1, 0, 0));
        final SceneTest test = new SceneTest(scene, away);

        // 2. Action
        final SpatialQueryResult result = index.query(away, 0, INFINITE, SpatialQueryMode.CLOSEST_HIT, test, workspace);

        // 3. Assert: only them, once
        expectFalse(result.hasHit());
        expectEq(2, test.getTested().size());
        expectEq(5, test.getTested().get(0));
        expectEq(3, test.getTested().get(1));
        for ( int i = 0; i < index.getTree().getLeafCount(); i++ ) {
            for ( int k = 0; k < index.getObjects().getCount(i); k++ ) {
                expectNe(5, index.getObjects().getObject(i, k));
                expectNe(3, index.getObjects().getObject(i, k));
            }
        }
        final long[] tests = {0};
        expectAnswersOfLinearIndex(scene, index, random, tests);
    }

    @Test
    void given_aHitOnAnObjectWithoutABox_when_anyHitIsGood_then_theQueryEnds()
    {
        final Scene scene = new Scene();
        scene.add(new Vector3Dd(4, 0, 0), 1, -1);
        scene.add(new Vector3Dd(2, 0, 0), 1, -1);
        final ArrayList<Integer> unbounded = new ArrayList<>();
        unbounded.add(0);
        final BinarySpacePartitionSpatialIndex index =
            new BinarySpacePartitionSpatialIndex(scene.getBoxes(), unbounded);
        final SpatialIndexWorkspace workspace = new SpatialIndexWorkspace(index.getWorkspaceSize());
        final Ray ray = Ray.fromAffine(new Vector3Dd(), new Vector3Dd(1, 0, 0));
        final SceneTest anyTest = new SceneTest(scene, ray);
        final SceneTest closestTest = new SceneTest(scene, ray);

        expectEq(0, index.query(ray, 0, 100, SpatialQueryMode.ANY_HIT, anyTest, workspace).getPrimitive());
        expectEq(1, anyTest.getTested().size());
        expectEq(1, index.query(ray, 0, 100, SpatialQueryMode.CLOSEST_HIT, closestTest, workspace).getPrimitive());
    }

    @Test
    void given_aRowOfBalls_when_theClosestIsFound_then_theOnesBehindAreNotTested()
    {
        final Scene scene = new Scene();
        for ( int i = 0; i < 64; i++ ) {
            scene.add(new Vector3Dd(4*i, 0, 0), 1, -1);
        }
        final BinarySpacePartitionSpatialIndex index =
            new BinarySpacePartitionSpatialIndex(scene.getBoxes(), new ArrayList<>());
        final SpatialIndexWorkspace workspace = new SpatialIndexWorkspace(index.getWorkspaceSize());
        final Ray ray = Ray.fromAffine(new Vector3Dd(-10, 0, 0), new Vector3Dd(1, 0, 0));
        final SceneTest test = new SceneTest(scene, ray);

        final SpatialQueryResult result = index.query(ray, 0, INFINITE, SpatialQueryMode.CLOSEST_HIT, test, workspace);

        expectEq(0, result.getPrimitive());
        expectEq(9, result.getParameter());
        expectLe(test.getTested().size(), BinarySpacePartitionSpatialIndex.DEFAULT_MAXIMUM_LEAF_SIZE);
    }

    @Test
    void given_noObjects_when_aRayIsAsked_then_thereIsNoHit()
    {
        final Scene scene = new Scene();
        final BinarySpacePartitionSpatialIndex index =
            new BinarySpacePartitionSpatialIndex(scene.getBoxes(), new ArrayList<>());
        final SpatialIndexWorkspace workspace = new SpatialIndexWorkspace(index.getWorkspaceSize());
        final Ray ray = Ray.fromAffine(new Vector3Dd(), new Vector3Dd(1, 0, 0));
        final SceneTest test = new SceneTest(scene, ray);

        expectFalse(index.query(ray, 0, INFINITE, SpatialQueryMode.CLOSEST_HIT, test, workspace).hasHit());
        expectEq(0, index.getNumberOfPrimitives());
        expectEq(1, index.getTree().getLeafCount());
    }

    @Test
    void given_equalObjects_when_theTreeIsMade_then_itEnds()
    {
        final Scene scene = new Scene();
        for ( int i = 0; i < 100; i++ ) {
            scene.add(new Vector3Dd(1, 2, 3), 1, -1);
        }
        final BinarySpacePartitionSpatialIndex index =
            new BinarySpacePartitionSpatialIndex(scene.getBoxes(), new ArrayList<>(), 0);
        final SpatialIndexWorkspace workspace = new SpatialIndexWorkspace(index.getWorkspaceSize());
        final Ray ray = Ray.fromAffine(new Vector3Dd(1, 2, -5), new Vector3Dd(0, 0, 1));
        final SceneTest test = new SceneTest(scene, ray);

        final SpatialQueryResult result = index.query(ray, 0, INFINITE, SpatialQueryMode.CLOSEST_HIT, test, workspace);

        expectEq(0, result.getPrimitive());
        expectEq(100, test.getTested().size());
    }

    @Test
    void given_boxesWithoutThickness_when_theTreeIsMade_then_theyAreFound()
    {
        // 1. Arrange: a floor, as pieces of a square at z = 0 whose boxes have no margin
        final Scene scene = new Scene();
        final ArrayList<Double> boxes = new ArrayList<>();
        for ( int i = 0; i < 64; i++ ) {
            final Vector3Dd place = new Vector3Dd(2*(i%8), 2*(i/8), 0);
            scene.add(place, 1, 2);
            for ( int k = 0; k < 6; k++ ) {
                boxes.add(place.component(k%3) + (k%3 == 2 ? 0 : k < 3 ? -1 : 1));
            }
        }
        final SpatialIndex index = new BinarySpacePartitionSpatialIndex(boxes, new ArrayList<>());
        final SpatialIndexWorkspace workspace = new SpatialIndexWorkspace(index.getWorkspaceSize());
        for ( int i = 0; i < 64; i++ ) {
            final Ray ray = Ray.fromAffine(new Vector3Dd(2*(i%8) + 0.25, 2*(i/8) - 0.5, 5), new Vector3Dd(0, 0, -1));
            final SceneTest test = new SceneTest(scene, ray);

            // 2. Action
            final SpatialQueryResult result = index.query(ray, 0, INFINITE, SpatialQueryMode.CLOSEST_HIT, test,
                workspace);

            // 3. Assert
            expectEq(i, result.getPrimitive());
        }
    }

    @Test
    void given_aHitBeforeTheTree_when_theClosestIsFound_then_theTreeIsNotVisited()
    {
        final Scene scene = new Scene();
        scene.add(new Vector3Dd(4, 0, 0), 1, -1);
        scene.add(new Vector3Dd(20, 0, 0), 1, -1);
        final ArrayList<Integer> unbounded = new ArrayList<>();
        unbounded.add(0);
        final BinarySpacePartitionSpatialIndex index =
            new BinarySpacePartitionSpatialIndex(scene.getBoxes(), unbounded);
        final SpatialIndexWorkspace workspace = new SpatialIndexWorkspace(index.getWorkspaceSize());
        final Ray ray = Ray.fromAffine(new Vector3Dd(), new Vector3Dd(1, 0, 0));
        final SceneTest test = new SceneTest(scene, ray);

        expectEq(0, index.query(ray, 0, INFINITE, SpatialQueryMode.CLOSEST_HIT, test, workspace).getPrimitive());
        expectEq(1, test.getTested().size());
    }

    private static void addBox(ArrayList<Double> boxes, Vector3Dd low, Vector3Dd high)
    {
        for ( int k = 0; k < 6; k++ ) {
            boxes.add(k < 3 ? low.component(k) : high.component(k - 3));
        }
    }

    @Test
    void given_flatBoxesOnThePlaneOfANode_when_theTreeIsMade_then_theyAreBehindIt()
    {
        // 1. Arrange: x = 0 is one of the places where a plane is tried
        final ArrayList<Double> boxes = new ArrayList<>();
        addBox(boxes, new Vector3Dd(-8, -1, -1), new Vector3Dd(-7, 1, 1));
        addBox(boxes, new Vector3Dd(7, -1, -1), new Vector3Dd(8, 1, 1));
        for ( int i = 0; i < 5; i++ ) {
            addBox(boxes, new Vector3Dd(0, -1, -1), new Vector3Dd(0, 1, 1));
        }

        // 2. Action
        final BinarySpacePartitionSpatialIndex index =
            new BinarySpacePartitionSpatialIndex(boxes, new ArrayList<>(), 1);

        // 3. Assert: the front has one box, so it is not divided
        final BinarySpacePartitionTree tree = index.getTree();
        expectEq(new Vector3Dd(1, 0, 0), tree.getPlaneOf(tree.getRoot()).getCoefficients());
        expectTrue(tree.getPlaneOf(tree.getRoot()).getConstantCoefficient() == 0);
        expectTrue(tree.getChild(tree.getRoot(), 0).isLeaf());
        expectTrue(tree.getChild(tree.getRoot(), 1).isNode());
    }

    @Test
    void given_boxesThatEndBeforeTheirStartInOneAxis_when_theTreeIsMade_then_theyAreInNoLeaf()
    {
        final ArrayList<Double> boxes = new ArrayList<>();
        for ( int axis = 0; axis < 3; axis++ ) {
            addBox(boxes, new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1).withComponent(axis, -2));
        }
        addBox(boxes, new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1));

        final BinarySpacePartitionSpatialIndex index =
            new BinarySpacePartitionSpatialIndex(boxes, new ArrayList<>(), 1);

        expectEq(4, index.getNumberOfPrimitives());
        expectEq(1, index.getTree().getLeafCount());
        expectEq(1, index.getObjects().getCount(0));
        expectEq(3, index.getObjects().getObject(0, 0));
    }
}
