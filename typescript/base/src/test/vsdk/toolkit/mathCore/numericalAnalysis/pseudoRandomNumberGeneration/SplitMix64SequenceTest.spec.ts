import { describe, expect, it } from "vitest";
import { SplitMix64Sequence } from "vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/SplitMix64Sequence.js";

/**
Translation of `cpp/base/src/test/vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/SplitMix64SequenceTest.cpp`.

The expected values were computed with the 64-bit reference code of the
SplitMix64 output function [STEE2014] (Stafford's Mix13 [STAF2011]): value k
of sequence s is mix(s * 2^32 + k) >> 11, given here as its 21 high and 32
low bits, divided by 2^53.
*/

function unitValue(high21: number, low32: number): number {
    return (high21 * 4294967296.0 + low32) / 9007199254740992.0;
}

describe("SplitMix64SequenceTest", () => {
    it("given_sequences_when_firstValues_then_matchReferenceMixer", () => {
        // 1. Arrange
        const sequences = [0x00000000, 0x00000001, 0xdeadbeef];
        const expected = [
            [
                [0x000000, 0x00000000],
                [0x0ad242, 0xc3a20160],
                [0x1b7a47, 0x12e74562],
            ],
            [
                [0x1b0416, 0xfd22161f],
                [0x020dc2, 0x364447ed],
                [0x1e58d2, 0x49cfbfda],
            ],
            [
                [0x1b6dbf, 0x72fcdbdd],
                [0x0bb19f, 0x429498fd],
                [0x139f23, 0x333038b4],
            ],
        ];

        for (let s = 0; s < 3; s++) {
            const sequence = new SplitMix64Sequence();
            sequence.startSequence(sequences[s]!);
            for (let k = 0; k < 3; k++) {
                // 2. Action
                const value = sequence.nextUnitInterval();

                // 3. Assert
                expect(value).toBe(unitValue(expected[s]![k]![0]!, expected[s]![k]![1]!));
            }
        }
    });

    it("given_newSequence_when_firstValue_then_sequenceZero", () => {
        // 1. Arrange
        const fresh = new SplitMix64Sequence();
        const started = new SplitMix64Sequence();
        started.startSequence(0);

        for (let k = 0; k < 10; k++) {
            // 2. Action and 3. Assert
            expect(fresh.nextUnitInterval()).toBe(started.nextUnitInterval());
        }
    });

    it("given_sequence_when_100000Values_then_lastMatchesReferenceMixer", () => {
        // 1. Arrange
        const sequence = new SplitMix64Sequence();
        let value = -1.0;
        let minimum = 1.0;
        let maximum = 0.0;
        sequence.startSequence(12345);

        // 2. Action
        for (let k = 0; k < 100000; k++) {
            value = sequence.nextUnitInterval();
            if (value < minimum) {
                minimum = value;
            }
            if (value > maximum) {
                maximum = value;
            }
        }

        // 3. Assert
        expect(value).toBe(unitValue(0x0a8048, 0x3ef1e24c));
        expect(minimum).toBeGreaterThanOrEqual(0.0);
        expect(maximum).toBeLessThan(1.0);
    });

    it("given_restartedSequence_when_values_then_repeated", () => {
        // 1. Arrange
        const sequence = new SplitMix64Sequence();
        const first: number[] = [];
        sequence.startSequence(77);
        for (let k = 0; k < 5; k++) {
            first.push(sequence.nextUnitInterval());
        }

        // 2. Action
        sequence.startSequence(77);

        // 3. Assert
        for (let k = 0; k < 5; k++) {
            expect(sequence.nextUnitInterval()).toBe(first[k]);
        }
    });
});
