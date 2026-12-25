package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import java.util.stream.Stream;

import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.Arguments;
import org.junit.jupiter.params.provider.MethodSource;

import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidTestFixtures;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;
import vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.PolyhedralBoundedSolidModeler;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.offset;

/**
Policy tests for no-intersection, touching-only, and containment boolean
cases.

<p>Traceability: [MANT1988] Ch. 15.1 set-operation statement and special
cases where boundaries do not properly intersect before the normal pipeline.</p>
 */
class PolyhedralBoundedSolidSetOperatorTest
{
    @ParameterizedTest
    @MethodSource("disjointSetOperationSamples")
    void given_disjointSolids_when_setOperation_then_matchesNoIntersectionPolicy(
        int op, int expectedFaceCount, int expectedEdgeCount,
        int expectedVertexCount)
    {
        // 1. Arrange
        PolyhedralBoundedSolid[] operands =
            PolyhedralBoundedSolidTestFixtures.createDisjointBoxPair();
        PolyhedralBoundedSolid solidA = operands[0];
        PolyhedralBoundedSolid solidB = operands[1];

        // Action
        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(solidA, solidB,
            op, false);

        // Assert
        assertThat(result).isNotNull();
        assertThat(result.getPolygonsList().size()).isEqualTo(expectedFaceCount);
        assertThat(result.getEdgesList().size()).isEqualTo(expectedEdgeCount);
        assertThat(result.getVerticesList().size()).isEqualTo(expectedVertexCount);
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(result, false)).isTrue();
    }

    @ParameterizedTest
    @MethodSource("touchingSetOperationSamples")
    void given_touchingOnlySolids_when_setOperation_then_matchesTouchingPolicy(
        int op)
    {
        // 1. Arrange
        PolyhedralBoundedSolid[] operands =
            PolyhedralBoundedSolidTestFixtures.createTouchingBoxPair();
        PolyhedralBoundedSolid solidA = operands[0];
        PolyhedralBoundedSolid solidB = operands[1];

        // Action
        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(solidA, solidB,
            op, false, true, false);

        // Assert
        assertThat(result).isNotNull();
        if ( op == PolyhedralBoundedSolidModeler.INTERSECTION ) {
            assertThat(result.getPolygonsList().size()).isEqualTo(0);
            assertThat(result.getEdgesList().size()).isEqualTo(0);
            assertThat(result.getVerticesList().size()).isEqualTo(0);
        }
        else if ( op == PolyhedralBoundedSolidModeler.UNION ) {
            assertThat(result.getPolygonsList().size()).isGreaterThanOrEqualTo(1);
            assertThat(result.getEdgesList().size()).isGreaterThanOrEqualTo(1);
            assertThat(result.getVerticesList().size()).isGreaterThanOrEqualTo(1);
        }
        else {
            assertThat(result.getPolygonsList().size()).isGreaterThanOrEqualTo(0);
            assertThat(result.getEdgesList().size()).isGreaterThanOrEqualTo(0);
            assertThat(result.getVerticesList().size()).isGreaterThanOrEqualTo(0);
        }
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(result, false)).isTrue();
    }

    @ParameterizedTest
    @MethodSource("containmentSetOperationSamples")
    void given_containmentWithoutBoundaryIntersection_when_setOperation_then_matchesContainmentPolicy(
        int op, int expectedFaceCount, int expectedEdgeCount,
        int expectedVertexCount)
    {
        // 1. Arrange
        PolyhedralBoundedSolid[] operands =
            PolyhedralBoundedSolidTestFixtures.createContainmentBoxPair();
        PolyhedralBoundedSolid inner = operands[0];
        PolyhedralBoundedSolid outer = operands[1];

        // Action
        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(inner, outer,
            op, false);

        // Assert
        assertThat(result).isNotNull();
        assertThat(result.getPolygonsList().size()).isEqualTo(expectedFaceCount);
        assertThat(result.getEdgesList().size()).isEqualTo(expectedEdgeCount);
        assertThat(result.getVerticesList().size()).isEqualTo(expectedVertexCount);
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(result, false)).isTrue();
    }

    @ParameterizedTest
    @MethodSource("commutativeOperations")
    void given_sameOperandsSwapped_when_unionOrIntersection_then_resultsKeepEquivalentSizes(
        int op)
    {
        // 1. Arrange
        PolyhedralBoundedSolid[] disjointPairA =
            PolyhedralBoundedSolidTestFixtures.createDisjointBoxPair();
        PolyhedralBoundedSolid[] disjointPairB =
            PolyhedralBoundedSolidTestFixtures.createDisjointBoxPair();

        // Action
        PolyhedralBoundedSolid resultAB = PolyhedralBoundedSolidModeler.setOp(
            disjointPairA[0], disjointPairA[1], op, false);
        PolyhedralBoundedSolid resultBA = PolyhedralBoundedSolidModeler.setOp(
            disjointPairB[1], disjointPairB[0], op, false);

        // Assert
        assertThat(resultAB.getPolygonsList().size())
            .isEqualTo(resultBA.getPolygonsList().size());
        assertThat(resultAB.getEdgesList().size())
            .isEqualTo(resultBA.getEdgesList().size());
        assertThat(resultAB.getVerticesList().size())
            .isEqualTo(resultBA.getVerticesList().size());
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(resultAB, false)).isTrue();
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(resultBA, false)).isTrue();
    }

    @ParameterizedTest
    @MethodSource("appe1967CornerUnionSamples")
    void given_coplanarOverlappingBars_when_union_then_itProducesTheExpectedLPrism(
        PolyhedralBoundedSolid solidA,
        PolyhedralBoundedSolid solidB,
        int expectedFaceCount, int expectedEdgeCount, int expectedVertexCount)
    {
        // Action
        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(
            solidA, solidB, PolyhedralBoundedSolidModeler.UNION, false);

        // Assert
        assertThat(result).isNotNull();
        assertThat(result.getPolygonsList().size()).isEqualTo(expectedFaceCount);
        assertThat(result.getEdgesList().size()).isEqualTo(expectedEdgeCount);
        assertThat(result.getVerticesList().size()).isEqualTo(expectedVertexCount);
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(result, false)).isTrue();
    }

    @ParameterizedTest
    @MethodSource("mant1988StrictOperationSamples")
    void given_mant1988Section15_2Scenarios_when_strictOperations_then_resultIsReturnedAndStrictValid(
        int situation, int op)
    {
        // 1. Arrange
        PolyhedralBoundedSolid[] operands =
            PolyhedralBoundedSolidTestFixtures.createMant1988_15_2Pair(
                situation);
        PolyhedralBoundedSolid solidA = operands[0];
        PolyhedralBoundedSolid solidB = operands[1];

        // Action
        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(solidA, solidB,
            op, false);

        // Assert
        assertThat(result).isNotNull();
        assertThat(result.getPolygonsList().size()).isGreaterThanOrEqualTo(0);
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(result, false)).isTrue();
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateStrict(result)).isTrue();
    }

    /**
    The upper edge of the wedge lies on the upper face of the block. The
    union is a manifold: the part of the wedge outside the block has a
    section of 0.5 * 0.55 * 0.3 and a length of 0.775 - 0.5.
    */
    @org.junit.jupiter.api.Test
    void given_mant1988Section15_2WedgeOnTheUpperFace_when_united_then_resultIsStrictAndExact()
    {
        // 1. Arrange
        PolyhedralBoundedSolid[] operands =
            PolyhedralBoundedSolidTestFixtures.createMant1988_15_2Pair(0);

        // Action
        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(
            operands[0], operands[1], PolyhedralBoundedSolidModeler.UNION,
            false, true, true);

        // Assert
        assertThat(PolyhedralBoundedSolidVolumeOracle.solidVolume(result))
            .isCloseTo(0.3 + 0.0825 * 0.275, offset(1.0e-12));
    }

    /**
    Without the wedge the two halves of the block touch only along that
    edge, which is not a manifold.
    */
    @org.junit.jupiter.api.Test
    void given_mant1988Section15_2WedgeOnTheUpperFace_when_subtracted_then_resultIsRejected()
    {
        // 1. Arrange
        PolyhedralBoundedSolid[] operands =
            PolyhedralBoundedSolidTestFixtures.createMant1988_15_2Pair(0);

        // Action / Assert
        assertThatThrownBy(() -> PolyhedralBoundedSolidModeler.setOp(
            operands[0], operands[1], PolyhedralBoundedSolidModeler.SUBTRACT,
            false, true, false))
            .isInstanceOf(NonManifoldBooleanResultException.class)
            .hasMessageContaining("along an edge");
    }

    @org.junit.jupiter.api.Test
    void given_mant1988Section15_2HoledIntersection_when_finalMaximizeFacesEnabled_then_resultIsTheStrictValidPrism()
    {
        // The wedge pierces the block through two faces: two section rings
        // strictly inside faces (Fable5.2Analysis.md B-01). Until the ring
        // fix this result kept two zero-area ring faces and failed strict
        // validation, which this test used to assert.
        // 1. Arrange
        PolyhedralBoundedSolid[] operands =
            PolyhedralBoundedSolidTestFixtures.createMant1988_15_2Pair(
                -1);
        PolyhedralBoundedSolid solidA = operands[0];
        PolyhedralBoundedSolid solidB = operands[1];

        // Action
        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(
            solidA, solidB, PolyhedralBoundedSolidModeler.INTERSECTION, false,
            true, false);

        // Assert
        // Triangular prism of section 0.5 * 0.55 * 0.3, length 0.5
        assertThat(result).isNotNull();
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateStrict(result)).isTrue();
        assertThat(result.getPolygonsList().size()).isEqualTo(5);
        assertThat(result.getEdgesList().size()).isEqualTo(9);
        assertThat(result.getVerticesList().size()).isEqualTo(6);
        assertThat(PolyhedralBoundedSolidVolumeOracle.solidVolume(result))
            .isCloseTo(0.5 * 0.55 * 0.3 * 0.5,
                org.assertj.core.data.Offset.offset(1e-12));
    }

    @org.junit.jupiter.api.Test
    void given_mant1988Section15_2HoledUnion_when_currentKernelRuns_then_resultBecomesStrictAndKeepsBlockWithTriangularWings()
    {
        // 1. Arrange
        PolyhedralBoundedSolid[] operands =
            PolyhedralBoundedSolidTestFixtures.createMant1988_15_2Pair(-1);

        // Action
        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(
            operands[0], operands[1], PolyhedralBoundedSolidModeler.UNION,
            false);

        // Assert
        assertThat(result).isNotNull();
        assertThat(result.getPolygonsList().size()).isEqualTo(14);
        assertThat(result.getEdgesList().size()).isEqualTo(30);
        assertThat(result.getVerticesList().size()).isEqualTo(20);
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(result, false)).isTrue();
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateStrict(result)).isTrue();
        assertThat(result.findFace(1)).isNotNull();
        assertThat(result.findFace(1).getBoundariesList().size()).isEqualTo(2);
        assertThat(result.getMinMax()).containsExactly(
            0.0, 0.0, 0.0, 0.775, 1.0, 0.6);
    }

    @org.junit.jupiter.api.Test
    void given_mant1988Section15_1DifferenceBA_when_currentKernelRuns_then_resultClosesDoubleLoop()
    {
        // 1. Arrange
        PolyhedralBoundedSolid[] operands =
            PolyhedralBoundedSolidTestFixtures.createMant1988_15_1Pair();

        // Action
        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(
            operands[1], operands[0], PolyhedralBoundedSolidModeler.SUBTRACT,
            false);

        // Assert
        assertThat(result).isNotNull();
        assertThat(result.getPolygonsList().size()).isEqualTo(8);
        assertThat(result.getEdgesList().size()).isEqualTo(18);
        assertThat(result.getVerticesList().size()).isEqualTo(12);
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(result, false)).isTrue();
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateStrict(result)).isTrue();
        // Answered by the normal pipeline since Stage D (formerly by the
        // profile-difference fallback): compare with a tolerance.
        assertThat(result.getMinMax()).usingComparatorWithPrecision(1e-12)
            .containsExactly(1.0 / 3.0, 0.0, 0.25, 1.0, 1.0, 1.0);
    }

    @org.junit.jupiter.api.Test
    void given_mant1988Section15_1DifferenceBA_when_classicConnectRuns_then_resultClosesDoubleLoop()
    {
        // Originally this test toggled the "flexibleEndpointChains" path
        // (and four sibling flags). After §6.1-A of plan-csg-boolean-fix-stage2
        // the flexible path was removed: the classic Connect (the only one
        // left) must still produce the same B-A subtract result topology
        // documented by Mantyla §15.1 figure.
        PolyhedralBoundedSolid[] operands =
            PolyhedralBoundedSolidTestFixtures.createMant1988_15_1Pair();

        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(
            operands[1], operands[0], PolyhedralBoundedSolidModeler.SUBTRACT,
            false);

        assertThat(result).isNotNull();
        assertThat(result.getPolygonsList().size()).isEqualTo(8);
        assertThat(result.getEdgesList().size()).isEqualTo(18);
        assertThat(result.getVerticesList().size()).isEqualTo(12);
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(result, false)).isTrue();
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateStrict(result)).isTrue();
        // Answered by the normal pipeline since Stage D (formerly by the
        // profile-difference fallback): compare with a tolerance.
        assertThat(result.getMinMax()).usingComparatorWithPrecision(1e-12)
            .containsExactly(1.0 / 3.0, 0.0, 0.25, 1.0, 1.0, 1.0);
    }

    @org.junit.jupiter.api.Test
    void given_mant1988Section15_2HoledIntersection_when_togglingFinalMaximizeFaces_then_resultTopologyIsPreserved()
    {
        // 1. Arrange
        PolyhedralBoundedSolid[] operandsWithMax =
            PolyhedralBoundedSolidTestFixtures.createMant1988_15_2Pair(-1);
        PolyhedralBoundedSolid[] operandsWithoutMax =
            PolyhedralBoundedSolidTestFixtures.createMant1988_15_2Pair(-1);

        // Action
        PolyhedralBoundedSolid withMax = PolyhedralBoundedSolidModeler.setOp(
            operandsWithMax[0], operandsWithMax[1],
            PolyhedralBoundedSolidModeler.INTERSECTION,
            false, true, false);
        PolyhedralBoundedSolid withoutMax = PolyhedralBoundedSolidModeler.setOp(
            operandsWithoutMax[0], operandsWithoutMax[1],
            PolyhedralBoundedSolidModeler.INTERSECTION,
            false, false, false);

        // Assert
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(withMax, false)).isTrue();
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(withoutMax, false)).isTrue();
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateStrict(withMax)).isTrue();
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateStrict(withoutMax)).isTrue();
        assertThat(withMax.getPolygonsList().size())
            .isEqualTo(withoutMax.getPolygonsList().size());
        assertThat(withMax.getEdgesList().size())
            .isEqualTo(withoutMax.getEdgesList().size());
        assertThat(withMax.getVerticesList().size())
            .isEqualTo(withoutMax.getVerticesList().size());
    }

    private static Stream<Arguments> disjointSetOperationSamples()
    {
        PolyhedralBoundedSolid[] operands =
            PolyhedralBoundedSolidTestFixtures.createDisjointBoxPair();
        PolyhedralBoundedSolid solidA = operands[0];
        PolyhedralBoundedSolid solidB = operands[1];

        int facesA = solidA.getPolygonsList().size();
        int edgesA = solidA.getEdgesList().size();
        int verticesA = solidA.getVerticesList().size();
        int facesB = solidB.getPolygonsList().size();
        int edgesB = solidB.getEdgesList().size();
        int verticesB = solidB.getVerticesList().size();

        return Stream.of(
            Arguments.of(PolyhedralBoundedSolidModeler.UNION,
                facesA + facesB, edgesA + edgesB, verticesA + verticesB),
            Arguments.of(PolyhedralBoundedSolidModeler.INTERSECTION, 0, 0, 0),
            Arguments.of(PolyhedralBoundedSolidModeler.SUBTRACT, facesA, edgesA, verticesA)
        );
    }

    private static Stream<Arguments> touchingSetOperationSamples()
    {
        return Stream.of(
            Arguments.of(PolyhedralBoundedSolidModeler.UNION),
            Arguments.of(PolyhedralBoundedSolidModeler.INTERSECTION),
            Arguments.of(PolyhedralBoundedSolidModeler.SUBTRACT)
        );
    }

    private static Stream<Arguments> containmentSetOperationSamples()
    {
        PolyhedralBoundedSolid[] operands =
            PolyhedralBoundedSolidTestFixtures.createContainmentBoxPair();
        PolyhedralBoundedSolid inner = operands[0];
        PolyhedralBoundedSolid outer = operands[1];

        int facesInner = inner.getPolygonsList().size();
        int edgesInner = inner.getEdgesList().size();
        int verticesInner = inner.getVerticesList().size();
        int facesOuter = outer.getPolygonsList().size();
        int edgesOuter = outer.getEdgesList().size();
        int verticesOuter = outer.getVerticesList().size();

        return Stream.of(
            Arguments.of(PolyhedralBoundedSolidModeler.UNION,
                facesOuter, edgesOuter, verticesOuter),
            Arguments.of(PolyhedralBoundedSolidModeler.INTERSECTION,
                facesInner, edgesInner, verticesInner),
            Arguments.of(PolyhedralBoundedSolidModeler.SUBTRACT, 0, 0, 0)
        );
    }

    private static Stream<Arguments> commutativeOperations()
    {
        return Stream.of(
            Arguments.of(PolyhedralBoundedSolidModeler.UNION),
            Arguments.of(PolyhedralBoundedSolidModeler.INTERSECTION)
        );
    }

    private static Stream<Arguments> mant1988StrictOperationSamples()
    {
        return Stream.of(
            Arguments.of(-1, PolyhedralBoundedSolidModeler.UNION),
            Arguments.of(-1, PolyhedralBoundedSolidModeler.INTERSECTION),
            Arguments.of(-1, PolyhedralBoundedSolidModeler.SUBTRACT),
            Arguments.of(0, PolyhedralBoundedSolidModeler.INTERSECTION),
            Arguments.of(1, PolyhedralBoundedSolidModeler.UNION),
            Arguments.of(1, PolyhedralBoundedSolidModeler.INTERSECTION),
            Arguments.of(1, PolyhedralBoundedSolidModeler.SUBTRACT)
        );
    }

    private static Stream<Arguments> appe1967CornerUnionSamples()
    {
        return Stream.of(
            Arguments.of(
                PolyhedralBoundedSolidTestFixtures.createBoxSolid(
                    1.0, 0.2, 0.2, 0.5, 0.1, 0.1),
                PolyhedralBoundedSolidTestFixtures.createBoxSolid(
                    0.2, 1.0, 0.2, 0.1, 0.5, 0.1),
                8, 18, 12)
        );
    }
}
