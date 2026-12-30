import { afterEach, describe, expect, it, vi } from "vitest";
import { VSDKFatalException } from "vsdk/toolkit/common/VSDKFatalException.js";
import { Logger } from "vsdk/toolkit/common/logging/Logger.js";
import { ScrambledHalton } from "vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/ScrambledHalton.js";

/**
Translation of `cpp/base/src/test/vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/ScrambledHaltonTest.cpp`.
The cpp `unsigned` loop that ends when the index wraps to 0 runs until 2^32.
*/

// Documented limit: dimensions 1 to 10, one prime base each
const MAXIMUM_DIMENSION = 10;

const FIRST_PRIMES = [2, 3, 5, 7, 11, 13, 17, 19, 23, 29];

/**
Folded radical inverse: digit a_m of the index in base b becomes
(a_m + m) mod b before mirroring, for the K digits m = 0 .. K - 1 that the
largest index 2^32 - 1 has in base b (zeros past the most significant digit
of the index included). The point is the exact fraction
(sum of folded a_m b^(K-1-m)) / b^K, rounded once
*/
function foldedRadicalInverseOracle(n: number, b: number): number {
    // K: smallest power of b above 2^32 - 1
    let digits = 0;
    let power = 1;
    while (power <= 4294967295) {
        power *= b;
        digits++;
    }
    const digitsOfIndex = new Array<number>(digits).fill(0);
    for (let m = 0; m < digits; m++, n = Math.floor(n / b)) {
        digitsOfIndex[m] = n % b;
    }
    let numerator = 0;
    for (let m = 0; m < digits; m++) {
        numerator = numerator * b + ((digitsOfIndex[m]! + m) % b);
    }
    return numerator / power;
}

describe("ScrambledHaltonTest", () => {
    afterEach(() => {
        Logger.setWithSystemExit(true);
        Logger.setWithFatalExceptions(true);
        vi.restoreAllMocks();
    });

    it("given_everyDimension_when_constructed_then_dimensionKept", () => {
        for (let dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++) {
            // 1. Arrange and 2. Action
            const scrambledHalton = new ScrambledHalton(dimension);

            // 3. Assert
            expect(scrambledHalton.getDimension()).toBe(dimension);
        }
    });

    it("given_maximumDimension_when_pointsGenerated_then_matchFoldedRadicalInverse", () => {
        // 1. Arrange
        const scrambledHalton = new ScrambledHalton(MAXIMUM_DIMENSION);
        const x = new Array<number>(MAXIMUM_DIMENSION).fill(0.0);

        const indices: number[] = [];
        for (let index = 0; index < 100000; index++) {
            indices.push(index);
        }
        for (let index = 4294967295 - 1000; index !== 4294967296; index++) {
            indices.push(index);
        }

        for (const index of indices) {
            // 2. Action
            scrambledHalton.getPoint(index, x);

            // 3. Assert
            // (expect is only reached on a failure: a million calls would be too slow)
            for (let i = 0; i < MAXIMUM_DIMENSION; i++) {
                const value = x[i]!;
                const expected = foldedRadicalInverseOracle(index, FIRST_PRIMES[i]!);
                if (value !== expected || !(value >= 0.0) || !(value < 1.0)) {
                    expect(value, `index ${index} coordinate ${i}`).toBe(expected);
                    expect(value).toBeGreaterThanOrEqual(0.0);
                    expect(value).toBeLessThan(1.0);
                }
            }
        }
    }, 60_000);

    /**
    A digit permutation per position, applied to a fixed number of digits, keeps
    the first b^k points one in each interval [c b^-k, (c + 1) b^-k): each is a
    distinct multiple of b^-k plus the same shift, below b^-k, from the folded
    zeros of the positions k and above
    */
    it("given_everyCoordinate_when_firstPowerOfBasePoints_then_oneInEachCell", () => {
        // 1. Arrange
        const scrambledHalton = new ScrambledHalton(MAXIMUM_DIMENSION);

        for (let i = 0; i < MAXIMUM_DIMENSION; i++) {
            const b = FIRST_PRIMES[i]!;
            let cells = 1;
            while (cells * b <= 4096) {
                cells *= b;
            }
            const hits = new Array<number>(cells).fill(0);

            // 2. Action
            for (let index = 0; index < cells; index++) {
                const x = new Array<number>(MAXIMUM_DIMENSION).fill(0.0);
                scrambledHalton.getPoint(index, x);
                hits[Math.trunc(x[i]! * cells)]!++;
            }

            // 3. Assert
            for (let c = 0; c < cells; c++) {
                expect(hits[c], `base ${b} cell ${c}`).toBe(1);
            }
        }
    }, 60_000);

    // The folding must not stop at the most significant nonzero digit: in base
    // 2 the indices 0 and 2 (digits 0 and 01, folded 0 and 00) would both give
    // 0
    it("given_base2_when_indices0And2_then_differentPoints", () => {
        // 1. Arrange
        const scrambledHalton = new ScrambledHalton(1);
        const x0 = [0.0];
        const x2 = [0.0];

        // 2. Action
        scrambledHalton.getPoint(0, x0);
        scrambledHalton.getPoint(2, x2);

        // 3. Assert
        expect(x0[0]).not.toBe(x2[0]);
        expect(x0[0]).toBeGreaterThan(0.0);
    });

    it("given_invalidDimension_when_constructed_then_fatalError", () => {
        // 1. Arrange
        vi.spyOn(console, "error").mockImplementation(() => {});
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(true);

        // 2. Action and 3. Assert
        expect(() => new ScrambledHalton(0)).toThrow(VSDKFatalException);
        expect(() => new ScrambledHalton(MAXIMUM_DIMENSION + 1)).toThrow(VSDKFatalException);
    });

    it("given_dimensionBelowMaximum_when_pointRequested_then_onlyDimensionCoordinatesWritten", () => {
        for (let dimension = 1; dimension < MAXIMUM_DIMENSION; dimension++) {
            // 1. Arrange
            const scrambledHalton = new ScrambledHalton(dimension);
            const x = new Array<number>(MAXIMUM_DIMENSION).fill(-1.0);

            // 2. Action
            scrambledHalton.getPoint(12345, x);

            // 3. Assert
            for (let i = 0; i < MAXIMUM_DIMENSION; i++) {
                expect(x[i], `dimension ${dimension} coordinate ${i}`).toBe(
                    i < dimension ? foldedRadicalInverseOracle(12345, FIRST_PRIMES[i]!) : -1.0,
                );
            }
        }
    });

    // When fatal errors neither exit nor throw, an invalid dimension gives the 1D sequence in base 2
    it("given_invalidDimension_when_fatalErrorReturns_then_dimensionOne", () => {
        // 1. Arrange
        vi.spyOn(console, "error").mockImplementation(() => {});
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(false);
        const dimensions = [-1, 0, MAXIMUM_DIMENSION + 1];

        for (const dimension of dimensions) {
            // 2. Action
            const scrambledHalton = new ScrambledHalton(dimension);
            const x = [0.0];
            scrambledHalton.getPoint(777, x);

            // 3. Assert
            expect(scrambledHalton.getDimension(), `dimension ${dimension}`).toBe(1);
            expect(x[0], `dimension ${dimension}`).toBe(foldedRadicalInverseOracle(777, 2));
        }
        Logger.setWithFatalExceptions(true);
    });
});
