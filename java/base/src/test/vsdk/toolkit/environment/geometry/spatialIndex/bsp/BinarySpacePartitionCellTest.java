package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import java.util.ArrayList;
import java.util.Random;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectLe;
import static vsdk.toolkit.GTestAssertions.expectNe;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectThrow;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionCellTest.cpp`;
each test method has the name of its cpp test, except the two of what is thinner than the
tolerance.
*/
class BinarySpacePartitionCellTest
{
    private static final double TOLERANCE = 1e-6;

    private static final AxisAlignedBoundingBox BOX =
        new AxisAlignedBoundingBox(new Vector3Dd(-8, -8, -8), new Vector3Dd(8, 8, 8));

    private static BinarySpacePartitionElement node(int index)
    {
        return BinarySpacePartitionElement.ofNode(index);
    }

    private static BinarySpacePartitionElement leaf(int index)
    {
        return BinarySpacePartitionElement.ofLeaf(index);
    }

    /* A tree with one plane, and a leaf at each side */
    private static void buildTreeOfPlane(BinarySpacePartitionTree tree, InfinitePlane plane)
    {
        tree.addPlane(plane);
        tree.addNode(0, leaf(0), leaf(1), BOX);
        tree.addLeaf(BOX);
        tree.addLeaf(BOX);
        tree.finish();
    }

    private static BinarySpacePartitionCell cutBox(InfinitePlane plane, int side)
    {
        final BinarySpacePartitionTree tree = new BinarySpacePartitionTree();
        buildTreeOfPlane(tree, plane);
        return BinarySpacePartitionCell.ofElement(tree, leaf(side), TOLERANCE);
    }

    private static Vector3Dd centerOf(ArrayList<Vector3Dd> corners)
    {
        Vector3Dd sum = new Vector3Dd();
        for ( int i = 0; i < corners.size(); i++ ) {
            sum = sum.add(corners.get(i));
        }
        return sum.multiply(1.0/corners.size());
    }

    /* A point inside, between the middles of the walls */
    private static Vector3Dd centerOf(BinarySpacePartitionCell cell)
    {
        final ArrayList<Vector3Dd> middles = new ArrayList<>();
        for ( int i = 0; i < cell.getWallCount(); i++ ) {
            middles.add(centerOf(cell.getWallPolygon(i)));
        }
        return centerOf(middles);
    }

    /* If the corners of each wall are on its plane, counterclockwise from out of the cell,
    and all the others are inside */
    private static void expectConvex(BinarySpacePartitionCell cell, double tolerance)
    {
        for ( int i = 0; i < cell.getWallCount(); i++ ) {
            final ArrayList<Vector3Dd> polygon = cell.getWallPolygon(i);
            final Vector3Dd normal = cell.getWallNormal(i);
            final Vector3Dd middle = centerOf(polygon);
            expectNear(1, normal.length(), 1e-12);
            for ( int k = 0; k < polygon.size(); k++ ) {
                final Vector3Dd corner = polygon.get(k).subtract(middle);
                final Vector3Dd next = polygon.get((k + 1) % polygon.size()).subtract(middle);
                expectNear(0, corner.dotProduct(normal), tolerance);
                expectGt(corner.crossProduct(next).dotProduct(normal), 0);
            }
            for ( int other = 0; other < cell.getWallCount(); other++ ) {
                final ArrayList<Vector3Dd> corners = cell.getWallPolygon(other);
                for ( int k = 0; k < corners.size(); k++ ) {
                    expectLe(corners.get(k).subtract(middle).dotProduct(normal), tolerance);
                }
            }
        }
    }

    /* The number of corners of a cell, without the ones that several walls repeat */
    private static int cornerCountOf(BinarySpacePartitionCell cell, double tolerance)
    {
        final ArrayList<Vector3Dd> corners = new ArrayList<>();
        for ( int i = 0; i < cell.getWallCount(); i++ ) {
            final ArrayList<Vector3Dd> polygon = cell.getWallPolygon(i);
            for ( int k = 0; k < polygon.size(); k++ ) {
                boolean isNew = true;
                for ( int j = 0; j < corners.size() && isNew; j++ ) {
                    isNew = corners.get(j).distance(polygon.get(k)) > tolerance;
                }
                if ( isNew ) {
                    corners.add(polygon.get(k));
                }
            }
        }
        return corners.size();
    }

    private static int sideCountOf(BinarySpacePartitionCell cell)
    {
        int count = 0;
        for ( int i = 0; i < cell.getWallCount(); i++ ) {
            count += cell.getWallPolygon(i).size();
        }
        return count;
    }

    @Test
    void given_aBox_when_itsCellIsMade_then_itHasItsSixSidesAndItsVolume()
    {
        // 1. Arrange
        final AxisAlignedBoundingBox box =
            new AxisAlignedBoundingBox(new Vector3Dd(-1, -2, -3), new Vector3Dd(4, 5, 6));

        // 2. Action
        final BinarySpacePartitionCell cell = BinarySpacePartitionCell.ofBox(box, TOLERANCE);

        // 3. Assert
        expectEq(6, cell.getWallCount());
        expectFalse(cell.isEmpty());
        expectNear(5*7*9, cell.getVolume(), 1e-9);
        expectEq(box.getMin(), cell.getBounds().getMin());
        expectEq(box.getMax(), cell.getBounds().getMax());
        expectEq(8, cornerCountOf(cell, TOLERANCE));
        expectConvex(cell, 1e-12);
        for ( int i = 0; i < 6; i++ ) {
            expectEq(BinarySpacePartitionCell.NO_PLANE, cell.getWallPlaneIndex(i));
        }
    }

    @Test
    void given_aToleranceThatIsNotPositive_when_aCellIsMade_then_itIsRejected()
    {
        expectThrow(IllegalArgumentException.class, () -> BinarySpacePartitionCell.ofBox(BOX, 0));
        expectThrow(IllegalArgumentException.class, () -> BinarySpacePartitionCell.ofBox(BOX, -1));
    }

    @Test
    void given_aFlatBox_when_itsCellIsMade_then_itIsEmpty()
    {
        for ( int axis = 0; axis < 3; axis++ ) {
            final AxisAlignedBoundingBox box =
                new AxisAlignedBoundingBox(BOX.getMin(), BOX.getMax().withComponent(axis, -8));
            expectTrue(BinarySpacePartitionCell.ofBox(box, TOLERANCE).isEmpty());
        }
    }

    @Test
    void given_aPlaneAcrossABox_when_itCutsIt_then_eachSideHasAWallOfThePlane()
    {
        // 1. Arrange: x = 4, with a normal of length 2
        final InfinitePlane plane = new InfinitePlane(2, 0, 0, -8);

        // 2. Action
        final BinarySpacePartitionCell front = cutBox(plane, 0);
        final BinarySpacePartitionCell back = cutBox(plane, 1);

        // 3. Assert
        expectNear(4*16*16, front.getVolume(), 1e-9);
        expectNear(12*16*16, back.getVolume(), 1e-9);
        expectEq(6, front.getWallCount());
        expectEq(6, back.getWallCount());
        expectEq(0, front.getWallPlaneIndex(5));
        expectEq(0, back.getWallPlaneIndex(5));
        expectTrue(front.getWallNormal(5).epsilonEquals(new Vector3Dd(-1, 0, 0), 1e-12));
        expectTrue(back.getWallNormal(5).epsilonEquals(new Vector3Dd(1, 0, 0), 1e-12));
        expectConvex(front, 1e-9);
        expectConvex(back, 1e-9);
    }

    @Test
    void given_aPlaneThatOnlyTouchesABox_when_itCutsIt_then_oneSideIsTheBoxAndTheOtherIsEmpty()
    {
        final InfinitePlane[] planes = {
            new InfinitePlane(1, 0, 0, -8), new InfinitePlane(1, 1, 0, -16), new InfinitePlane(1, 1, 1, -24),
            new InfinitePlane(0, 0, 1, -9)};
        for ( final InfinitePlane plane : planes ) {
            // 2. Action
            final BinarySpacePartitionCell front = cutBox(plane, 0);
            final BinarySpacePartitionCell back = cutBox(plane, 1);

            // 3. Assert
            expectTrue(front.isEmpty());
            expectEq(0, front.getVolume());
            expectEq(AxisAlignedBoundingBox.empty().getMin(), front.getBounds().getMin());
            expectEq(6, back.getWallCount());
            expectNear(16*16*16, back.getVolume(), 1e-9);
        }
    }

    @Test
    void given_aPlaneNearerThanTheTolerance_when_itCutsABox_then_theThinSideIsEmpty()
    {
        expectTrue(cutBox(new InfinitePlane(1, 0, 0, -8 + 0.5*TOLERANCE), 0).isEmpty());
        expectFalse(cutBox(new InfinitePlane(1, 0, 0, -8 + 3*TOLERANCE), 0).isEmpty());
    }

    @Test
    void given_aPlaneAcrossACorner_when_itCutsABox_then_theCornerIsATetrahedron()
    {
        // 2. Action
        final BinarySpacePartitionCell corner = cutBox(new InfinitePlane(1, 1, 1, -21), 0);
        final BinarySpacePartitionCell rest = cutBox(new InfinitePlane(1, 1, 1, -21), 1);

        // 3. Assert
        expectEq(4, corner.getWallCount());
        expectEq(4, cornerCountOf(corner, TOLERANCE));
        expectNear(27.0/6, corner.getVolume(), 1e-9);
        expectEq(7, rest.getWallCount());
        expectEq(10, cornerCountOf(rest, TOLERANCE));
        expectNear(16*16*16 - 27.0/6, rest.getVolume(), 1e-9);
    }

    @Test
    void given_planes_when_theirSectionIsAsked_then_itIsThePartInsideTheCell()
    {
        // 1. Arrange
        final BinarySpacePartitionCell cell = BinarySpacePartitionCell.ofBox(BOX, TOLERANCE);

        // 2. Action
        final ArrayList<Vector3Dd> hexagon = cell.getSection(new InfinitePlane(3, 3, 3, 0));
        final ArrayList<Vector3Dd> outside = cell.getSection(new InfinitePlane(0, 1, 0, -9));

        // 3. Assert
        expectEq(6, hexagon.size());
        expectTrue(outside.isEmpty());
        for ( int i = 0; i < hexagon.size(); i++ ) {
            final Vector3Dd corner = hexagon.get(i);
            expectNear(8*Math.sqrt(2.0), corner.length(), 1e-9);
            expectGt(corner.crossProduct(hexagon.get((i + 1) % 6)).dotProduct(new Vector3Dd(1, 1, 1)), 0);
        }
        expectTrue(cutBox(new InfinitePlane(1, 0, 0, -9), 0).getSection(new InfinitePlane(1, 0, 0, 0)).isEmpty());
    }

    @Test
    void given_aPlaneWithoutANormal_when_itCutsACell_then_itIsRejected()
    {
        expectThrow(IllegalArgumentException.class, () -> cutBox(new InfinitePlane(0, 0, 0, 1), 0));
        expectThrow(IllegalArgumentException.class,
            () -> BinarySpacePartitionCell.ofBox(BOX, TOLERANCE).getSection(new InfinitePlane(0, 0, 0, 1)));
    }

    @Test
    void given_aLeafOfTwoNodes_when_itsCellIsMade_then_itIsThePartOfItsParent()
    {
        // 1. Arrange: x = 0 splits the box, and y = 0 its front. The leaf 0 is behind both
        final BinarySpacePartitionTree tree = new BinarySpacePartitionTree();
        tree.addPlane(new InfinitePlane(1, 0, 0, 0));
        tree.addPlane(new InfinitePlane(0, 1, 0, 0));
        tree.addNode(0, node(1), leaf(0), BOX);
        tree.addNode(1, leaf(1), leaf(0), BOX);
        tree.addLeaf(BOX);
        tree.addLeaf(BOX);
        tree.finish();

        // 2. Action
        final BinarySpacePartitionCell ofParent = BinarySpacePartitionCell.ofElement(tree, leaf(0), TOLERANCE);
        final BinarySpacePartitionCell ofRoot = BinarySpacePartitionCell.ofElement(tree, node(0), TOLERANCE).cut(
            tree, node(0), 1);

        // 3. Assert
        expectNear(8*8*16, ofParent.getVolume(), 1e-9);
        expectNear(8*16*16, ofRoot.getVolume(), 1e-9);
    }

    @Test
    void given_aWedge_when_aPlaneCutsLessThanTheToleranceOfItsEdge_then_thePlaneHasNoWall()
    {
        // 1. Arrange: -x/5 <= y <= x/5. At the last plane, the wedge has less width than the tolerance
        final BinarySpacePartitionTree tree = new BinarySpacePartitionTree();
        tree.addPlane(new InfinitePlane(-0.2, 1, 0, 0));
        tree.addPlane(new InfinitePlane(-0.2, -1, 0, 0));
        tree.addPlane(new InfinitePlane(-1, 0, 0, 1.5*TOLERANCE));
        tree.addNode(0, leaf(0), node(1), BOX);
        tree.addNode(1, leaf(0), node(2), BOX);
        tree.addNode(2, leaf(0), leaf(1), BOX);
        tree.addLeaf(BOX);
        tree.addLeaf(BOX);
        tree.finish();

        // 2. Action
        final BinarySpacePartitionCell cell = BinarySpacePartitionCell.ofElement(tree, leaf(1), TOLERANCE);

        // 3. Assert
        expectEq(5, cell.getWallCount());
        for ( int i = 0; i < cell.getWallCount(); i++ ) {
            expectNe(2, cell.getWallPlaneIndex(i));
        }
        expectNear(8*3.2*16/2, cell.getVolume(), 1e-4);
        expectConvex(cell, 10*TOLERANCE);
    }

    @Test
    void given_aPlaneAlongAnEdge_when_itsSectionIsAThinTriangle_then_itHasNoCorners()
    {
        // 1. Arrange: it cuts the edge x = 8, y = 8 from z = 0 to z = 8, where the triangle is wider
        final double depth = 1.2*TOLERANCE;
        final double slope = depth/8;
        final InfinitePlane plane = new InfinitePlane(1, 1, slope, -(16 + 8*slope - depth));

        // 2. Action
        final ArrayList<Vector3Dd> thin = BinarySpacePartitionCell.ofBox(BOX, TOLERANCE).getSection(plane);
        final ArrayList<Vector3Dd> triangle = BinarySpacePartitionCell.ofBox(BOX, 0.001*TOLERANCE).getSection(plane);

        // 3. Assert
        expectTrue(thin.isEmpty());
        expectEq(3, triangle.size());
    }

    private static final int LEVELS = 6;
    private static final int NODE_COUNT = (1 << LEVELS) - 1;

    private static double coordinate(Random random)
    {
        return 16*random.nextDouble() - 8;
    }

    /* All the branches have `LEVELS` nodes, with planes across the box, multiplied by `scale` */
    private static void buildRandomTree(BinarySpacePartitionTree tree, Random random, double scale)
    {
        final AxisAlignedBoundingBox box =
            new AxisAlignedBoundingBox(BOX.getMin().multiply(scale), BOX.getMax().multiply(scale));
        for ( int i = 0; i < NODE_COUNT; i++ ) {
            // One of each two is across an axis, as in the maps of a game
            final int axis = random.nextInt(6);
            final Vector3Dd normal = axis < 3 ? new Vector3Dd().withComponent(axis, 1) :
                new Vector3Dd(coordinate(random), coordinate(random), coordinate(random));
            final Vector3Dd point = new Vector3Dd(
                coordinate(random), coordinate(random), coordinate(random)).multiply(scale);
            tree.addPlane(new InfinitePlane(normal, point));
            final BinarySpacePartitionElement[] children = new BinarySpacePartitionElement[2];
            for ( int side = 0; side < 2; side++ ) {
                final int child = 2*i + 1 + side;
                children[side] = child < NODE_COUNT ? node(child) : leaf(child - NODE_COUNT);
            }
            tree.addNode(i, children[0], children[1], box);
        }
        for ( int i = 0; i <= NODE_COUNT; i++ ) {
            tree.addLeaf(box);
        }
        tree.finish();
    }

    @Test
    void given_randomTrees_when_theirCellsAreMade_then_theyFillTheBoxAndHaveTheirPoints()
    {
        int emptyLeaves = 0;
        for ( int seed = 0; seed < 40; seed++ ) {
            // 1. Arrange
            final Random random = new Random(seed);
            final BinarySpacePartitionTree tree = new BinarySpacePartitionTree();
            buildRandomTree(tree, random, 1);
            double volume = 0;
            for ( int i = 0; i < tree.getLeafCount(); i++ ) {
                // 2. Action
                final BinarySpacePartitionCell cell = BinarySpacePartitionCell.ofElement(tree, leaf(i), TOLERANCE);

                // 3. Assert
                volume += cell.getVolume();
                if ( cell.isEmpty() ) {
                    emptyLeaves++;
                    continue;
                }
                expectEq(i, tree.findLeaf(centerOf(cell)));
                expectConvex(cell, 10*TOLERANCE);
                // Euler: each edge is of two walls
                expectEq(2, cornerCountOf(cell, 20*TOLERANCE) - sideCountOf(cell)/2 + cell.getWallCount());
            }
            expectNear(16*16*16, volume, 0.001);
        }
        expectGt(emptyLeaves, 0);
    }

    @Test
    void given_randomTrees_when_aNodeIsCut_then_itsPartsAreTheCellsOfItsChildren()
    {
        final Random random = new Random(5);
        final BinarySpacePartitionTree tree = new BinarySpacePartitionTree();
        buildRandomTree(tree, random, 1);
        for ( int i = 0; i < NODE_COUNT; i++ ) {
            final BinarySpacePartitionCell cell = BinarySpacePartitionCell.ofElement(tree, node(i), TOLERANCE);
            double volume = 0;
            for ( int side = 0; side < 2; side++ ) {
                // 2. Action
                final BinarySpacePartitionCell part = cell.cut(tree, node(i), side);
                final BinarySpacePartitionCell child = BinarySpacePartitionCell.ofElement(
                    tree, tree.getChild(node(i), side), TOLERANCE);

                // 3. Assert
                volume += part.getVolume();
                expectEq(child.getWallCount(), part.getWallCount());
                expectEq(child.getVolume(), part.getVolume());
            }
            expectNear(cell.getVolume(), volume, 1e-4);
        }
    }

    @Test
    void given_aSceneInOtherUnits_when_itsToleranceIsInThem_then_itsCellsAreTheSame()
    {
        // 1. Arrange
        final double scale = 1.0/1024;
        final Random random = new Random(9);
        final Random sameRandom = new Random(9);
        final BinarySpacePartitionTree tree = new BinarySpacePartitionTree();
        final BinarySpacePartitionTree scaledTree = new BinarySpacePartitionTree();
        buildRandomTree(tree, random, 1);
        buildRandomTree(scaledTree, sameRandom, scale);
        for ( int i = 0; i < tree.getLeafCount(); i++ ) {
            // 2. Action
            final BinarySpacePartitionCell cell = BinarySpacePartitionCell.ofElement(tree, leaf(i), TOLERANCE);
            final BinarySpacePartitionCell scaled =
                BinarySpacePartitionCell.ofElement(scaledTree, leaf(i), TOLERANCE*scale);

            // 3. Assert
            expectEq(cell.getWallCount(), scaled.getWallCount());
            for ( int wall = 0; wall < cell.getWallCount(); wall++ ) {
                expectEq(cell.getWallPlaneIndex(wall), scaled.getWallPlaneIndex(wall));
                expectEq(cell.getWallPolygon(wall).size(), scaled.getWallPolygon(wall).size());
            }
        }
    }
}
