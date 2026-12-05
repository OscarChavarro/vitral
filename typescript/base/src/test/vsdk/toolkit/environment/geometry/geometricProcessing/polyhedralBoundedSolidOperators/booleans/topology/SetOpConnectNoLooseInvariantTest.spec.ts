import { describe, expect, it } from "vitest";
import type { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidModeler } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.js";
import { SimpleTestGeometryLibrary } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/SimpleTestGeometryLibrary.js";
import { _PolyhedralBoundedSolidSetNullEdgesConnector } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/_PolyhedralBoundedSolidSetNullEdgesConnector.js";
import { CsgSampleCorpus } from "../../CsgSampleCorpus.js";
import { CsgSampleCorpusFixtures } from "../../CsgSampleCorpusFixtures.js";

/**
Acceptance test for the `setopconnect` contract from
[MANT1988] §15.7, Program 15.14.

<p>Program 15.14 guarantees by construction that, when it ends, every end
of a null edge has been joined and none is "loose". This invariant is the
contract of the connect phase: it allows `setopfinish` to use `sonfa` and
`sonfb` as they are.</p>
 */
describe("SetOpConnectNoLooseInvariantTest", () => {
    type PairCase = [string, string, PolyhedralBoundedSolid, PolyhedralBoundedSolid, number];

    function createPair(name: string): PolyhedralBoundedSolid[] {
        if (name === "STACKED_BLOCKS") {
            return CsgSampleCorpusFixtures.createPair(CsgSampleCorpus.STACKED_BLOCKS);
        }
        return SimpleTestGeometryLibrary.createTestObjectPairMANT1988_15_1();
    }

    function pairCase(pairName: string, opName: string, op: number): PairCase {
        const pair = createPair(pairName);
        return [pairName, opName, pair[0]!, pair[1]!, op];
    }

    function baselineCases(): PairCase[] {
        return [
            pairCase("MANT1988_15_1", "UNION", PolyhedralBoundedSolidModeler.UNION),
            pairCase("STACKED_BLOCKS", "UNION", PolyhedralBoundedSolidModeler.UNION),
            pairCase("STACKED_BLOCKS", "INTERSECTION", PolyhedralBoundedSolidModeler.INTERSECTION),
            pairCase("STACKED_BLOCKS", "SUBTRACT", PolyhedralBoundedSolidModeler.SUBTRACT),
            pairCase("MANT1988_15_1", "INTERSECTION", PolyhedralBoundedSolidModeler.INTERSECTION),
            pairCase("MANT1988_15_1", "SUBTRACT", PolyhedralBoundedSolidModeler.SUBTRACT),
        ];
    }

    it.each(baselineCases())(
        "given_baselinePair_when_setopRuns_then_connectLeavesNoLooseEndpoints: %s + %s",
        (
            pairName: string,
            opName: string,
            solidA: PolyhedralBoundedSolid,
            solidB: PolyhedralBoundedSolid,
            op: number,
        ) => {
            // Action
            PolyhedralBoundedSolidModeler.setOp(solidA, solidB, op, false);

            // Assert
            const loose = _PolyhedralBoundedSolidSetNullEdgesConnector.getLastLooseEndCount();

            expect(
                loose,
                `[${pairName} + ${opName}] loose ends after Connect must be 0 per [MANT1988] Program 15.14`,
            ).toBe(0);
        },
    );
});
