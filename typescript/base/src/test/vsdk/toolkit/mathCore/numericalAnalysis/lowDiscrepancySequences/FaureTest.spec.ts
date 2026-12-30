import { afterEach, describe, expect, it, vi } from "vitest";
import { VSDKFatalException } from "vsdk/toolkit/common/VSDKFatalException.js";
import { Logger } from "vsdk/toolkit/common/logging/Logger.js";
import { Faure } from "vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/Faure.js";
import { FaureVariant } from "vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/FaureVariant.js";
import { CharacterizationHash } from "../CharacterizationHash.js";

/**
Translation of `cpp/base/src/test/vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/FaureTest.cpp`.
Every cpp `long long` of the oracle stays below 2^53, so numbers are exact;
the cpp integer divisions are Math.trunc.
*/

// Documented limits of Faure: dimensions 1 to 10, indices seed + skip + 1 up to 2^31 - 1
const MAXIMUM_DIMENSION = 10;
const MAXIMUM_INDEX = 2147483647;

/**
Independent oracle for the Faure sequences, written from the definitions with
exact integer arithmetic modulo the base p:
- original Faure [FAUR1982]: generator matrix of coordinate i is
  C_i[j][k] = binomial(k, j) * i^(k - j) mod p for k >= j, 0 below the diagonal;
- generalized Faure [TEZU1995, pp. 179-180]: C_i = P^i (P^i)^T mod p, with P
  the lower triangular Pascal matrix, that is
  C_i[m][n] = sum over q <= min(m, n) of binomial(m, q) binomial(n, q) i^(m + n - 2q).
The digits a_k of the index n give the digits y_j = sum over k of C_i[j][k] a_k mod p
of coordinate i, and the point is sum over j of y_j p^-(j + 1), evaluated with
the same Horner order as the generator, so equal digits give bit-identical doubles.
*/
class FaureOracle {
    private readonly generalized: boolean;
    private readonly dimension: number;
    private readonly base: number;
    private readonly skip: number;
    private readonly numberOfDigits: number;
    private readonly binomial: number[][];
    private readonly generator: number[][][];

    public constructor(generalized: boolean, dimension: number) {
        this.generalized = generalized;
        this.dimension = dimension;
        this.base = FaureOracle.smallestPrimeAtLeast(dimension);
        this.skip = FaureOracle.integerPower(this.base, 4) - 1;
        this.numberOfDigits = FaureOracle.digitsInBase(MAXIMUM_INDEX, this.base);
        this.binomial = [];
        for (let m = 0; m < this.numberOfDigits; m++) {
            this.binomial.push(new Array<number>(this.numberOfDigits).fill(0));
        }
        this.generator = [];
        for (let m = 0; m < this.numberOfDigits; m++) {
            this.binomial[m]![0] = 1;
            for (let q = 1; q <= m; q++) {
                this.binomial[m]![q] = (this.binomial[m - 1]![q - 1]! + this.binomial[m - 1]![q]!) % this.base;
            }
        }
        for (let i = 0; i < dimension; i++) {
            const matrix: number[][] = [];
            for (let j = 0; j < this.numberOfDigits; j++) {
                const row = new Array<number>(this.numberOfDigits).fill(0);
                for (let k = 0; k < this.numberOfDigits; k++) {
                    row[k] = this.entry(i, j, k);
                }
                matrix.push(row);
            }
            this.generator.push(matrix);
        }
    }

    public getBase(): number {
        return this.base;
    }

    public getSkip(): number {
        return this.skip;
    }

    /**
    Point number `seed` of the sequence as the generator numbers it: the
    generator drops the first `skip` + 1 elements (index = seed + skip + 1).
    Indices go up to MAXIMUM_INDEX, so they have at most as many digits as it
    */
    public point(seed: number): number[] {
        const digits = new Array<number>(this.numberOfDigits).fill(0);
        let remaining = seed + this.skip + 1;
        for (let k = 0; k < this.numberOfDigits; k++) {
            digits[k] = remaining % this.base;
            remaining = Math.trunc(remaining / this.base);
        }
        const x = new Array<number>(this.dimension).fill(0.0);
        for (let i = 0; i < this.dimension; i++) {
            let horner = 0.0;
            for (let j = this.numberOfDigits - 1; j >= 0; j--) {
                let y = 0;
                for (let k = 0; k < this.numberOfDigits; k++) {
                    y = (y + this.generator[i]![j]![k]! * digits[k]!) % this.base;
                }
                horner = horner / this.base + y;
            }
            x[i] = horner / this.base;
        }
        return x;
    }

    private powerModBase(b: number, e: number): number {
        let r = 1;
        for (let t = 0; t < e; t++) {
            r = (r * b) % this.base;
        }
        return r;
    }

    private entry(i: number, j: number, k: number): number {
        if (!this.generalized) {
            return k >= j ? (this.binomial[k]![j]! * this.powerModBase(i, k - j)) % this.base : 0;
        }
        let c = 0;
        const last = j < k ? j : k;
        for (let q = 0; q <= last; q++) {
            c =
                (c +
                    ((this.binomial[j]![q]! * this.binomial[k]![q]!) % this.base) *
                        this.powerModBase(i, j + k - 2 * q)) %
                this.base;
        }
        return c;
    }

    private static smallestPrimeAtLeast(n: number): number {
        let p = n < 2 ? 2 : n;
        for (; ; p++) {
            let isPrime = true;
            for (let d = 2; d * d <= p; d++) {
                if (p % d === 0) {
                    isPrime = false;
                }
            }
            if (isPrime) {
                return p;
            }
        }
    }

    private static integerPower(b: number, e: number): number {
        let r = 1;
        for (let t = 0; t < e; t++) {
            r *= b;
        }
        return r;
    }

    private static digitsInBase(n: number, b: number): number {
        let count = 0;
        while (n > 0) {
            count++;
            n = Math.trunc(n / b);
        }
        return count;
    }
}

function variantOf(generalized: number): FaureVariant {
    return generalized !== 0 ? FaureVariant.GENERALIZED : FaureVariant.ORIGINAL;
}

/**
Returns the number of seeds in [first, first + count) whose point differs
from the oracle, and the first one of them in firstWrong[0] (-1 when none)
*/
function countWrongPoints(faure: Faure, first: number, count: number, firstWrong: number[]): number {
    const dimension = faure.getDimension();
    const oracle = new FaureOracle(faure.getVariant() === FaureVariant.GENERALIZED, dimension);
    let wrong = 0;
    firstWrong[0] = -1;
    const x = new Array<number>(MAXIMUM_DIMENSION).fill(0.0);
    for (let seed = first; seed < first + count; seed++) {
        faure.getPoint(seed, x);
        const expected = oracle.point(seed);
        let same = true;
        for (let i = 0; i < dimension; i++) {
            if (x[i] !== expected[i]) {
                same = false;
            }
        }
        if (!same) {
            if (firstWrong[0]! < 0) {
                firstWrong[0] = seed;
            }
            wrong++;
        }
    }
    return wrong;
}

describe("FaureTest", () => {
    afterEach(() => {
        Logger.setWithSystemExit(true);
        Logger.setWithFatalExceptions(true);
        vi.restoreAllMocks();
    });

    it("given_originalFaure_when_firstPointsGenerated_then_matchModularReference", () => {
        // 1. Arrange
        const firstWrong = [0];
        const faure = new Faure(4, FaureVariant.ORIGINAL);

        // 2. Action
        const wrong = countWrongPoints(faure, 0, 20000, firstWrong);

        // 3. Assert
        expect(wrong, `first wrong seed ${firstWrong[0]}`).toBe(0);
    }, 60_000);

    it("given_generalizedFaure_when_firstPointsGenerated_then_matchModularReference", () => {
        // 1. Arrange
        const firstWrong = [0];
        const faure = new Faure(4, FaureVariant.GENERALIZED);

        // 2. Action
        const wrong = countWrongPoints(faure, 0, 20000, firstWrong);

        // 3. Assert
        expect(wrong, `first wrong seed ${firstWrong[0]}`).toBe(0);
    }, 60_000);

    // Fixed bug: i^(m + n - 2q) through a double power cast to int overflows
    // (3^26 for dimension 4), which corrupted every point from seed ~3.9e5 on
    it("given_generalizedFaure_when_seedAbove392098_then_matchModularReference", () => {
        // 1. Arrange
        const firstWrong = [0];
        const faure = new Faure(4, FaureVariant.GENERALIZED);

        // 2. Action
        const wrong = countWrongPoints(faure, 390000, 5000, firstWrong);

        // 3. Assert
        expect(wrong, `first wrong seed ${firstWrong[0]}`).toBe(0);
    });

    // Fixed bug: the generator entry was multiplied by the whole remaining index
    // instead of its digit, which overflows int for indices above 2^31 / p
    it("given_anyVariant_when_seedNear2pow31_then_matchModularReference", () => {
        for (let generalized = 0; generalized <= 1; generalized++) {
            // 1. Arrange
            const firstWrong = [0];
            const faure = new Faure(4, variantOf(generalized));
            const last = faure.getMaximumSeed();

            // 2. Action
            const wrong = countWrongPoints(faure, last - 2000, 2001, firstWrong);

            // 3. Assert
            expect(wrong, `${generalized !== 0 ? "generalized" : "original"}, first wrong seed ${firstWrong[0]}`).toBe(
                0,
            );
        }
    });

    // Fixed bug (shared static matrices: a generalized initialization left stale
    // entries in a later original one) cannot happen with instances; this checks
    // that two instances of different variants alive together stay independent
    it("given_generalizedAndOriginalInstances_when_interleaved_then_eachMatchesItsReference", () => {
        // 1. Arrange
        const firstWrong = [0];
        const generalized = new Faure(4, FaureVariant.GENERALIZED);
        const original = new Faure(4, FaureVariant.ORIGINAL);

        // 2. Action
        let wrong = 0;
        for (let seed = 0; seed < 1000; seed += 100) {
            wrong += countWrongPoints(original, seed, 50, firstWrong);
            wrong += countWrongPoints(generalized, seed + 50, 50, firstWrong);
        }

        // 3. Assert
        expect(wrong, `first wrong seed ${firstWrong[0]}`).toBe(0);
    });

    it("given_everyDimension_when_pointsGenerated_then_matchModularReference", () => {
        for (let generalized = 0; generalized <= 1; generalized++) {
            for (let dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++) {
                // 1. Arrange
                const firstWrong = [0];
                const faure = new Faure(dimension, variantOf(generalized));

                // 2. Action
                let wrong = countWrongPoints(faure, 0, 500, firstWrong);
                wrong += countWrongPoints(faure, 100000000, 100, firstWrong);

                // 3. Assert
                expect(
                    wrong,
                    `${generalized !== 0 ? "generalized" : "original"} dimension ${dimension}` +
                        `, first wrong seed ${firstWrong[0]}`,
                ).toBe(0);
            }
        }
    }, 60_000);

    // [FOX1986]: the base is the smallest prime >= dimension (2 for dimension 1),
    // and the first p^4 - 1 points are skipped
    it("given_everyDimension_when_constructed_then_gettersDescribeTheSequence", () => {
        const expectedBase = [0, 2, 2, 3, 5, 5, 7, 7, 11, 11, 11];
        for (let generalized = 0; generalized <= 1; generalized++) {
            for (let dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++) {
                // 1. Arrange and 2. Action
                const faure = new Faure(dimension, variantOf(generalized));
                const p = expectedBase[dimension]!;

                // 3. Assert
                expect(faure.getDimension()).toBe(dimension);
                expect(faure.getVariant()).toBe(variantOf(generalized));
                expect(faure.getBase()).toBe(p);
                expect(faure.getSkip()).toBe(p * p * p * p - 1);
                expect(faure.getMaximumSeed()).toBe(MAXIMUM_INDEX - faure.getSkip() - 1);
            }
        }
    });

    it("given_anyVariant_when_samePointRequestedTwice_then_identical", () => {
        for (let generalized = 0; generalized <= 1; generalized++) {
            // 1. Arrange
            const faure = new Faure(4, variantOf(generalized));
            const first = [0.0, 0.0, 0.0, 0.0];
            const other = [0.0, 0.0, 0.0, 0.0];
            const again = [0.0, 0.0, 0.0, 0.0];
            faure.getPoint(123456, first);

            // 2. Action
            faure.getPoint(7, other);
            faure.getPoint(123456, again);

            // 3. Assert
            for (let i = 0; i < 4; i++) {
                expect(again[i]).toBe(first[i]);
            }
        }
    });

    it("given_dimension4_when_pointsGenerated_then_allInUnitInterval", () => {
        for (let generalized = 0; generalized <= 1; generalized++) {
            // 1. Arrange
            const faure = new Faure(4, variantOf(generalized));

            for (let seed = 0; seed < 20000; seed++) {
                // 2. Action
                const x = [0.0, 0.0, 0.0, 0.0];
                faure.getPoint(seed, x);

                // 3. Assert (expect is only reached on a failure)
                for (let i = 0; i < 4; i++) {
                    if (!(x[i]! >= 0.0 && x[i]! < 1.0)) {
                        expect(x[i]).toBeGreaterThanOrEqual(0.0);
                        expect(x[i]).toBeLessThan(1.0);
                    }
                }
            }
        }
    }, 60_000);

    /**
    Faure sequences are (0, s)-sequences in base p [FAUR1982], [NIED1992 §4.1]:
    every block of p^m consecutive points starting at a multiple of p^m is a
    (0, m, s)-net, so for every pair of coordinates and every split m = d1 + d2,
    each elementary interval of size p^-d1 x p^-d2 holds exactly one point
    */
    it("given_everyDimension_when_alignedBlockOfPoints_then_eachElementaryIntervalHitOnce", () => {
        for (let generalized = 0; generalized <= 1; generalized++) {
            for (let dimension = 2; dimension <= MAXIMUM_DIMENSION; dimension++) {
                // 1. Arrange
                const faure = new Faure(dimension, variantOf(generalized));
                const p = faure.getBase();
                // Largest block of at most 2048 points
                let m = 0;
                let n = 1;
                while (n * p <= 2048) {
                    n *= p;
                    m++;
                }
                // Index = seed + skip + 1: first seed whose index is a multiple of n
                const firstIndex = Math.trunc((faure.getSkip() + 1 + n - 1) / n) * n;
                const firstSeed = firstIndex - faure.getSkip() - 1;
                const points: number[][] = [];
                for (let seed = firstSeed; seed < firstSeed + n; seed++) {
                    const x = new Array<number>(MAXIMUM_DIMENSION).fill(0.0);
                    faure.getPoint(seed, x);
                    points.push(x.slice(0, dimension));
                }

                // 2. Action and 3. Assert
                for (let a = 0; a < dimension; a++) {
                    for (let b = a + 1; b < dimension; b++) {
                        for (let d1 = 0; d1 <= m; d1++) {
                            let cellsA = 1;
                            for (let t = 0; t < d1; t++) {
                                cellsA *= p;
                            }
                            const cellsB = Math.trunc(n / cellsA);
                            const hits = new Array<number>(n).fill(0);
                            for (let k = 0; k < n; k++) {
                                const ca = Math.trunc(points[k]![a]! * cellsA);
                                const cb = Math.trunc(points[k]![b]! * cellsB);
                                hits[ca * cellsB + cb]!++;
                            }
                            for (let c = 0; c < n; c++) {
                                if (hits[c] === 1) {
                                    // expect is only reached on a failure: millions of calls would be too slow
                                    continue;
                                }
                                expect(
                                    hits[c],
                                    `${generalized !== 0 ? "generalized" : "original"} dimension ${dimension}` +
                                        ` base ${p} coordinates ${a},${b} split ${d1}+${m - d1} cell ${c}`,
                                ).toBe(1);
                            }
                        }
                    }
                }
            }
        }
    }, 60_000);

    /**
    Hashes of the first 20000 points of every dimension, taken from the static
    implementation after the fixes of its two overflow bugs, before the immutable redesign (RenderPark, 2026)
    */
    it("given_everyDimension_when_first20000PointsHashed_then_matchPreRedesignOutput", () => {
        const expected = [
            [
                0x66ddaddcf36ec70an,
                0x9c58c4b40ba837b3n,
                0x0ab24157b8073c29n,
                0xf757734e9ce16032n,
                0x212cdab26aafdde4n,
                0x9c201a35d25877bbn,
                0x1e406ba19c0d3e36n,
                0x5652af61d2a0a8f5n,
                0x9e3d6263d7aa9958n,
                0x2e93ee35938f995fn,
            ],
            [
                0x66ddaddcf36ec70an,
                0x3e546d67ae3d5776n,
                0x426748ea3acc8159n,
                0x98a2d83c9be8231bn,
                0x0eb821dca866d20bn,
                0x6f0bab9383ffc41en,
                0x65f59c4b8d7094een,
                0x041c58a2874bd8e3n,
                0xfa9fe8d7f5f46ccfn,
                0xd67b513bd6af6fb0n,
            ],
        ];
        for (let generalized = 0; generalized <= 1; generalized++) {
            for (let dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++) {
                // 1. Arrange
                const faure = new Faure(dimension, variantOf(generalized));
                const hash = new CharacterizationHash();

                // 2. Action
                const x = new Array<number>(MAXIMUM_DIMENSION).fill(0.0);
                for (let seed = 0; seed < 20000; seed++) {
                    faure.getPoint(seed, x);
                    for (let i = 0; i < dimension; i++) {
                        hash.addDouble(x[i]!);
                    }
                }

                // 3. Assert
                expect(hash.getHash(), `${generalized !== 0 ? "generalized" : "original"} dimension ${dimension}`).toBe(
                    expected[generalized]![dimension - 1],
                );
            }
        }
    }, 60_000);

    it("given_invalidDimension_when_constructed_then_fatalError", () => {
        // 1. Arrange
        vi.spyOn(console, "error").mockImplementation(() => {});
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(true);

        // 2. Action and 3. Assert
        expect(() => new Faure(0, FaureVariant.ORIGINAL)).toThrow(VSDKFatalException);
        expect(() => new Faure(0, FaureVariant.GENERALIZED)).toThrow(VSDKFatalException);
        expect(() => new Faure(MAXIMUM_DIMENSION + 1, FaureVariant.ORIGINAL)).toThrow(VSDKFatalException);
        expect(() => new Faure(MAXIMUM_DIMENSION + 1, FaureVariant.GENERALIZED)).toThrow(VSDKFatalException);
    });

    it("given_seedOutsideRange_when_pointRequested_then_fatalError", () => {
        // 1. Arrange
        vi.spyOn(console, "error").mockImplementation(() => {});
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(true);
        const faure = new Faure(4, FaureVariant.ORIGINAL);
        const last = faure.getMaximumSeed();
        const x = [0.0, 0.0, 0.0, 0.0];

        // 2. Action and 3. Assert
        expect(() => faure.getPoint(-1, x)).toThrow(VSDKFatalException);
        expect(() => faure.getPoint(last, x)).not.toThrow();
        expect(() => faure.getPoint(last + 1, x)).toThrow(VSDKFatalException);
    });

    // When fatal errors neither exit nor throw, an invalid dimension gives the 1D sequence in base 2
    it("given_invalidDimension_when_fatalErrorReturns_then_dimensionOneInBaseTwo", () => {
        // 1. Arrange
        vi.spyOn(console, "error").mockImplementation(() => {});
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(false);
        const dimensions = [-1, 0, MAXIMUM_DIMENSION + 1];

        for (let generalized = 0; generalized <= 1; generalized++) {
            const oracle = new FaureOracle(generalized !== 0, 1);
            for (const dimension of dimensions) {
                // 2. Action
                const faure = new Faure(dimension, variantOf(generalized));
                const x = [0.0];
                faure.getPoint(999, x);

                // 3. Assert
                expect(faure.getDimension(), `dimension ${dimension}`).toBe(1);
                expect(faure.getBase(), `dimension ${dimension}`).toBe(2);
                expect(faure.getSkip(), `dimension ${dimension}`).toBe(15);
                expect(x[0], `dimension ${dimension}`).toBe(oracle.point(999)[0]);
            }
        }
        Logger.setWithFatalExceptions(true);
    });

    // When fatal errors neither exit nor throw, a seed outside [0, getMaximumSeed()] leaves the point unchanged
    it("given_seedOutsideRange_when_fatalErrorReturns_then_pointUnchanged", () => {
        // 1. Arrange
        vi.spyOn(console, "error").mockImplementation(() => {});
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(false);
        const faure = new Faure(2, FaureVariant.GENERALIZED);
        const x = [-1.0, -2.0];

        // 2. Action
        faure.getPoint(-1, x);
        faure.getPoint(faure.getMaximumSeed() + 1, x);
        Logger.setWithFatalExceptions(true);

        // 3. Assert
        expect(x[0]).toBe(-1.0);
        expect(x[1]).toBe(-2.0);
    });
});
