package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import java.util.ArrayList;
import java.util.List;
import java.util.stream.Stream;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.Arguments;
import org.junit.jupiter.params.provider.MethodSource;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Set operations on solids made of cells of one grid ({@link CellSolid}).
Every face, edge and vertex of one solid can lie on those of the other one,
alone or at the same time, which are the cases of [MANT1988] Sec. 15.5 and
15.6 with sectors on the surface of the other solid. Each operation must
give the exact volume, or be rejected when its result is not a manifold.
 */
class BooleanCellSolidsTest
{
    private static final int[] OPERATIONS = {
        PolyhedralBoundedSolidModeler.UNION,
        PolyhedralBoundedSolidModeler.INTERSECTION,
        PolyhedralBoundedSolidModeler.SUBTRACT
    };

    /** Small generator, so that the cases are the same in every port. */
    private static final class Cases
    {
        private int state;

        Cases(int seed)
        {
            state = seed;
        }

        int next(int limit)
        {
            state = (state * 25173 + 13849) & 0xFFFF;
            return (state >> 4) % limit;
        }

        /** One or two boxes, sometimes without a third one. */
        CellSolid solid()
        {
            CellSolid solid = new CellSolid();
            int boxes = 1 + next(3);
            int i;

            for ( i = 0; i < boxes; i++ ) {
                int x = next(3);
                int y = next(3);
                int z = next(3);
                solid.set(x, y, z, x + 1 + next(4 - x), y + 1 + next(4 - y),
                    z + 1 + next(4 - z), i < 2);
            }
            return solid;
        }
    }

    /** The empty text when the operation did what it must. */
    private static String problem(CellSolid a, CellSolid b, int op,
        Matrix4x4d motion)
    {
        CellSolid expected = a.combine(b, op);

        try {
            PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler
                .setOp(a.toSolid(motion), b.toSolid(motion), op);
            double volume = PolyhedralBoundedSolidModeler.isEmptyResult(
                result) ? 0.0 :
                PolyhedralBoundedSolidVolumeOracle.solidVolume(result);
            return Math.abs(volume - expected.volume()) < 1.0e-9 ? "" :
                "volume " + volume + " instead of " + expected.volume();
        }
        catch ( NonManifoldBooleanResultException e ) {
            return expected.isManifold() ? "rejected: " + e.getMessage() : "";
        }
        catch ( RuntimeException e ) {
            return "failed: " + e;
        }
    }

    private static void assertNoProblemInRandomCases(int seed, int count,
        Matrix4x4d motion)
    {
        // 1. Arrange
        Cases cases = new Cases(seed);
        List<String> problems = new ArrayList<String>();
        int tried = 0;
        int i;

        // Action
        for ( i = 0; i < count; i++ ) {
            CellSolid a = cases.solid();
            CellSolid b = cases.solid();
            if ( a.volume() == 0 || b.volume() == 0 || !a.isManifold() ||
                 !b.isManifold() ) {
                continue;
            }
            for ( int op : OPERATIONS ) {
                String problem = problem(a, b, op, motion);
                tried++;
                if ( !problem.isEmpty() ) {
                    problems.add("case " + i + " operation " + op + ": " +
                        problem);
                }
            }
        }

        // Assert
        assertThat(problems).isEmpty();
        assertThat(tried).isGreaterThan(2 * count);
    }

    @Test
    void given_randomCellSolids_when_operated_then_volumesAreExact()
    {
        assertNoProblemInRandomCases(1, 400, new Matrix4x4d());
    }

    @Test
    void given_turnedRandomCellSolids_when_operated_then_volumesAreExact()
    {
        assertNoProblemInRandomCases(2, 400,
            PolyhedralBoundedSolidVolumeOracle.rotation(0.7, 1.0, 2.0, -0.5));
    }

    /** Pairs that the kernel failed with, before the exact neighborhoods. */
    private static Stream<Arguments> contactPairs()
    {
        return Stream.of(
            Arguments.of("small box in a corner of a flat one",
                CellSolid.ofBoxes(0, 0, 0, 1, 1, 1),
                CellSolid.ofBoxes(0, 0, 0, 2, 2, 1)),
            Arguments.of("small box over the middle of a side",
                CellSolid.ofBoxes(1, 1, 0, 2, 2, 1),
                CellSolid.ofBoxes(0, 0, 0, 3, 3, 1)),
            Arguments.of("difference that leaves one of two boxes",
                CellSolid.ofBoxes(2, 1, 1, 3, 2, 2, 0, 2, 2, 1, 3, 3),
                CellSolid.ofBoxes(2, 1, 0, 3, 2, 3)),
            Arguments.of("edge contact inside the union",
                CellSolid.ofBoxes(0, 0, 1, 1, 2, 2),
                CellSolid.ofBoxes(1, 1, 0, 2, 2, 2, 0, 0, 1, 1, 2, 2)),
            Arguments.of("step against a cube",
                CellSolid.ofBoxes(0, 1, 0, 2, 2, 2, 1, 0, 0, 2, 1, 1),
                CellSolid.ofBoxes(0, 0, 1, 1, 1, 2)),
            Arguments.of("two steps that fit",
                CellSolid.ofBoxes(1, 1, 0, 2, 2, 2, 0, 0, 0, 2, 1, 1),
                CellSolid.ofBoxes(0, 1, 1, 2, 2, 2)));
    }

    @ParameterizedTest(name = "{0}")
    @MethodSource("contactPairs")
    void given_contactPair_when_operatedInBothOrders_then_volumesAreExact(
        String name, CellSolid a, CellSolid b)
    {
        // 1. Arrange
        Matrix4x4d identity = new Matrix4x4d();
        List<String> problems = new ArrayList<String>();

        // Action
        for ( int op : OPERATIONS ) {
            problems.add(problem(a, b, op, identity));
            problems.add(problem(b, a, op, identity));
        }

        // Assert
        assertThat(problems).containsOnly("");
    }

    /**
    The upper side has a column and a pit that touch at a corner, so its
    boundary passes twice through that vertex. The strict validation used to
    reject such a solid.
    */
    @Test
    void given_faceWithAVertexTwiceInItsBoundary_when_operated_then_resultIsStrict()
    {
        // 1. Arrange
        CellSolid block = CellSolid.ofBoxes(0, 0, 0, 4, 4, 2);
        CellSolid column = CellSolid.ofBoxes(1, 2, 2, 2, 3, 3);
        CellSolid pit = CellSolid.ofBoxes(2, 1, 1, 3, 2, 2);
        Matrix4x4d identity = new Matrix4x4d();

        // Action
        PolyhedralBoundedSolid withColumn = PolyhedralBoundedSolidModeler
            .setOp(block.toSolid(identity), column.toSolid(identity),
                PolyhedralBoundedSolidModeler.UNION);
        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(
            withColumn, pit.toSolid(identity),
            PolyhedralBoundedSolidModeler.SUBTRACT);

        // Assert
        assertThat(PolyhedralBoundedSolidValidationEngine.validateStrict(
            result)).isTrue();
        assertThat(PolyhedralBoundedSolidVolumeOracle.solidVolume(result))
            .isCloseTo(32.0, offset(1.0e-12));
    }

    @Test
    void given_turnedByTinyAngles_when_operated_then_noVolumeIsWrong()
    {
        // 1. Arrange
        Cases cases = new Cases(3);
        List<String> wrong = new ArrayList<String>();
        int answered = 0;
        int failed = 0;
        int i;

        // Action
        for ( i = 0; i < 400; i++ ) {
            CellSolid a = cases.solid();
            CellSolid b = cases.solid();
            double angle = Math.pow(10.0, -3 - i % 6);
            if ( a.volume() == 0 || b.volume() == 0 || !a.isManifold() ||
                 !b.isManifold() ) {
                continue;
            }
            for ( int op : OPERATIONS ) {
                CellSolid expected = a.combine(b, op);
                try {
                    double volume = volumeOrZero(
                        PolyhedralBoundedSolidModeler.setOp(
                            a.toSolid(new Matrix4x4d()),
                            b.toSolid(PolyhedralBoundedSolidVolumeOracle
                                .rotation(angle, 1.0, 1.0, 1.0)), op));
                    answered++;
                    // Area of the solids times the largest displacement
                    if ( Math.abs(volume - expected.volume()) >
                         100.0 * 7.0 * angle + 0.02 ) {
                        wrong.add("case " + i + " operation " + op + ": " +
                            volume + " instead of " + expected.volume());
                    }
                }
                catch ( NonManifoldBooleanResultException e ) {
                    // The turn can leave two parts in contact at an edge
                    answered++;
                }
                catch ( PolyhedralBoundedSolidOperationException e ) {
                    failed++;
                }
            }
        }

        // Assert
        assertThat(wrong).isEmpty();
        assertThat(failed).isLessThan(answered / 20);
    }

    private static double volumeOrZero(PolyhedralBoundedSolid solid)
    {
        return PolyhedralBoundedSolidModeler.isEmptyResult(solid) ? 0.0 :
            PolyhedralBoundedSolidVolumeOracle.solidVolume(solid);
    }
}
