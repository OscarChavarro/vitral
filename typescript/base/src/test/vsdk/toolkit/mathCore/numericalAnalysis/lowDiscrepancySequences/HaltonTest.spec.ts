import { afterEach, describe, expect, it, vi } from "vitest";
import { VSDKFatalException } from "vsdk/toolkit/common/VSDKFatalException.js";
import { Logger } from "vsdk/toolkit/common/logging/Logger.js";
import { Halton } from "vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/Halton.js";
import { CharacterizationHash } from "../CharacterizationHash.js";

/**
Translation of `cpp/base/src/test/vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/HaltonTest.cpp`.
The cpp `unsigned` loops that end when the index wraps to 0 run until 2^32.
*/

// Documented limit: dimensions 1 to 10, one prime base each
const MAXIMUM_DIMENSION = 10;

const FIRST_PRIMES = [2, 3, 5, 7, 11, 13, 17, 19, 23, 29];

/**
Radical inverse from its definition [CORP1935a], [HALT1960]: the base-b digits
a_0 a_1 ... a_{K-1} of n (least significant first) mirrored about the point,
sum of a_k b^-(k + 1), as the exact fraction (sum of a_k b^(K-1-k)) / b^K
*/
function radicalInverseOracle(n: number, b: number): number {
    const digits: number[] = [];
    for (; n > 0; n = Math.floor(n / b)) {
        digits.push(n % b);
    }
    let numerator = 0;
    let denominator = 1;
    for (const digit of digits) {
        numerator = numerator * b + digit;
        denominator *= b;
    }
    return numerator / denominator;
}

describe("HaltonTest", () => {
    afterEach(() => {
        Logger.setWithSystemExit(true);
        Logger.setWithFatalExceptions(true);
        vi.restoreAllMocks();
    });

    it("given_everyDimension_when_constructed_then_basesAreTheFirstPrimes", () => {
        for (let dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++) {
            // 1. Arrange and 2. Action
            const halton = new Halton(dimension);

            // 3. Assert
            expect(halton.getDimension()).toBe(dimension);
            for (let i = 0; i < dimension; i++) {
                expect(halton.getBase(i)).toBe(FIRST_PRIMES[i]);
            }
        }
    });

    it("given_maximumDimension_when_coordinatesRequested_then_matchRadicalInverseDefinition", () => {
        // 1. Arrange
        const halton = new Halton(MAXIMUM_DIMENSION);
        let wrong = 0;

        // 2. Action
        for (let index = 0; index < 100000; index++) {
            for (let i = 0; i < MAXIMUM_DIMENSION; i++) {
                if (halton.getCoordinate(index, i) !== radicalInverseOracle(index, FIRST_PRIMES[i]!)) {
                    wrong++;
                }
            }
        }
        for (let index = 4294967295 - 1000; index !== 4294967296; index++) {
            for (let i = 0; i < MAXIMUM_DIMENSION; i++) {
                if (halton.getCoordinate(index, i) !== radicalInverseOracle(index, FIRST_PRIMES[i]!)) {
                    wrong++;
                }
            }
        }

        // 3. Assert
        expect(wrong).toBe(0);
    }, 60_000);

    it("given_anyIndex_when_pointRequested_then_equalsItsCoordinates", () => {
        // 1. Arrange
        const halton = new Halton(MAXIMUM_DIMENSION);
        const x = new Array<number>(MAXIMUM_DIMENSION).fill(0.0);

        for (let index = 0; index < 5000; index += 7) {
            // 2. Action
            halton.getPoint(index, x);

            // 3. Assert
            for (let i = 0; i < MAXIMUM_DIMENSION; i++) {
                expect(x[i], `index ${index} coordinate ${i}`).toBe(halton.getCoordinate(index, i));
            }
        }
    });

    // Van der Corput property: the first b^k points are the b^k multiples of
    // b^-k in [0, 1), one each (rounded to the nearest multiple: the doubles are
    // those fractions up to rounding)
    it("given_everyBase_when_firstPowerOfBasePoints_then_oneInEachCell", () => {
        // 1. Arrange
        const halton = new Halton(MAXIMUM_DIMENSION);

        for (let i = 0; i < MAXIMUM_DIMENSION; i++) {
            const b = halton.getBase(i);
            let cells = 1;
            while (cells * b <= 4096) {
                cells *= b;
            }
            const hits = new Array<number>(cells).fill(0);

            // 2. Action
            for (let index = 0; index < cells; index++) {
                hits[Math.floor(halton.getCoordinate(index, i) * cells + 0.5)]!++;
            }

            // 3. Assert
            for (let c = 0; c < cells; c++) {
                expect(hits[c], `base ${b} cell ${c}`).toBe(1);
            }
        }
    }, 60_000);

    /**
    Hash of the 4D points for the indices below 2^20 and the last ones below
    2^31 - 1, from the static implementation before the immutable redesign
    */
    it("given_dimension4_when_pointsHashed_then_matchPreRedesignOutput", () => {
        // 1. Arrange
        const halton = new Halton(4);
        const hash = new CharacterizationHash();
        const x = [0.0, 0.0, 0.0, 0.0];

        // 2. Action
        for (let index = 0; index < 1 << 20; index++) {
            halton.getPoint(index, x);
            for (let i = 0; i < 4; i++) {
                hash.addDouble(x[i]!);
            }
        }
        for (let index = 2147483647 - 1000; index <= 2147483646; index++) {
            halton.getPoint(index, x);
            for (let i = 0; i < 4; i++) {
                hash.addDouble(x[i]!);
            }
        }

        // 3. Assert
        expect(hash.getHash()).toBe(0x6a3d30959fa67f42n);
    }, 60_000);

    it("given_invalidDimension_when_constructed_then_fatalError", () => {
        // 1. Arrange
        vi.spyOn(console, "error").mockImplementation(() => {});
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(true);

        // 2. Action and 3. Assert
        expect(() => new Halton(0)).toThrow(VSDKFatalException);
        expect(() => new Halton(MAXIMUM_DIMENSION + 1)).toThrow(VSDKFatalException);
    });

    /**
    Edge indices, from the definition: index 0 is the origin; index b^k has the
    single digit 1 at position k, so it gives b^-(k+1); the largest index
    2^32 - 1 has 32 binary digits 1, so in base 2 it gives 1 - 2^-32, and
    every coordinate stays below 1
    */
    it("given_edgeIndices_when_coordinatesRequested_then_matchRadicalInverseDefinition", () => {
        // 1. Arrange
        const halton = new Halton(MAXIMUM_DIMENSION);
        const largest = 4294967295;

        for (let i = 0; i < MAXIMUM_DIMENSION; i++) {
            const b = FIRST_PRIMES[i]!;

            // 2. Action and 3. Assert
            expect(halton.getCoordinate(0, i), `base ${b}`).toBe(0.0);
            // b^(k+1) < 2^37 is an exact double, so 1 / b^(k+1) is rounded once
            for (let power = 1; power <= largest; power *= b) {
                expect(halton.getCoordinate(power, i), `base ${b} index ${power}`).toBe(1.0 / (power * b));
            }
            expect(halton.getCoordinate(largest, i), `base ${b}`).toBeLessThan(1.0);
        }
        expect(halton.getCoordinate(largest, 0)).toBe(1.0 - 1.0 / 4294967296.0);
    });

    /**
    Van der Corput stratification of any aligned block: the b^k indices
    j b^k .. (j + 1) b^k - 1 share the digits from position k up, so their
    coordinates are the b^k multiples of b^-k plus one same offset below b^-k
    */
    it("given_everyBase_when_alignedBlockOfPowerOfBasePoints_then_oneInEachCell", () => {
        // 1. Arrange
        const halton = new Halton(MAXIMUM_DIMENSION);

        for (let i = 0; i < MAXIMUM_DIMENSION; i++) {
            const b = halton.getBase(i);
            let cells = 1;
            while (cells * b <= 4096) {
                cells *= b;
            }
            const first = 123457 * cells;
            const hits = new Array<number>(cells).fill(0);

            // 2. Action
            for (let index = first; index < first + cells; index++) {
                // The coordinate is h / b^K rounded once: a cell boundary is either
                // hit exactly (up to rounding) or missed by at least b^-K cells
                hits[Math.floor(halton.getCoordinate(index, i) * cells + 1.0e-9)]!++;
            }

            // 3. Assert
            for (let c = 0; c < cells; c++) {
                expect(hits[c], `base ${b} cell ${c}`).toBe(1);
            }
        }
    }, 60_000);

    /**
    [HALT1960]: the first 2^a 3^b points of the 2D sequence (bases 2 and 3) put
    one point in each box [p 2^-a, (p + 1) 2^-a) x [q 3^-b, (q + 1) 3^-b): the
    box of index n is given by n mod 2^a and n mod 3^b (Chinese remainder theorem)
    */
    it("given_firstTwoCoordinates_when_firstProductOfPowersPoints_then_oneInEachBox", () => {
        // 1. Arrange
        const halton = new Halton(2);

        for (let a = 0; a <= 5; a++) {
            for (let b = 0; b <= 3; b++) {
                const cells2 = 1 << a;
                let cells3 = 1;
                for (let k = 0; k < b; k++) {
                    cells3 *= 3;
                }
                const hits = new Array<number>(cells2 * cells3).fill(0);

                // 2. Action
                for (let index = 0; index < cells2 * cells3; index++) {
                    const x = [0.0, 0.0];
                    halton.getPoint(index, x);
                    const p = Math.floor(x[0]! * cells2);
                    const q = Math.floor(x[1]! * cells3 + 1.0e-9);
                    hits[p * cells3 + q]!++;
                }

                // 3. Assert
                for (let c = 0; c < cells2 * cells3; c++) {
                    expect(hits[c], `2^${a} x 3^${b} box ${c}`).toBe(1);
                }
            }
        }
    });

    it("given_dimensionBelowMaximum_when_pointRequested_then_onlyDimensionCoordinatesWritten", () => {
        for (let dimension = 1; dimension < MAXIMUM_DIMENSION; dimension++) {
            // 1. Arrange
            const halton = new Halton(dimension);
            const x = new Array<number>(MAXIMUM_DIMENSION).fill(-1.0);

            // 2. Action
            halton.getPoint(12345, x);

            // 3. Assert
            for (let i = 0; i < MAXIMUM_DIMENSION; i++) {
                expect(x[i], `dimension ${dimension} coordinate ${i}`).toBe(
                    i < dimension ? radicalInverseOracle(12345, FIRST_PRIMES[i]!) : -1.0,
                );
            }
        }
    });

    // When fatal errors neither exit nor throw, an invalid dimension gives the 1D sequence
    it("given_invalidDimension_when_fatalErrorReturns_then_dimensionOne", () => {
        // 1. Arrange
        vi.spyOn(console, "error").mockImplementation(() => {});
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(false);
        const dimensions = [-1, 0, MAXIMUM_DIMENSION + 1];

        for (const dimension of dimensions) {
            // 2. Action
            const halton = new Halton(dimension);

            // 3. Assert
            expect(halton.getDimension(), `dimension ${dimension}`).toBe(1);
        }
        Logger.setWithFatalExceptions(true);
    });
});
