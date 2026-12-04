package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import java.util.stream.Stream;

import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.Arguments;
import org.junit.jupiter.params.provider.MethodSource;

import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;

import static org.assertj.core.api.Assertions.assertThat;

/**
Acceptance test for the {@code setopconnect} contract from
[MANT1988] §15.7, Program 15.14.

<p>Program 15.14 guarantees by construction that, when it ends, every end
of a null edge has been joined and none is "loose". This invariant is the
contract of the connect phase: it allows {@code setopfinish} to use
{@code sonfa} and {@code sonfb} as they are.</p>
 */
class SetOpConnectNoLooseInvariantTest
{
    @ParameterizedTest(name = "{0} + {1}")
    @MethodSource("baselineCases")
    void given_baselinePair_when_setopRuns_then_connectLeavesNoLooseEndpoints(
        String pairName,
        String opName,
        PolyhedralBoundedSolid solidA,
        PolyhedralBoundedSolid solidB,
        int op)
    {
        // Action
        PolyhedralBoundedSolidModeler.setOp(solidA, solidB, op, false);

        // Assert
        int loose = _PolyhedralBoundedSolidSetNullEdgesConnector
            .getLastLooseEndCount();

        assertThat(loose)
            .as("[%s + %s] loose ends after Connect must be 0 per [MANT1988] Program 15.14",
                pairName, opName)
            .isZero();
    }


    static Stream<Arguments> baselineCases()
    {
        return Stream.of(
            pairCase("MANT1988_15_1", "UNION",
                PolyhedralBoundedSolidModeler.UNION),
            pairCase("STACKED_BLOCKS", "UNION",
                PolyhedralBoundedSolidModeler.UNION),
            pairCase("STACKED_BLOCKS", "INTERSECTION",
                PolyhedralBoundedSolidModeler.INTERSECTION),
            pairCase("STACKED_BLOCKS", "SUBTRACT",
                PolyhedralBoundedSolidModeler.SUBTRACT),
            pairCase("MANT1988_15_1", "INTERSECTION",
                PolyhedralBoundedSolidModeler.INTERSECTION),
            pairCase("MANT1988_15_1", "SUBTRACT",
                PolyhedralBoundedSolidModeler.SUBTRACT));
    }


    private static Arguments pairCase(String pairName, String opName, int op)
    {
        PolyhedralBoundedSolid[] pair = createPair(pairName);
        return Arguments.of(pairName, opName, pair[0], pair[1], op);
    }

    private static PolyhedralBoundedSolid[] createPair(String name)
    {
        if ( name.equals("STACKED_BLOCKS") ) {
            return CsgSampleCorpusFixtures.createPair(
                CsgSampleCorpus.STACKED_BLOCKS);
        }
        return SimpleTestGeometryLibrary
            .createTestObjectPairMANT1988_15_1();
    }
}
