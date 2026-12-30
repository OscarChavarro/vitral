import { describe, expect, it } from "vitest";
import { Rand48 } from "vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/Rand48.js";

/**
Translation of `cpp/base/src/test/vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/Rand48Test.cpp`.

The expected values were taken from the GNU C library (drand48, erand48,
lrand48, srand48 and seed48 of glibc 2.39 on x86_64). A 48-bit state
{w0, w1, w2} is the integer w0 + w1 2^16 + w2 2^32, and drand48 gives it
divided by 2^48. Every test sets the shared state first, since the tests
share it.
*/

const TWO_TO_16 = 65536.0;
const TWO_TO_48 = 281474976710656.0;

function stateValue(words: readonly number[]): number {
    return ((words[2]! * TWO_TO_16 + words[1]!) * TWO_TO_16 + words[0]!) / TWO_TO_48;
}

/** The shared state, read through seed48 and set back */
function readSharedState(): number[] {
    const words = Rand48.seed48([0, 0, 0]);
    Rand48.seed48(words);
    return words;
}

describe("Rand48Test", () => {
    it("given_seed_when_drand48_then_matchesTheCLibrary", () => {
        // 1. Arrange
        const expected = [
            [0x5101, 0x0d54, 0xdfa3],
            [0x6378, 0xf899, 0xb364],
            [0x2a23, 0x6b4d, 0x3c59],
            [0x62f2, 0x35fa, 0xb0d6],
            [0x8d15, 0x0399, 0x930f],
            [0xeffc, 0xc27d, 0x55ef],
        ];
        Rand48.srand48(20261208);

        for (let i = 0; i < 6; i++) {
            // 2. Action
            const value = Rand48.drand48();

            // 3. Assert
            expect(value).toBe(stateValue(expected[i]!));
            expect(value).toBeGreaterThanOrEqual(0.0);
            expect(value).toBeLessThan(1.0);
        }
    });

    it("given_zeroState_when_drand48_then_addendOverTwoTo48", () => {
        // 1. Arrange: the state of glibc before any seeding
        Rand48.seed48([0, 0, 0]);

        // 2. Action
        const value = Rand48.drand48();

        // 3. Assert
        expect(value).toBe(11.0 / TWO_TO_48);
    });

    it("given_negativeSeed_when_srand48_then_low32BitsThen330E", () => {
        // 1. Arrange and 2. Action
        Rand48.srand48(-1);
        const words = readSharedState();

        // 3. Assert
        expect(words).toEqual([0x330e, 0xffff, 0xffff]);
    });

    it("given_seed_when_lrand48_then_matchesTheCLibrary", () => {
        // 1. Arrange
        const expected = [89400484, 976015093, 1792756325, 721524505];
        Rand48.srand48(1);

        for (let i = 0; i < 4; i++) {
            // 2. Action and 3. Assert
            expect(Rand48.lrand48()).toBe(expected[i]);
        }
    });

    it("given_callerState_when_erand48_then_matchesTheCLibraryAndLeavesSharedState", () => {
        // 1. Arrange
        const expected = [
            [0x782f, 0x916a, 0x495e],
            [0x660e, 0x1fa3, 0xef34],
            [0x0801, 0x7f2b, 0x8906],
            [0x4e78, 0x0d6f, 0xe2a6],
        ];
        const xsubi = [0x1234, 0x5678, 0x9abc];
        const shared = [0x0001, 0x0002, 0x0003];
        Rand48.seed48(shared);

        for (let i = 0; i < 4; i++) {
            // 2. Action
            const value = Rand48.erand48(xsubi);

            // 3. Assert
            expect(xsubi).toEqual(expected[i]);
            expect(value).toBe(stateValue(expected[i]!));
        }
        expect(readSharedState()).toEqual(shared);
    });

    it("given_state_when_seed48_then_givesBackThePreviousState", () => {
        // 1. Arrange
        Rand48.seed48([0x0001, 0x0002, 0x0003]);

        // 2. Action
        const previous = Rand48.seed48([0xaaaa, 0xbbbb, 0xcccc]);

        // 3. Assert
        expect(previous).toEqual([0x0001, 0x0002, 0x0003]);
    });

    it("given_sameState_when_drand48AndErand48_then_sameSequence", () => {
        // 1. Arrange
        const own = [0xaaaa, 0xbbbb, 0xcccc];
        Rand48.seed48([0xaaaa, 0xbbbb, 0xcccc]);

        for (let i = 0; i < 100; i++) {
            // 2. Action and 3. Assert
            expect(Rand48.drand48()).toBe(Rand48.erand48(own));
        }
    });

    it("given_sameState_when_lrand48_then_31HighBitsOfDrand48State", () => {
        // 1. Arrange
        const own = [0x1357, 0x2468, 0x9bdf];
        Rand48.seed48([0x1357, 0x2468, 0x9bdf]);

        for (let i = 0; i < 100; i++) {
            // 2. Action
            const value = Rand48.lrand48();
            Rand48.erand48(own);

            // 3. Assert
            expect(value).toBe(own[2]! * 32768 + (own[1]! >>> 1));
        }
    });

    it("given_seed_when_100000Drand48_then_stateMatchesTheCLibrary", () => {
        // 1. Arrange
        Rand48.srand48(7);

        // 2. Action
        for (let i = 0; i < 100000; i++) {
            Rand48.drand48();
        }
        const words = readSharedState();

        // 3. Assert
        expect(words).toEqual([0x2fae, 0x23c2, 0x1c91]);
    });
});
