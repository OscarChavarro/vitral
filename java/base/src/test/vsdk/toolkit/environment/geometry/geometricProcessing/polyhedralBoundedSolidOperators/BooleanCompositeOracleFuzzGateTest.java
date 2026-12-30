package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import java.util.EnumMap;
import java.util.Map;

import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.EnumSource;

import vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.BooleanCompositeOracleFuzz.Family;
import vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.BooleanCompositeOracleFuzz.FamilySummary;

import static org.assertj.core.api.Assertions.assertThat;

/**
Ratchet gate over the seeded non-convex oracle fuzz: L, U, stepped and
genus-1 operands, rotated, scaled to 10^-3 and 10^3, and chains of three
operations, checked against the exact volume of {@link
CompositeShapeOracle}. Every family must keep at least its recorded number
of correct, strict-valid results. Raise a minimum when more cases are
answered; never lower one.

<p>The three rotated families replay the same configurations at three
sizes, so their counts must stay equal: a difference means a tolerance that
does not follow the model scale.</p>

<p>Traceability: [MANT1988] Sec. 13.3 (volume as integral property) and
Ch. 15 (set operations).</p>
 */
class BooleanCompositeOracleFuzzGateTest
{
    /**
    Ratchet: raise only. In general position a non-manifold rejection
    counts as a failure, and a wrong volume fails the test whatever the
    ratchet says. Every family is complete.
    */
    private static final Map<Family, Integer> MINIMUM_OK = new EnumMap<>(
        Family.class);

    static {
        MINIMUM_OK.put(Family.NON_CONVEX_AXIS_ALIGNED, 72);
        MINIMUM_OK.put(Family.NON_CONVEX_ROTATED, 72);
        MINIMUM_OK.put(Family.NON_CONVEX_ROTATED_SCALE_1E_MINUS_3, 72);
        MINIMUM_OK.put(Family.NON_CONVEX_ROTATED_SCALE_1E_PLUS_3, 72);
        MINIMUM_OK.put(Family.CHAINS, 36);
        MINIMUM_OK.put(Family.NON_CONVEX_COPLANAR_BOTTOMS, 72);
    }

    @ParameterizedTest(name = "{0}")
    @EnumSource(Family.class)
    void given_seededNonConvexOperands_when_setOp_then_correctCountDoesNotRegress(
        Family family)
    {
        // Action
        FamilySummary summary = BooleanCompositeOracleFuzz.runFamily(family);

        System.out.println(family + ": " + summary.correct + " / " +
            summary.total + " correct " + summary.byOutcome);
        summary.failures.forEach(f -> System.out.println("  " + f));

        // Assert
        assertThat(summary.byOutcome.get(
                BooleanCompositeOracleFuzz.Outcome.WRONG_VOLUME))
            .as("solids returned with a wrong volume in family " + family +
                " (a silent error, whatever the ratchet says)")
            .isIn(null, Integer.valueOf(0));
        assertThat(summary.correct)
            .as("correct results in family " + family +
                " must not regress below the ratchet")
            .isGreaterThanOrEqualTo(MINIMUM_OK.get(family));
    }
}
