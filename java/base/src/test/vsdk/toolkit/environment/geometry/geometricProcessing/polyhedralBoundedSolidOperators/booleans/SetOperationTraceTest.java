package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import java.io.ByteArrayOutputStream;
import java.io.PrintStream;
import java.nio.charset.StandardCharsets;
import java.util.List;

import org.junit.jupiter.api.AfterEach;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.EnumSource;
import org.junit.jupiter.params.provider.MethodSource;

import vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.BooleanContactPairsOracleTest.Pair;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;

import static org.assertj.core.api.Assertions.assertThat;

/**
The diagnostic trace of the set operations only reads the solids: an operation
gives the same result with and without it.
*/
class SetOperationTraceTest
{
    private static final String PIPELINE = "vsdk.setop.tracePipelineSummary";

    private final ByteArrayOutputStream captured = new ByteArrayOutputStream();
    private PrintStream originalOutput;

    @BeforeEach
    void captureOutput()
    {
        originalOutput = System.out;
        System.setOut(new PrintStream(captured, true, StandardCharsets.UTF_8));
    }

    @AfterEach
    void restoreOutputAndProperty()
    {
        System.setOut(originalOutput);
        System.clearProperty(PIPELINE);
    }

    private static void enableTrace()
    {
        System.setProperty(PIPELINE, "true");
    }

    private static void assertSameSolid(PolyhedralBoundedSolid traced,
        PolyhedralBoundedSolid silent)
    {
        assertThat(traced.toString()).isEqualTo(silent.toString());
        assertThat(PolyhedralBoundedSolidVolumeOracle.solidVolume(traced))
            .isEqualTo(PolyhedralBoundedSolidVolumeOracle.solidVolume(silent));
    }

    static List<Pair> pairs()
    {
        return BooleanContactPairsOracleTest.pairs();
    }

    @ParameterizedTest(name = "{0}")
    @MethodSource("pairs")
    void given_aPairWithManyContacts_when_traced_then_theResultIsTheSame(Pair pair)
    {
        // 1. Arrange
        PolyhedralBoundedSolid solidA = pair.shapeA().toSolid();
        PolyhedralBoundedSolid solidB = pair.shapeB().toSolid();
        PolyhedralBoundedSolid silent = pair.operation().apply(solidA, solidB);

        // Action
        enableTrace();
        PolyhedralBoundedSolid traced = pair.operation().apply(solidA, solidB);

        // Assert
        assertSameSolid(traced, silent);
        assertThat(captured.toString(StandardCharsets.UTF_8)).contains("[SetOpPipelineTrace] ");
    }

    /** The difference of CROSS_PAIR is not here: it is not manifold, so it is rejected. */
    @ParameterizedTest
    @EnumSource(value = CsgSampleCorpus.class, mode = EnumSource.Mode.EXCLUDE, names = "CROSS_PAIR")
    void given_aSampleOfTheBook_when_traced_then_theResultIsTheSame(CsgSampleCorpus sample)
    {
        // 1. Arrange
        PolyhedralBoundedSolid[] operands = CsgSampleCorpusFixtures.createPair(sample);
        PolyhedralBoundedSolid silent = PolyhedralBoundedSolidModeler.setOp(
            operands[0], operands[1], PolyhedralBoundedSolidModeler.SUBTRACT);

        // Action
        enableTrace();
        PolyhedralBoundedSolid traced = PolyhedralBoundedSolidModeler.setOp(
            operands[0], operands[1], PolyhedralBoundedSolidModeler.SUBTRACT);

        // Assert
        assertSameSolid(traced, silent);
    }

    @Test
    void given_theProperty_when_aMessageIsTraced_then_onlyTheEnabledTraceWrites()
    {
        // Action
        _SetOperationTrace.tracePipelineSummary("silent");
        enableTrace();
        _SetOperationTrace.tracePipelineSummary("stages");

        // Assert
        assertThat(captured.toString(StandardCharsets.UTF_8).lines())
            .containsExactly("[SetOpPipelineTrace] stages");
    }
}
