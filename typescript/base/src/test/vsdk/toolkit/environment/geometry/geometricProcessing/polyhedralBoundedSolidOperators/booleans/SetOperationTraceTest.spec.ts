import { afterEach, beforeEach, describe, expect, it, vi } from "vitest";
import { System } from "java/lang/System.js";
import { PolyhedralBoundedSolidModeler } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.js";
import { _SetOperationTrace } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_SetOperationTrace.js";
import type { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { BooleanContactPairs } from "../BooleanContactPairs.js";
import { CsgSampleCorpus } from "../CsgSampleCorpus.js";
import { CsgSampleCorpusFixtures } from "../CsgSampleCorpusFixtures.js";
import { PolyhedralBoundedSolidVolumeOracle } from "../PolyhedralBoundedSolidVolumeOracle.js";

const PIPELINE = "vsdk.setop.tracePipelineSummary";

/**
The diagnostic trace of the set operations only reads the solids: an operation
gives the same result with and without it.
*/
describe("SetOperationTraceTest", () => {
    let captured: string[] = [];

    beforeEach(() => {
        captured = [];
        vi.spyOn(console, "log").mockImplementation((message: unknown) => {
            captured.push(String(message));
        });
    });

    afterEach(() => {
        vi.restoreAllMocks();
        System.setProperty(PIPELINE, "false");
    });

    function enableTrace(): void {
        System.setProperty(PIPELINE, "true");
    }

    function assertSameSolid(traced: PolyhedralBoundedSolid, silent: PolyhedralBoundedSolid): void {
        expect(traced.toString()).toBe(silent.toString());
        expect(PolyhedralBoundedSolidVolumeOracle.solidVolume(traced)).toBe(
            PolyhedralBoundedSolidVolumeOracle.solidVolume(silent),
        );
    }

    it.each(BooleanContactPairs.pairs().map((pair) => ({ name: pair.toString(), pair })))(
        "given_aPairWithManyContacts_when_traced_then_theResultIsTheSame [$name]",
        ({ pair }) => {
            // 1. Arrange
            const solidA = pair.shapeA().toSolid();
            const solidB = pair.shapeB().toSolid();
            const silent = pair.operation.apply(solidA, solidB);

            // Action
            enableTrace();
            const traced = pair.operation.apply(solidA, solidB);

            // Assert
            assertSameSolid(traced, silent);
            expect(captured.join("\n")).toContain("[SetOpPipelineTrace] ");
        },
    );

    /** The difference of CROSS_PAIR is not here: it is not manifold, so it is rejected. */
    it.each(
        CsgSampleCorpus.values()
            .filter((sample) => sample !== CsgSampleCorpus.CROSS_PAIR)
            .map((sample) => ({ name: sample.name(), sample })),
    )("given_aSampleOfTheBook_when_traced_then_theResultIsTheSame [$name]", ({ sample }) => {
        // 1. Arrange
        const operands = CsgSampleCorpusFixtures.createPair(sample);
        const silent = PolyhedralBoundedSolidModeler.setOp(
            operands[0]!,
            operands[1]!,
            PolyhedralBoundedSolidModeler.SUBTRACT,
        );

        // Action
        enableTrace();
        const traced = PolyhedralBoundedSolidModeler.setOp(
            operands[0]!,
            operands[1]!,
            PolyhedralBoundedSolidModeler.SUBTRACT,
        );

        // Assert
        assertSameSolid(traced, silent);
    });

    it("given_theProperty_when_aMessageIsTraced_then_onlyTheEnabledTraceWrites", () => {
        // Action
        _SetOperationTrace.tracePipelineSummary("silent");
        enableTrace();
        _SetOperationTrace.tracePipelineSummary("stages");

        // Assert
        expect(captured).toEqual(["[SetOpPipelineTrace] stages"]);
    });
});
