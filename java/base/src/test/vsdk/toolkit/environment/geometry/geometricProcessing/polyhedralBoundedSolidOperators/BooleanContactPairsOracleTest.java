package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import java.util.List;
import java.util.function.Predicate;

import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.MethodSource;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.CompositeShapeOracle.Shape;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidNumericPolicy;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;
import static vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.PolyhedralBoundedSolidVolumeOracle.rotation;
import static vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.PolyhedralBoundedSolidVolumeOracle.translation;

/**
Set operations on pairs of non-convex solids with many simultaneous contacts
(coplanar faces, edges on faces, coincident edges and vertices), which follow
the recovery paths of the classify, connect and finish stages that the pairs
in general position never need. The pairs were chosen, among random ones, by
the code that they reach.

<p>Each solid is a union of boxes minus other boxes, on an integer grid, so
its exact volume and the one of the result are known from
{@link CompositeShapeOracle}.</p>

<p>Traceability: [MANT1988] Ch. 15 (set operations), Sec. 13.3 (volume as
integral property).</p>
 */
class BooleanContactPairsOracleTest
{
    private static final List<double[]> NONE = List.of();
    /** Bound of the area of the faces that nearly coincide in a pair. */
    private static final double CONTACT_AREA = 4;

    enum Operation
    {
        A_UNION_B(m -> m[0] || m[1]),
        A_INTERSECTION_B(m -> m[0] && m[1]),
        A_MINUS_B(m -> m[0] && !m[1]),
        B_MINUS_A(m -> m[1] && !m[0]);

        final Predicate<boolean[]> membership;

        Operation(Predicate<boolean[]> membership)
        {
            this.membership = membership;
        }

        PolyhedralBoundedSolid apply(PolyhedralBoundedSolid a, PolyhedralBoundedSolid b)
        {
            return switch ( this ) {
                case A_UNION_B -> PolyhedralBoundedSolidModeler.setOp(a, b,
                    PolyhedralBoundedSolidModeler.UNION);
                case A_INTERSECTION_B -> PolyhedralBoundedSolidModeler.setOp(a, b,
                    PolyhedralBoundedSolidModeler.INTERSECTION);
                case A_MINUS_B -> PolyhedralBoundedSolidModeler.setOp(a, b,
                    PolyhedralBoundedSolidModeler.SUBTRACT);
                case B_MINUS_A -> PolyhedralBoundedSolidModeler.setOp(b, a,
                    PolyhedralBoundedSolidModeler.SUBTRACT);
            };
        }
    }

    /**
    Boxes {x0, y0, z0, x1, y1, z1} that make and cut each solid, the motion of
    B with respect to A, and the motion of both. In the pairs inside the
    tolerance band some faces are closer than the tolerance of the kernel.
    */
    record Pair(String name, Operation operation, boolean insideToleranceBand,
        List<double[]> solidA, List<double[]> cutsA,
        List<double[]> solidB, List<double[]> cutsB,
        Matrix4x4d common, Matrix4x4d relative)
    {
        Shape shapeA()
        {
            return new Shape("A", solidA, cutsA, common);
        }

        Shape shapeB()
        {
            return new Shape("B", solidB, cutsB, common.multiply(relative));
        }

        @Override
        public String toString()
        {
            return name + " " + operation;
        }
    }

    private static Matrix4x4d identityMatrix()
    {
        return Matrix4x4d.identityMatrix();
    }

    static List<Pair> pairs()
    {
        return List.of(
            new Pair("1: grid contacts, B turned by multiples of 45 degrees", Operation.A_INTERSECTION_B, false,
                List.of(
                    new double[] {1, 0, 1, 4, 4, 2}),
                NONE,
                List.of(
                    new double[] {0, 0, 2, 1, 3, 4},
                    new double[] {0, 0, 0, 2, 4, 4}),
                List.of(
                    new double[] {0, 2, 1, 4, 3, 4}),
                identityMatrix(),
                translation(1, 1, 1)
                    .multiply(rotation(7 * Math.PI / 4, 0, 0, 1))),
            new Pair("2: B turned by a tiny angle", Operation.B_MINUS_A, true,
                List.of(
                    new double[] {0, 1, 0, 2, 2, 1},
                    new double[] {0, 1, 1, 1, 2, 2}),
                List.of(
                    new double[] {0, 1, 0, 1, 2, 2}),
                List.of(
                    new double[] {0, 0, 0, 2, 2, 2},
                    new double[] {0, 0, 1, 1, 2, 2},
                    new double[] {1, 0, 0, 2, 1, 1}),
                NONE,
                rotation(2.339, 0.136, -0.147, 0.369),
                rotation(1.0e-5, 1, 1, 1)
                    .multiply(translation(-1, 0, 0))),
            new Pair("3: grid contacts", Operation.A_MINUS_B, false,
                List.of(
                    new double[] {2, 2, 0, 4, 3, 4},
                    new double[] {1, 0, 0, 4, 4, 3}),
                NONE,
                List.of(
                    new double[] {1, 3, 1, 2, 4, 2},
                    new double[] {0, 0, 0, 4, 2, 4}),
                List.of(
                    new double[] {0, 1, 0, 2, 3, 4}),
                identityMatrix(),
                translation(-1, 1, 1)),
            new Pair("4: B turned by a tiny angle", Operation.A_INTERSECTION_B, true,
                List.of(
                    new double[] {1, 3, 3, 3, 4, 4},
                    new double[] {1, 0, 3, 4, 2, 4},
                    new double[] {2, 2, 0, 3, 4, 4}),
                NONE,
                List.of(
                    new double[] {0, 0, 2, 2, 4, 4},
                    new double[] {1, 1, 1, 2, 4, 2}),
                List.of(
                    new double[] {2, 0, 1, 3, 2, 3},
                    new double[] {0, 0, 1, 2, 3, 4}),
                rotation(2.006, -1.158, 0.529, 1.741),
                rotation(1.0e-4, 0, 0, 1)
                    .multiply(translation(1, 0, 1))),
            new Pair("5: grid contacts", Operation.A_UNION_B, false,
                List.of(
                    new double[] {3, 0, 0, 4, 1, 4},
                    new double[] {0, 0, 2, 1, 1, 3},
                    new double[] {2, 2, 0, 4, 4, 3}),
                NONE,
                List.of(
                    new double[] {2, 0, 0, 4, 4, 3},
                    new double[] {1, 0, 0, 2, 1, 4},
                    new double[] {1, 1, 0, 2, 4, 4}),
                NONE,
                rotation(0.718, 0.173, 0.798, -0.067),
                translation(1, -1, 0)),
            new Pair("6: B turned by a tiny angle", Operation.A_INTERSECTION_B, true,
                List.of(
                    new double[] {0, 3, 2, 1, 4, 4},
                    new double[] {3, 0, 2, 4, 1, 4},
                    new double[] {0, 0, 2, 3, 1, 3}),
                NONE,
                List.of(
                    new double[] {3, 1, 0, 4, 3, 4},
                    new double[] {2, 2, 2, 4, 3, 3},
                    new double[] {0, 2, 3, 1, 3, 4}),
                List.of(
                    new double[] {0, 3, 0, 3, 4, 4},
                    new double[] {2, 2, 0, 3, 4, 2}),
                rotation(1.421, -0.963, 0.508, 1.042),
                rotation(1.0e-4, 0, 0, 1)
                    .multiply(translation(-1, 0, 1))),
            new Pair("7: grid contacts", Operation.A_UNION_B, false,
                List.of(
                    new double[] {1, 0, 1, 2, 1, 3}),
                List.of(
                    new double[] {0, 1, 1, 3, 3, 2},
                    new double[] {2, 0, 0, 4, 4, 2}),
                List.of(
                    new double[] {0, 0, 1, 4, 4, 2},
                    new double[] {2, 2, 2, 3, 3, 4}),
                NONE,
                rotation(1.391, -1.338, -0.129, 0.598),
                translation(0, -1, 1)),
            new Pair("8: B turned by a tiny angle", Operation.B_MINUS_A, true,
                List.of(
                    new double[] {0, 1, 1, 2, 2, 3},
                    new double[] {0, 0, 0, 1, 3, 2},
                    new double[] {0, 0, 0, 2, 2, 1}),
                List.of(
                    new double[] {0, 2, 0, 2, 3, 1},
                    new double[] {0, 2, 2, 2, 3, 3}),
                List.of(
                    new double[] {0, 1, 2, 3, 3, 3},
                    new double[] {0, 1, 0, 3, 3, 2},
                    new double[] {0, 0, 0, 2, 1, 3}),
                List.of(
                    new double[] {0, 2, 0, 1, 3, 3},
                    new double[] {1, 0, 0, 2, 3, 3}),
                identityMatrix(),
                rotation(1.0e-6, 0, 0, 1)
                    .multiply(translation(0, 0, 0))),
            new Pair("9: B turned about a grid vertex", Operation.B_MINUS_A, false,
                List.of(
                    new double[] {0, 0, 0, 1, 2, 2},
                    new double[] {1, 0, 0, 2, 2, 2},
                    new double[] {0, 0, 1, 1, 2, 2}),
                List.of(
                    new double[] {0, 1, 0, 1, 2, 1}),
                List.of(
                    new double[] {0, 0, 0, 1, 1, 2}),
                List.of(
                    new double[] {1, 1, 0, 2, 2, 1}),
                identityMatrix(),
                translation(0, 2, 2)
                    .multiply(rotation(4.915, 0, 1, 1))
                    .multiply(translation(-1, -1, -2))),
            new Pair("10: grid contacts", Operation.B_MINUS_A, false,
                List.of(
                    new double[] {0, 1, 1, 4, 4, 4}),
                NONE,
                List.of(
                    new double[] {2, 1, 1, 4, 3, 4},
                    new double[] {2, 2, 1, 3, 4, 4},
                    new double[] {1, 2, 2, 3, 3, 3}),
                NONE,
                identityMatrix(),
                translation(1, -1, 0)),
            new Pair("11: B displaced by less than the tolerance", Operation.A_INTERSECTION_B, true,
                List.of(
                    new double[] {1, 0, 2, 4, 3, 3},
                    new double[] {0, 0, 1, 4, 3, 4}),
                List.of(
                    new double[] {3, 1, 1, 4, 2, 2},
                    new double[] {1, 2, 3, 2, 3, 4}),
                List.of(
                    new double[] {3, 2, 0, 4, 3, 1},
                    new double[] {3, 1, 2, 4, 2, 3},
                    new double[] {0, 3, 0, 1, 4, 4}),
                NONE,
                rotation(1.379, -0.077, 3.698, 0.096),
                translation(-1.0, 0, -1.0e-8)),
            new Pair("12: B turned by a tiny angle", Operation.B_MINUS_A, true,
                List.of(
                    new double[] {0, 0, 0, 2, 1, 1},
                    new double[] {0, 0, 0, 2, 2, 2},
                    new double[] {1, 0, 0, 2, 2, 2}),
                List.of(
                    new double[] {0, 1, 0, 1, 2, 1}),
                List.of(
                    new double[] {1, 0, 0, 2, 1, 1},
                    new double[] {0, 0, 0, 1, 1, 1},
                    new double[] {0, 0, 0, 2, 1, 1}),
                NONE,
                rotation(0.042, -0.383, -1.988, -0.808),
                rotation(1.0e-4, 1, 0, 1)
                    .multiply(translation(1, 0, -1))),
            new Pair("13: B turned about a grid vertex", Operation.A_UNION_B, false,
                List.of(
                    new double[] {0, 1, 0, 1, 3, 2}),
                NONE,
                List.of(
                    new double[] {2, 0, 0, 3, 3, 3},
                    new double[] {1, 2, 1, 2, 3, 2}),
                NONE,
                identityMatrix(),
                translation(0, 3, 0)
                    .multiply(rotation(1.322, 0, 0, 1))
                    .multiply(translation(-2, -3, 0))),
            new Pair("14: grid contacts, B turned by multiples of 45 degrees", Operation.A_INTERSECTION_B, false,
                List.of(
                    new double[] {1, 0, 1, 2, 1, 2},
                    new double[] {0, 1, 0, 2, 2, 2}),
                List.of(
                    new double[] {0, 0, 0, 2, 1, 1}),
                List.of(
                    new double[] {0, 0, 1, 1, 1, 2},
                    new double[] {0, 0, 1, 1, 2, 2},
                    new double[] {0, 1, 1, 1, 2, 2}),
                List.of(
                    new double[] {1, 0, 0, 2, 1, 2}),
                identityMatrix(),
                translation(1, 1, -1)
                    .multiply(rotation(2 * Math.PI / 4, 1, 0, 1))),
            new Pair("15: B turned by a tiny angle", Operation.B_MINUS_A, true,
                List.of(
                    new double[] {2, 0, 0, 3, 1, 1},
                    new double[] {0, 2, 1, 3, 3, 3}),
                List.of(
                    new double[] {0, 0, 0, 1, 1, 2}),
                List.of(
                    new double[] {0, 1, 0, 2, 2, 3},
                    new double[] {0, 0, 2, 2, 1, 3}),
                List.of(
                    new double[] {0, 1, 0, 1, 2, 2}),
                rotation(1.974, 1.252, 1.897, -1.167),
                rotation(1.0e-5, 1, 0, 1)
                    .multiply(translation(0, 0, 1))),
            new Pair("16: grid contacts, B turned by multiples of 45 degrees", Operation.B_MINUS_A, false,
                List.of(
                    new double[] {0, 1, 1, 2, 2, 2},
                    new double[] {0, 2, 0, 3, 3, 2}),
                List.of(
                    new double[] {2, 0, 0, 3, 3, 3}),
                List.of(
                    new double[] {2, 1, 0, 3, 3, 2}),
                List.of(
                    new double[] {0, 0, 0, 3, 1, 3}),
                rotation(1.799, 0.491, 0.555, -0.222),
                translation(1, 0, -1)
                    .multiply(rotation(Math.PI / 4, 1, 0, 1))),
            new Pair("17: grid contacts, B turned by multiples of 45 degrees", Operation.A_UNION_B, false,
                List.of(
                    new double[] {2, 0, 0, 3, 3, 4}),
                List.of(
                    new double[] {1, 1, 1, 3, 2, 3}),
                List.of(
                    new double[] {0, 3, 0, 3, 4, 1},
                    new double[] {3, 1, 0, 4, 2, 4}),
                List.of(
                    new double[] {0, 2, 0, 3, 4, 2}),
                identityMatrix(),
                translation(3, 1, 1)
                    .multiply(rotation(2 * Math.PI / 4, 0, 0, 1))),
            new Pair("18: grid contacts, B turned by multiples of 45 degrees", Operation.A_UNION_B, false,
                List.of(
                    new double[] {0, 0, 0, 3, 3, 3},
                    new double[] {0, 2, 1, 1, 3, 3}),
                List.of(
                    new double[] {1, 0, 1, 3, 1, 2}),
                List.of(
                    new double[] {0, 1, 1, 2, 2, 2},
                    new double[] {0, 2, 1, 2, 3, 2}),
                List.of(
                    new double[] {2, 0, 0, 3, 3, 2}),
                rotation(0.47, 0.335, -1.733, 1.164),
                translation(0, 3, 0)
                    .multiply(rotation(4 * Math.PI / 4, 1, 0, 1))),
            new Pair("19: general position", Operation.A_UNION_B, false,
                List.of(
                    new double[] {0, 2, 1, 2, 3, 4},
                    new double[] {2, 0, 1, 4, 4, 3}),
                List.of(
                    new double[] {1, 2, 1, 4, 3, 2}),
                List.of(
                    new double[] {3, 2, 0, 4, 3, 3},
                    new double[] {0, 1, 0, 1, 2, 4},
                    new double[] {0, 1, 1, 2, 2, 4}),
                List.of(
                    new double[] {2, 0, 2, 4, 4, 3},
                    new double[] {0, 1, 2, 2, 4, 3}),
                identityMatrix(),
                translation(0.468, 0.264, 0.259)
                    .multiply(rotation(1.719, -0.117, 0.448, 1.361))),
            new Pair("20: B turned by a tiny angle", Operation.A_INTERSECTION_B, true,
                List.of(
                    new double[] {1, 0, 1, 3, 1, 3},
                    new double[] {0, 0, 0, 3, 2, 3}),
                NONE,
                List.of(
                    new double[] {1, 1, 0, 3, 2, 2}),
                List.of(
                    new double[] {2, 0, 0, 3, 2, 1},
                    new double[] {1, 0, 1, 3, 3, 2}),
                rotation(2.333, 0.11, 0.748, -1.138),
                rotation(1.0e-4, 0, 0, 1)
                    .multiply(translation(1, 0, 0)))
        );
    }

    @ParameterizedTest(name = "{0}")
    @MethodSource("pairs")
    void given_aPairWithManyContacts_when_operated_then_theResultIsValidAndHasTheExactVolume(Pair pair)
    {
        // 1. Arrange
        Shape shapeA = pair.shapeA();
        Shape shapeB = pair.shapeB();
        PolyhedralBoundedSolid solidA = shapeA.toSolid();
        PolyhedralBoundedSolid solidB = shapeB.toSolid();
        double expected = CompositeShapeOracle.volume(List.of(shapeA, shapeB),
            pair.operation().membership);
        // Faces closer than the tolerance are one face for the kernel, which
        // changes the volume by the area of the contact times the distance
        double tolerance = !pair.insideToleranceBand() ? 1e-9 : CONTACT_AREA *
            PolyhedralBoundedSolidNumericPolicy.forSolids(solidA, solidB).bigEpsilon();

        // Action
        PolyhedralBoundedSolid result = pair.operation().apply(solidA, solidB);

        // Assert
        assertThat(PolyhedralBoundedSolidVolumeOracle.solidVolume(solidA))
            .as("operand A").isCloseTo(shapeA.volume(), within(1e-9));
        assertThat(PolyhedralBoundedSolidVolumeOracle.solidVolume(solidB))
            .as("operand B").isCloseTo(shapeB.volume(), within(1e-9));
        assertThat(PolyhedralBoundedSolidVolumeOracle.solidVolume(result))
            .isCloseTo(expected, within(tolerance));
        assertThat(PolyhedralBoundedSolidModeler.isEmptyResult(result) ||
            PolyhedralBoundedSolidValidationEngine.validateStrict(result)).isTrue();
    }
}
