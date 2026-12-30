import { describe, expect, it } from "vitest";
import { BooleanCompositeOracleFuzz, Family, Outcome, javaMapToString } from "./BooleanCompositeOracleFuzz.js";

/**
Ratchet gate over the seeded non-convex oracle fuzz: L, U, stepped and
genus-1 operands, rotated, scaled to 10^-3 and 10^3, and chains of three
operations, checked against the exact volume of `CompositeShapeOracle`.
Every family must keep at least its recorded number of correct,
strict-valid results. Raise a minimum when more cases are answered; never lower
one.

<p>The three rotated families replay the same configurations at three
sizes, so their counts must stay equal: a difference means a tolerance that
does not follow the model scale.</p>

<p>Traceability: [MANT1988] Sec. 13.3 (volume as integral property) and
Ch. 15 (set operations).</p>
 */
describe("BooleanCompositeOracleFuzzGateTest", () => {
    /**
    Ratchet: raise only. In general position a non-manifold rejection
    counts as a failure, and a wrong volume fails the test whatever the
    ratchet says. Every family is complete.
    */
    const MINIMUM_OK = new Map<Family, number>([
        [Family.NON_CONVEX_AXIS_ALIGNED, 72],
        [Family.NON_CONVEX_ROTATED, 72],
        [Family.NON_CONVEX_ROTATED_SCALE_1E_MINUS_3, 72],
        [Family.NON_CONVEX_ROTATED_SCALE_1E_PLUS_3, 72],
        [Family.CHAINS, 36],
        [Family.NON_CONVEX_COPLANAR_BOTTOMS, 72],
    ]);

    it.each(Family.values())(
        "given_seededNonConvexOperands_when_setOp_then_correctCountDoesNotRegress: %s",
        (family: Family) => {
            // Action
            const summary = BooleanCompositeOracleFuzz.runFamily(family);
            console.log(
                family +
                    ": " +
                    summary.correct +
                    " / " +
                    summary.total +
                    " correct " +
                    javaMapToString(summary.byOutcome),
            );
            summary.failures.forEach((f) => console.log("  " + f));

            // Assert
            const wrong = summary.byOutcome.get(Outcome.WRONG_VOLUME);
            expect(
                wrong === undefined || wrong === 0,
                "solids returned with a wrong volume in family " +
                    family +
                    " (a silent error, whatever the ratchet says)",
            ).toBe(true);
            expect(
                summary.correct,
                "correct results in family " + family + " must not regress below the ratchet",
            ).toBeGreaterThanOrEqual(MINIMUM_OK.get(family)!);
        },
        20_000,
    );
});
