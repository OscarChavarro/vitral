package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.PolyhedralBoundedSolidVolumeOracle.OrientedBox;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidTopologySummary;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.offset;

/**
Reentrancy: a boolean that fails in the middle of the pipeline must leave
nothing behind that changes the next one. The connect stage keeps its
working state in the connector instance, so an unrelated boolean after a
failure gives the same answer as on a fresh JVM.
 */
class SetOpReentrancyTest
{
    @Test
    void given_failedBoolean_when_unrelatedBooleanFollows_then_sameResult()
    {
        // 1. Arrange
        PolyhedralBoundedSolid reference = unrelatedUnion();
        PolyhedralBoundedSolidTopologySummary expected =
            PolyhedralBoundedSolidTopologySummary.from(reference);
        double expectedVolume =
            PolyhedralBoundedSolidVolumeOracle.solidVolume(reference);

        failingBoolean();

        // Action
        PolyhedralBoundedSolid after = unrelatedUnion();

        // Assert
        assertThat(PolyhedralBoundedSolidTopologySummary.from(after))
            .hasToString(expected.toString());
        assertThat(PolyhedralBoundedSolidVolumeOracle.solidVolume(after))
            .isCloseTo(expectedVolume, offset(1.0e-9));
    }

    /**
    CROSS_PAIR A - B: the two pieces left of A touch along an edge, so the
    result is rejected as non-manifold, by decision, after generate,
    classify, connect and finish have all run.
    */
    private static void failingBoolean()
    {
        PolyhedralBoundedSolid[] pair =
            CsgSampleCorpusFixtures.createPair(CsgSampleCorpus.CROSS_PAIR);

        assertThatThrownBy(() -> PolyhedralBoundedSolidModeler.setOp(
            pair[0], pair[1], PolyhedralBoundedSolidModeler.SUBTRACT))
            .isInstanceOf(NonManifoldBooleanResultException.class);
    }

    /** A rotated box pair, answered by the normal pipeline. */
    private static PolyhedralBoundedSolid unrelatedUnion()
    {
        PolyhedralBoundedSolid a = new OrientedBox(2, 2, 1,
            PolyhedralBoundedSolidVolumeOracle.translation(0, 0, 0))
            .toSolid();
        PolyhedralBoundedSolid b = new OrientedBox(1, 1, 1,
            PolyhedralBoundedSolidVolumeOracle.translation(1.0, 0.1, 0.2)
                .multiply(PolyhedralBoundedSolidVolumeOracle.rotation(0.5,
                    0, 0, 1)))
            .toSolid();
        return PolyhedralBoundedSolidModeler.setOp(a, b,
            PolyhedralBoundedSolidModeler.UNION);
    }
}
