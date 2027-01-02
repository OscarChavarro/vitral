package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import java.util.ArrayList;
import java.util.List;
import java.util.Random;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectThrow;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/** `BinarySpacePartitionPolygonBuilder`, `BinarySpacePartitionSubdivision` and `BinarySpacePartitionValidator` */
class BinarySpacePartitionPolygonBuilderTest
{
    private static final double TOLERANCE = 1e-6;
    private static final double WEIGHT = BinarySpacePartitionPolygonBuilder.DEFAULT_SPLIT_WEIGHT;

    private static ArrayList<Vector3Dd> polygon(Vector3Dd... corners)
    {
        return new ArrayList<>(List.of(corners));
    }

    private static AxisAlignedBoundingBox domain(double halfSide)
    {
        return new AxisAlignedBoundingBox(
            new Vector3Dd(-halfSide, -halfSide, -halfSide), new Vector3Dd(halfSide, halfSide, halfSide));
    }

    /* The six faces of a box */
    private static void addBox(ArrayList<ArrayList<Vector3Dd>> polygons, Vector3Dd low, Vector3Dd high)
    {
        final double[][] ends = {{low.x(), low.y(), low.z()}, {high.x(), high.y(), high.z()}};
        for ( int axis = 0; axis < 3; axis++ ) {
            for ( int side = 0; side < 2; side++ ) {
                final ArrayList<Vector3Dd> face = new ArrayList<>();
                for ( int[] corner : new int[][] {{0, 0}, {1, 0}, {1, 1}, {0, 1}} ) {
                    final double[] point = new double[3];
                    point[axis] = ends[side][axis];
                    point[(axis + 1) % 3] = ends[corner[0]][(axis + 1) % 3];
                    point[(axis + 2) % 3] = ends[corner[1]][(axis + 2) % 3];
                    face.add(new Vector3Dd(point[0], point[1], point[2]));
                }
                polygons.add(face);
            }
        }
    }

    private static BinarySpacePartitionSubdivision buildValid(
        ArrayList<ArrayList<Vector3Dd>> polygons, AxisAlignedBoundingBox domain)
    {
        final BinarySpacePartitionSubdivision result =
            BinarySpacePartitionPolygonBuilder.build(polygons, domain, TOLERANCE, WEIGHT);
        expectEq(new ArrayList<String>(), BinarySpacePartitionValidator.validate(result, polygons));
        return result;
    }

    @Test
    void given_noPolygons_when_built_then_theDomainIsTheOnlyCell()
    {
        final BinarySpacePartitionSubdivision result = buildValid(new ArrayList<>(), domain(2));

        expectEq(0, result.getTree().getNodeCount());
        expectEq(1, result.getTree().getLeafCount());
        expectEq(0, result.getDepth());
        expectNear(64, result.makeCell(0).getVolume(), 1e-9);
    }

    /* The model Box of [FUNK1998] */
    @Test
    void given_theFacesOfABox_when_built_then_hasSevenCells_andTheInnerOneHasAllTheFaces()
    {
        final ArrayList<ArrayList<Vector3Dd>> polygons = new ArrayList<>();
        addBox(polygons, new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1));

        final BinarySpacePartitionSubdivision result = buildValid(polygons, domain(2));

        expectEq(7, result.getTree().getLeafCount());
        expectEq(6, result.getTree().getPlaneCount());
        final int inner = result.getTree().findLeaf(new Vector3Dd());
        expectEq(new ArrayList<>(List.of(0, 1, 2, 3, 4, 5)), result.getPolygonsOf(inner));
        expectNear(8, result.makeCell(inner).getVolume(), 1e-9);
    }

    @Test
    void given_twoPolygonsInOnePlane_when_built_then_onePlaneDividesBoth()
    {
        final ArrayList<ArrayList<Vector3Dd>> polygons = new ArrayList<>();
        polygons.add(polygon(new Vector3Dd(-1, -1, 0), new Vector3Dd(-0.5, -1, 0), new Vector3Dd(-1, 1, 0)));
        // It looks to the other side
        polygons.add(polygon(new Vector3Dd(0.5, -1, 0), new Vector3Dd(1, 1, 0), new Vector3Dd(1, -1, 0)));

        final BinarySpacePartitionSubdivision result = buildValid(polygons, domain(2));

        expectEq(1, result.getTree().getPlaneCount());
        expectEq(2, result.getTree().getLeafCount());
        expectEq(result.getPlaneIndexOf(0), result.getPlaneIndexOf(1));
        expectEq(new ArrayList<>(List.of(0, 1)), result.getPolygonsOf(0));
        expectEq(new ArrayList<>(List.of(0, 1)), result.getPolygonsOf(1));
    }

    @Test
    void given_polygonsThatCross_when_built_then_noneCrossesACell()
    {
        final ArrayList<ArrayList<Vector3Dd>> polygons = new ArrayList<>();
        polygons.add(polygon(new Vector3Dd(-1, -1, 0), new Vector3Dd(1, -1, 0), new Vector3Dd(1, 1, 0),
            new Vector3Dd(-1, 1, 0)));
        polygons.add(polygon(new Vector3Dd(0, -1, -1), new Vector3Dd(0, 1, -1), new Vector3Dd(0, 1, 1),
            new Vector3Dd(0, -1, 1)));

        expectEq(4, buildValid(polygons, domain(2)).getTree().getLeafCount());
    }

    @Test
    void given_aPolygonInASideOfTheDomain_when_built_then_itDoesNotDivide_andIsOfItsCell()
    {
        final ArrayList<ArrayList<Vector3Dd>> polygons = new ArrayList<>();
        polygons.add(polygon(new Vector3Dd(-1, -1, 2), new Vector3Dd(1, -1, 2), new Vector3Dd(0, 1, 2)));

        final BinarySpacePartitionSubdivision result =
            BinarySpacePartitionPolygonBuilder.build(polygons, domain(2), TOLERANCE, WEIGHT);

        expectEq(1, result.getTree().getLeafCount());
        expectEq(new ArrayList<>(List.of(0)), result.getPolygonsOf(0));
    }

    @Test
    void given_trianglesAtRandom_when_built_then_theValidatorPasses_andTheTreeIsAlwaysTheSame()
    {
        for ( int seed = 0; seed < 20; seed++ ) {
            final Random random = new Random(seed);
            final ArrayList<ArrayList<Vector3Dd>> polygons = new ArrayList<>();
            for ( int i = 0; i < 12; i++ ) {
                final ArrayList<Vector3Dd> corners = new ArrayList<>();
                for ( int j = 0; j < 3; j++ ) {
                    corners.add(new Vector3Dd(
                        2*random.nextDouble() - 1, 2*random.nextDouble() - 1, 2*random.nextDouble() - 1));
                }
                polygons.add(corners);
            }
            final BinarySpacePartitionTree tree = buildValid(polygons, domain(1.5)).getTree();
            final BinarySpacePartitionTree again = BinarySpacePartitionPolygonBuilder.build(
                polygons, domain(1.5), TOLERANCE, WEIGHT).getTree();
            expectEq(tree.getLeafCount(), again.getLeafCount());
            for ( int i = 0; i < tree.getNodeCount(); i++ ) {
                final BinarySpacePartitionElement node = BinarySpacePartitionElement.ofNode(i);
                expectEq(tree.getPlaneIndexOf(node), again.getPlaneIndexOf(node));
            }
        }
    }

    @Test
    void given_wrongInput_when_built_then_isRefused()
    {
        final ArrayList<ArrayList<Vector3Dd>> line = new ArrayList<>();
        line.add(polygon(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(0.5, 0, 0)));
        final ArrayList<ArrayList<Vector3Dd>> bent = new ArrayList<>();
        bent.add(polygon(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(1, 1, 0.5),
            new Vector3Dd(0, 1, 0)));
        final ArrayList<ArrayList<Vector3Dd>> far = new ArrayList<>();
        far.add(polygon(new Vector3Dd(0, 0, 0), new Vector3Dd(3, 0, 0), new Vector3Dd(0, 1, 0)));
        for ( ArrayList<ArrayList<Vector3Dd>> wrong : List.of(line, bent, far) ) {
            expectThrow(IllegalArgumentException.class,
                () -> BinarySpacePartitionPolygonBuilder.build(wrong, domain(2), TOLERANCE, WEIGHT));
        }
        expectThrow(IllegalArgumentException.class,
            () -> BinarySpacePartitionPolygonBuilder.build(new ArrayList<>(), domain(2), 0, WEIGHT));
        expectThrow(IllegalArgumentException.class,
            () -> BinarySpacePartitionPolygonBuilder.build(new ArrayList<>(), domain(1e-7), TOLERANCE, WEIGHT));
    }

    @Test
    void given_aTreeOfOtherPolygons_when_validated_then_hasProblems()
    {
        final ArrayList<ArrayList<Vector3Dd>> polygons = new ArrayList<>();
        addBox(polygons, new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1));
        final BinarySpacePartitionSubdivision result =
            BinarySpacePartitionPolygonBuilder.build(polygons, domain(2), TOLERANCE, WEIGHT);
        final ArrayList<ArrayList<Vector3Dd>> others = new ArrayList<>(polygons);
        others.set(0, polygon(new Vector3Dd(0, -1, -1), new Vector3Dd(0, 1, -1), new Vector3Dd(0, 1, 1)));

        final ArrayList<String> problems = BinarySpacePartitionValidator.validate(result, others);

        expectFalse(problems.isEmpty());
        expectTrue(problems.stream().allMatch(problem -> problem.contains("polygon 0")));
    }
}
