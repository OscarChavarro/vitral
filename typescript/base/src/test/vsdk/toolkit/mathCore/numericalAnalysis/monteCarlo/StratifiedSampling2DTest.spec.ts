import { describe, expect, it } from "vitest";
import { StratifiedSampling2D } from "vsdk/toolkit/mathCore/numericalAnalysis/monteCarlo/StratifiedSampling2D.js";
import { Rand48 } from "vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/Rand48.js";
import { SplitMix64Sequence } from "vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/SplitMix64Sequence.js";

/**
Translation of `cpp/base/src/test/vsdk/toolkit/mathCore/numericalAnalysis/monteCarlo/StratifiedSampling2DTest.cpp`.

The samples are checked against a replay of the uniform numbers they draw: a
second sequence started like the one given, or erand48 on a copy of the shared
Rand48 state.
*/

/**
Draws numberOfSamples samples of a grid of columns x rows from sequence s,
and checks each against the cell it must fall in and the replay of its two
uniform numbers
*/
function checkGrid(numberOfSamples: number, columns: number, rows: number, s: number): void {
    const sampler = new StratifiedSampling2D(numberOfSamples);
    const sequence = new SplitMix64Sequence();
    const replay = new SplitMix64Sequence();
    sequence.startSequence(s);
    replay.startSequence(s);

    for (let k = 0; k < numberOfSamples; k++) {
        const x1 = [-1.0];
        const x2 = [-1.0];
        const column = k % columns;
        const row = Math.trunc(k / columns);

        sampler.sample(x1, x2, sequence);

        const u1 = replay.nextUnitInterval();
        const u2 = replay.nextUnitInterval();
        expect(x1[0]).toBe((column + u1) / columns);
        expect(x2[0]).toBe((row + u2) / rows);
        expect(Math.floor(x1[0]! * columns)).toBe(column);
        expect(Math.floor(x2[0]! * rows)).toBe(row);
    }
}

describe("StratifiedSampling2DTest", () => {
    it("given_squareCount_when_sampled_then_oneSamplePerCellRowByRow", () => {
        // 1. Arrange, 2. Action and 3. Assert
        checkGrid(16, 4, 4, 3);
        checkGrid(1, 1, 1, 4);
    });

    it("given_compositeCount_when_sampled_then_largestDivisorUpToRootColumns", () => {
        // 1. Arrange, 2. Action and 3. Assert: 12 = 4 x 3, 8 = 2 x 4, 6 = 3 x 2
        checkGrid(12, 4, 3, 5);
        checkGrid(8, 2, 4, 6);
        checkGrid(6, 3, 2, 7);
    });

    it("given_primeCount_when_sampled_then_oneColumnOfRows", () => {
        // 1. Arrange, 2. Action and 3. Assert
        checkGrid(7, 1, 7, 8);
        checkGrid(13, 1, 13, 9);
    });

    it("given_cellsUsed_when_sampledAgain_then_uniformOverSquare", () => {
        // 1. Arrange
        const sampler = new StratifiedSampling2D(4);
        const sequence = new SplitMix64Sequence();
        const replay = new SplitMix64Sequence();
        const x1 = [0.0];
        const x2 = [0.0];
        sequence.startSequence(10);
        replay.startSequence(10);
        for (let k = 0; k < 4; k++) {
            sampler.sample(x1, x2, sequence);
            replay.nextUnitInterval();
            replay.nextUnitInterval();
        }

        for (let k = 0; k < 5; k++) {
            // 2. Action
            sampler.sample(x1, x2, sequence);

            // 3. Assert
            expect(x1[0]).toBe(replay.nextUnitInterval());
            expect(x2[0]).toBe(replay.nextUnitInterval());
        }
    });

    it("given_nonPositiveCount_when_sampled_then_uniformOverSquare", () => {
        const counts = [0, -3];
        for (let c = 0; c < 2; c++) {
            // 1. Arrange
            const sampler = new StratifiedSampling2D(counts[c]!);
            const sequence = new SplitMix64Sequence();
            const replay = new SplitMix64Sequence();
            const x1 = [0.0];
            const x2 = [0.0];
            sequence.startSequence(11);
            replay.startSequence(11);

            for (let k = 0; k < 3; k++) {
                // 2. Action
                sampler.sample(x1, x2, sequence);

                // 3. Assert
                expect(x1[0]).toBe(replay.nextUnitInterval());
                expect(x2[0]).toBe(replay.nextUnitInterval());
            }
        }
    });

    it("given_noSequence_when_sampled_then_drawsFromSharedRand48State", () => {
        // 1. Arrange
        const replay = [0x1111, 0x2222, 0x3333];
        const sampler = new StratifiedSampling2D(9);
        const x1 = [0.0];
        const x2 = [0.0];
        Rand48.seed48([0x1111, 0x2222, 0x3333]);

        for (let k = 0; k < 12; k++) {
            // 2. Action
            sampler.sample(x1, x2);

            // 3. Assert: 3 x 3 cells, then uniform
            const u1 = Rand48.erand48(replay);
            const u2 = Rand48.erand48(replay);
            if (k < 9) {
                expect(x1[0]).toBe(((k % 3) + u1) / 3.0);
                expect(x2[0]).toBe((Math.trunc(k / 3) + u2) / 3.0);
            } else {
                expect(x1[0]).toBe(u1);
                expect(x2[0]).toBe(u2);
            }
        }
        expect(Rand48.drand48()).toBe(Rand48.erand48(replay));
    });
});
