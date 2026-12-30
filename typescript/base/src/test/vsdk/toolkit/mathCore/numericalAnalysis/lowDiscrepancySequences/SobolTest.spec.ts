import { afterEach, describe, expect, it, vi } from "vitest";
import { VSDKFatalException } from "vsdk/toolkit/common/VSDKFatalException.js";
import { Logger } from "vsdk/toolkit/common/logging/Logger.js";
import { Sobol } from "vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/Sobol.js";
import { SobolDirectionNumbers } from "vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/SobolDirectionNumbers.js";
import { CharacterizationHash } from "../CharacterizationHash.js";

/**
Translation of `cpp/base/src/test/vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/SobolTest.cpp`.
Every cpp `long long` of the oracle stays below 2^31, so the 32-bit
JavaScript bit operations are exact.
*/

// Documented limits: 5 dimensions, 30 bits, 65 leading points dropped
const MAXIMUM_DIMENSION = 5;
const NUMBER_OF_BITS = 30;
const SKIP = 64;

const BOTH_SETS = [SobolDirectionNumbers.RENDERPARK, SobolDirectionNumbers.BRATLEY_FOX_JOE_KUO];

/**
Point of the sequence from the definition [SOBO1967], [BRAT1988], [JOE2003]:
for the primitive polynomial x^d + a_1 x^(d-1) + ... + a_(d-1) x + 1 of
coordinate i, m_1..m_d are the initial values of the set and
  m_j = 2 a_1 m_(j-1) xor 4 a_2 m_(j-2) xor ... xor 2^(d-1) a_(d-1) m_(j-d+1)
        xor 2^d m_(j-d) xor m_(j-d);
a coordinate of degree 0 has every m_j = 1. Coordinate i is the xor of
m_j 2^-j over the 1 bits j of the Gray code of the index seed + 65.
The polynomials and initial values are written here from [BRAT1988] and the
Algorithm 659 data (POLY, VINIT), independently of the generator's tables
*/
class SobolOracle {
    private readonly dimension: number;
    private readonly oddIntegers: number[][];

    public constructor(dimension: number, set: SobolDirectionNumbers) {
        this.dimension = dimension;
        this.oddIntegers = [];
        for (let i = 0; i < MAXIMUM_DIMENSION; i++) {
            this.oddIntegers.push(new Array<number>(NUMBER_OF_BITS + 1).fill(0));
        }
        // RENDERPARK: x + 1, x^2 + x + 1, x^3 + x + 1, x^4 + x + 1, x^5 + x^2 + 1, all m_k = 1.
        // BRATLEY_FOX_JOE_KUO: all-ones coordinate, then x + 1, x^2 + x + 1,
        // x^3 + x + 1, x^3 + x^2 + 1 with VINIT rows (1), (1, 1), (1, 3, 7), (1, 1, 5).
        // interior[i][k - 1] is a_k, the coefficient of x^(d - k)
        const renderPark = set === SobolDirectionNumbers.RENDERPARK;
        const degreeRenderPark = [1, 2, 3, 4, 5];
        const interiorRenderPark = [
            [0, 0, 0, 0],
            [1, 0, 0, 0],
            [0, 1, 0, 0],
            [0, 0, 1, 0],
            [0, 0, 1, 0],
        ];
        const degreeBratleyFox = [0, 1, 2, 3, 3];
        const interiorBratleyFox = [
            [0, 0, 0, 0],
            [0, 0, 0, 0],
            [1, 0, 0, 0],
            [0, 1, 0, 0],
            [1, 0, 0, 0],
        ];
        const initialBratleyFox = [
            [0, 0, 0, 0, 0],
            [1, 0, 0, 0, 0],
            [1, 1, 0, 0, 0],
            [1, 3, 7, 0, 0],
            [1, 1, 5, 0, 0],
        ];
        for (let i = 0; i < dimension; i++) {
            const d = renderPark ? degreeRenderPark[i]! : degreeBratleyFox[i]!;
            const row = this.oddIntegers[i]!;
            for (let j = 1; j <= NUMBER_OF_BITS; j++) {
                if (d === 0) {
                    row[j] = 1;
                    continue;
                }
                if (j <= d) {
                    row[j] = renderPark ? 1 : initialBratleyFox[i]![j - 1]!;
                    continue;
                }
                let value = row[j - d]! ^ (row[j - d]! << d);
                for (let k = 1; k < d; k++) {
                    if ((renderPark ? interiorRenderPark[i]![k - 1]! : interiorBratleyFox[i]![k - 1]!) !== 0) {
                        value ^= row[j - k]! << k;
                    }
                }
                row[j] = value;
            }
        }
    }

    public getM(i: number, j: number): number {
        return this.oddIntegers[i]![j]!;
    }

    public point(seed: number, x: number[]): void {
        const n = (seed + SKIP + 1) >>> 0;
        const gray = (n ^ (n >>> 1)) >>> 0;
        for (let i = 0; i < this.dimension; i++) {
            // Fixed point with NUMBER_OF_BITS fraction bits: m_j 2^-j = m_j 2^(B - j) / 2^B
            let sum = 0;
            for (let j = 1; j <= NUMBER_OF_BITS; j++) {
                if (((gray >>> (j - 1)) & 1) !== 0) {
                    sum ^= this.oddIntegers[i]![j]! << (NUMBER_OF_BITS - j);
                }
            }
            x[i] = sum / (1 << NUMBER_OF_BITS);
        }
    }

    /**
    Coordinate i of the natural-order point of index g, before the Gray code
    ordering: the xor of m_j 2^-j over the 1 bits j of g, as an integer with
    NUMBER_OF_BITS fraction bits
    */
    public naturalOrderCoordinate(i: number, g: number): number {
        let sum = 0;
        for (let j = 1; j <= NUMBER_OF_BITS; j++) {
            if (((g >>> (j - 1)) & 1) !== 0) {
                sum ^= this.oddIntegers[i]![j]! << (NUMBER_OF_BITS - j);
            }
        }
        return sum;
    }
}

/**
Two seeds whose indices seed + 65 have Gray codes that differ only in bit
j - 1: a base index of 128 (Gray code 192) and the index whose Gray code is
192 xor 2^(j - 1), j = 1 .. 7. Both seeds are nonnegative. The cpp
out-parameters seed1 and seed2 are one-element arrays
*/
function seedsDifferingInGrayBit(j: number, seed1: number[], seed2: number[]): void {
    const baseIndex = 128;
    const grayCode = (baseIndex ^ (baseIndex >>> 1) ^ (1 << (j - 1))) >>> 0;
    // Inverse Gray code: prefix xor of the bits from the top
    let index = 0;
    for (let g = grayCode; g !== 0; g >>>= 1) {
        index = (index ^ g) >>> 0;
    }
    seed1[0] = baseIndex - SKIP - 1;
    seed2[0] = index - SKIP - 1;
}

// Coordinate in [0, 1) as an integer with NUMBER_OF_BITS fraction bits (exact)
function toInteger(x: number): number {
    return Math.trunc(x * (1 << NUMBER_OF_BITS));
}

/**
True when the 2^m points, coordinates as integers with NUMBER_OF_BITS
fraction bits, form a (t, m, 2)-net in base 2: every elementary interval
[p 2^-d1, (p + 1) 2^-d1) x [q 2^-d2, (q + 1) 2^-d2) with d1 + d2 = m - t
holds exactly 2^t points
*/
function isNet(points: readonly (readonly [number, number])[], numberOfBits: number, m: number, t: number): boolean {
    const q = m - t;
    for (let d1 = 0; d1 <= q; d1++) {
        const d2 = q - d1;
        const hits = new Array<number>(1 << q).fill(0);
        for (const p of points) {
            // cpp shifts a long long by numberOfBits = 30 when d1 or d2 is 0: the result is 0
            const first = d1 === 0 ? 0 : p[0] >>> (numberOfBits - d1);
            const second = d2 === 0 ? 0 : p[1] >>> (numberOfBits - d2);
            hits[(first << d2) | second]!++;
        }
        for (const count of hits) {
            if (count !== 1 << t) {
                return false;
            }
        }
    }
    return true;
}

/**
Coordinates 0 and 1 of the aligned blocks of 2^m points, m = 1 .. 10, whose
indices seed + 65 are j 2^m .. (j + 1) 2^m - 1: the first block past the
skipped points, the next one, and one near 2^29
*/
function alignedBlocksOfFirstTwoCoordinates(sobol: Sobol, mOfBlock: number[]): [number, number][][] {
    const blocks: [number, number][][] = [];
    for (let m = 1; m <= 10; m++) {
        const size = 1 << m;
        const firstAligned = Math.trunc((SKIP + 1 + size - 1) / size) * size;
        const starts = [firstAligned, firstAligned + size, (1 << 29) + 3 * size];
        for (const start of starts) {
            const points: [number, number][] = [];
            for (let index = start; index < start + size; index++) {
                const x = [0.0, 0.0];
                sobol.getPoint(index - SKIP - 1, x);
                points.push([toInteger(x[0]!), toInteger(x[1]!)]);
            }
            blocks.push(points);
            mOfBlock.push(m);
        }
    }
    return blocks;
}

/** std::sort order of std::vector<long long>: lexicographic */
function lexicographic(a: readonly number[], b: readonly number[]): number {
    for (let i = 0; i < a.length && i < b.length; i++) {
        if (a[i] !== b[i]) {
            return a[i]! - b[i]!;
        }
    }
    return a.length - b.length;
}

describe("SobolTest", () => {
    afterEach(() => {
        Logger.setWithSystemExit(true);
        Logger.setWithFatalExceptions(true);
        vi.restoreAllMocks();
    });

    it("given_everyDimensionAndSet_when_constructed_then_gettersDescribeTheSequence", () => {
        for (const set of BOTH_SETS) {
            for (let dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++) {
                // 1. Arrange and 2. Action
                const sobol = new Sobol(dimension, set);

                // 3. Assert
                expect(sobol.getDimension()).toBe(dimension);
                expect(sobol.getDirectionNumberSet()).toBe(set);
                expect(sobol.getSkip()).toBe(SKIP);
                expect(sobol.getMaximumSeed()).toBe((1 << NUMBER_OF_BITS) - 1 - SKIP - 1);
            }
        }
    });

    it("given_eachSet_when_pointsGenerated_then_matchRecurrenceDefinition", () => {
        for (const set of BOTH_SETS) {
            // 1. Arrange
            const sobol = new Sobol(MAXIMUM_DIMENSION, set);
            const oracle = new SobolOracle(MAXIMUM_DIMENSION, set);
            const seeds: number[] = [];
            for (let seed = 0; seed < 100000; seed++) {
                seeds.push(seed);
            }
            for (let seed = sobol.getMaximumSeed() - 1000; seed <= sobol.getMaximumSeed(); seed++) {
                seeds.push(seed);
            }

            const x = new Array<number>(MAXIMUM_DIMENSION).fill(0.0);
            const expected = new Array<number>(MAXIMUM_DIMENSION).fill(0.0);
            for (const seed of seeds) {
                // 2. Action
                sobol.getPoint(seed, x);
                oracle.point(seed, expected);

                // 3. Assert (expect is only reached on a failure)
                for (let i = 0; i < MAXIMUM_DIMENSION; i++) {
                    if (x[i] !== expected[i]) {
                        expect(x[i], `set ${set as number} seed ${seed} coordinate ${i}`).toBe(expected[i]);
                    }
                }
            }
        }
    }, 60_000);

    /**
    Points whose Gray code indices differ only in bit j - 1 differ, in each
    coordinate, by the direction number m_j 2^-j (xor of the fraction bits).
    RenderPark set, first coordinate: polynomial x + 1 with m_1 = 1 gives
    m = 1, 3, 5, 15, 17, 51 (the Pascal triangle mod 2)
    */
    it("given_renderParkSet_when_grayCodesDifferInOneBit_then_directionNumbersOfPolynomialXPlus1", () => {
        // 1. Arrange
        const sobol = new Sobol(1, SobolDirectionNumbers.RENDERPARK);
        const expected = [1, 3, 5, 15, 17, 51];

        for (let j = 1; j <= 6; j++) {
            // 2. Action
            const seed1 = [0];
            const seed2 = [0];
            seedsDifferingInGrayBit(j, seed1, seed2);
            expect(seed1[0]).toBeGreaterThanOrEqual(0);
            expect(seed2[0]).toBeGreaterThanOrEqual(0);
            const x1 = [0.0];
            const x2 = [0.0];
            sobol.getPoint(seed1[0]!, x1);
            sobol.getPoint(seed2[0]!, x2);

            // 3. Assert
            expect(toInteger(x1[0]!) ^ toInteger(x2[0]!), `m_${j}`).toBe(expected[j - 1]! << (NUMBER_OF_BITS - j));
        }
    });

    /**
    [BRAT1988] section 2, worked example with the polynomial x^3 + x + 1 and
    m_1, m_2, m_3 = 1, 3, 7: the recurrence gives m_4 = 5 and m_5 = 7 (v_4 =
    0.0101, v_5 = 0.00111 in binary). In the Bratley-Fox set that polynomial is
    coordinate 4
    */
    it("given_bratleyFoxSet_when_directionNumbersOfX3PlusXPlus1_then_matchWorkedExample", () => {
        // 1. Arrange
        const sobol = new Sobol(4, SobolDirectionNumbers.BRATLEY_FOX_JOE_KUO);
        const expected = [1, 3, 7, 5, 7];

        for (let j = 1; j <= 5; j++) {
            // 2. Action
            const seed1 = [0];
            const seed2 = [0];
            seedsDifferingInGrayBit(j, seed1, seed2);
            expect(seed1[0]).toBeGreaterThanOrEqual(0);
            expect(seed2[0]).toBeGreaterThanOrEqual(0);
            const x1 = [0.0, 0.0, 0.0, 0.0];
            const x2 = [0.0, 0.0, 0.0, 0.0];
            sobol.getPoint(seed1[0]!, x1);
            sobol.getPoint(seed2[0]!, x2);

            // 3. Assert
            expect(toInteger(x1[3]!) ^ toInteger(x2[3]!), `m_${j}`).toBe(expected[j - 1]! << (NUMBER_OF_BITS - j));
        }
        // The oracle's recurrence gives the same numbers, for every j
        const oracle = new SobolOracle(4, SobolDirectionNumbers.BRATLEY_FOX_JOE_KUO);
        for (let j = 1; j <= 5; j++) {
            expect(oracle.getM(3, j), `m_${j}`).toBe(expected[j - 1]);
        }
    });

    // The first coordinate of the Bratley-Fox set (every m_j = 1) is the van der
    // Corput sequence of the Gray code index
    it("given_bratleyFoxSet_when_firstCoordinate_then_radicalInverseOfGrayIndex", () => {
        // 1. Arrange
        const sobol = new Sobol(1, SobolDirectionNumbers.BRATLEY_FOX_JOE_KUO);
        const x = [0.0];

        for (let seed = 0; seed < 100000; seed++) {
            // 2. Action
            sobol.getPoint(seed, x);

            // 3. Assert
            const n = (seed + SKIP + 1) >>> 0;
            let gray = (n ^ (n >>> 1)) >>> 0;
            let expected = 0.0;
            let f = 0.5;
            for (let k = 0; k < NUMBER_OF_BITS; k++, gray >>>= 1, f *= 0.5) {
                expected += (gray & 1) * f;
            }
            if (x[0] !== expected) {
                expect(x[0], `seed ${seed}`).toBe(expected);
            }
        }
    });

    /**
    Sobol sequences are (t, s)-sequences in base 2: every aligned block of 2^k
    points has one point in each of the 2^k cells of each 1D projection
    */
    it("given_eachSetAndCoordinate_when_alignedBlockOfPoints_then_oneInEachCell", () => {
        for (const set of BOTH_SETS) {
            // 1. Arrange
            const sobol = new Sobol(MAXIMUM_DIMENSION, set);
            const n = 1024;
            // Index seed + SKIP + 1 multiple of n
            const firstSeed = n - SKIP - 1;

            for (let i = 0; i < MAXIMUM_DIMENSION; i++) {
                const hits = new Array<number>(n).fill(0);

                // 2. Action
                for (let seed = firstSeed; seed < firstSeed + n; seed++) {
                    const x = new Array<number>(MAXIMUM_DIMENSION).fill(0.0);
                    sobol.getPoint(seed, x);
                    hits[Math.trunc(x[i]! * n)]!++;
                }

                // 3. Assert
                for (let c = 0; c < n; c++) {
                    expect(hits[c], `set ${set as number} coordinate ${i} cell ${c}`).toBe(1);
                }
            }
        }
    }, 60_000);

    it("given_eachSet_when_pointsGenerated_then_allInUnitInterval", () => {
        for (const set of BOTH_SETS) {
            // 1. Arrange
            const sobol = new Sobol(MAXIMUM_DIMENSION, set);
            const x = new Array<number>(MAXIMUM_DIMENSION).fill(0.0);

            for (let seed = 0; seed < 100000; seed++) {
                // 2. Action
                sobol.getPoint(seed, x);

                // 3. Assert (expect is only reached on a failure)
                for (let i = 0; i < MAXIMUM_DIMENSION; i++) {
                    if (!(x[i]! >= 0.0 && x[i]! < 1.0)) {
                        expect(x[i]).toBeGreaterThanOrEqual(0.0);
                        expect(x[i]).toBeLessThan(1.0);
                    }
                }
            }
        }
    });

    // Hashes of the first 200000 points from the static implementation before its immutable
    // redesign (RenderPark, 2026), which always used the RenderPark set
    it("given_renderParkSet_when_pointsHashed_then_matchPreRedesignOutput", () => {
        const expected = [
            0xb27eb5f7c5c0cf46n,
            0xeeec986d777c1ffen,
            0x2c2e2e658975096en,
            0xf95de14ff2e729b4n,
            0xf69f1a41813040e7n,
        ];
        for (let dimension = 1; dimension <= MAXIMUM_DIMENSION; dimension++) {
            // 1. Arrange
            const sobol = new Sobol(dimension, SobolDirectionNumbers.RENDERPARK);
            const hash = new CharacterizationHash();
            const x = new Array<number>(MAXIMUM_DIMENSION).fill(0.0);

            // 2. Action
            for (let seed = 0; seed < 200000; seed++) {
                sobol.getPoint(seed, x);
                for (let i = 0; i < dimension; i++) {
                    hash.addDouble(x[i]!);
                }
            }

            // 3. Assert
            expect(hash.getHash(), `dimension ${dimension}`).toBe(expected[dimension - 1]);
        }
    }, 60_000);

    // Fixed bug: seeds up to 2^31 - 66 were accepted, but an index of 2^30 or
    // more reads a direction number past the NUMBER_OF_BITS of each coordinate
    it("given_maximumSeed_when_indexComputed_then_fitsNumberOfBits", () => {
        // 1. Arrange and 2. Action
        const sobol = new Sobol(1, SobolDirectionNumbers.RENDERPARK);
        const lastIndex = sobol.getMaximumSeed() + sobol.getSkip() + 1;

        // 3. Assert
        expect(lastIndex).toBe((1 << NUMBER_OF_BITS) - 1);
    });

    it("given_invalidDimension_when_constructed_then_fatalError", () => {
        // 1. Arrange
        vi.spyOn(console, "error").mockImplementation(() => {});
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(true);

        // 2. Action and 3. Assert
        for (const set of BOTH_SETS) {
            expect(() => new Sobol(0, set)).toThrow(VSDKFatalException);
            expect(() => new Sobol(MAXIMUM_DIMENSION + 1, set)).toThrow(VSDKFatalException);
        }
    });

    it("given_seedOutsideRange_when_pointRequested_then_fatalError", () => {
        // 1. Arrange
        vi.spyOn(console, "error").mockImplementation(() => {});
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(true);
        const sobol = new Sobol(2, SobolDirectionNumbers.BRATLEY_FOX_JOE_KUO);
        const x = [0.0, 0.0];

        // 2. Action and 3. Assert
        expect(() => sobol.getPoint(-1, x)).toThrow(VSDKFatalException);
        expect(() => sobol.getPoint(sobol.getMaximumSeed(), x)).not.toThrow();
        expect(() => sobol.getPoint(sobol.getMaximumSeed() + 1, x)).toThrow(VSDKFatalException);
    });

    /**
    Antonov-Saleev [ANTO1979], [BRAT1988]: in Gray code order, consecutive
    points differ in one direction number, the one of the lowest 0 bit c of
    the index n = seed + 65 (n and n + 1 have Gray codes that differ in bit c):
    x(n + 1) = x(n) xor m_c 2^-c
    */
    it("given_consecutiveSeeds_when_pointsCompared_then_differByOneDirectionNumber", () => {
        for (const set of BOTH_SETS) {
            // 1. Arrange
            const sobol = new Sobol(MAXIMUM_DIMENSION, set);
            const oracle = new SobolOracle(MAXIMUM_DIMENSION, set);
            const seeds: number[] = [];
            for (let seed = 0; seed < 70000; seed++) {
                seeds.push(seed);
            }
            for (let seed = sobol.getMaximumSeed() - 1000; seed < sobol.getMaximumSeed(); seed++) {
                seeds.push(seed);
            }

            const x = new Array<number>(MAXIMUM_DIMENSION).fill(0.0);
            const next = new Array<number>(MAXIMUM_DIMENSION).fill(0.0);
            for (const seed of seeds) {
                // 2. Action
                sobol.getPoint(seed, x);
                sobol.getPoint(seed + 1, next);

                // 3. Assert (expect is only reached on a failure)
                const n = (seed + SKIP + 1) >>> 0;
                let c = 1;
                while (((n >>> (c - 1)) & 1) !== 0) {
                    c++;
                }
                for (let i = 0; i < MAXIMUM_DIMENSION; i++) {
                    const difference = toInteger(next[i]!) ^ toInteger(x[i]!);
                    const expected = oracle.getM(i, c) << (NUMBER_OF_BITS - c);
                    if (difference !== expected) {
                        expect(difference, `set ${set as number} seed ${seed} coordinate ${i}`).toBe(expected);
                    }
                }
            }
        }
    });

    /**
    The Gray code g(n) = n xor (n >> 1) maps the aligned block of indices
    j 2^m .. (j + 1) 2^m - 1 onto the aligned block of g(j): the Gray code
    order only permutes the points of each block of the natural order
    */
    it("given_alignedBlock_when_grayCodeOrdered_then_sameSetAsNaturalOrderBlock", () => {
        for (const set of BOTH_SETS) {
            // 1. Arrange
            const sobol = new Sobol(MAXIMUM_DIMENSION, set);
            const oracle = new SobolOracle(MAXIMUM_DIMENSION, set);
            const m = 9;
            const size = 1 << m;
            const blocks = [1, 2, 77777];

            for (const j of blocks) {
                const grayOrder: number[][] = [];
                const naturalOrder: number[][] = [];
                const grayBlock = j ^ (j >>> 1);

                // 2. Action
                for (let r = 0; r < size; r++) {
                    const x = new Array<number>(MAXIMUM_DIMENSION).fill(0.0);
                    sobol.getPoint(j * size + r - SKIP - 1, x);
                    const gray: number[] = [];
                    const natural: number[] = [];
                    for (let i = 0; i < MAXIMUM_DIMENSION; i++) {
                        gray.push(toInteger(x[i]!));
                        natural.push(oracle.naturalOrderCoordinate(i, grayBlock * size + r));
                    }
                    grayOrder.push(gray);
                    naturalOrder.push(natural);
                }
                grayOrder.sort(lexicographic);
                naturalOrder.sort(lexicographic);

                // 3. Assert
                expect(grayOrder, `set ${set as number} block ${j}`).toEqual(naturalOrder);
            }
        }
    });

    /**
    The first two coordinates of the Bratley-Fox set are the van der Corput
    sequence (every m_j = 1) and the one of x + 1 (the Pascal matrix mod 2),
    the 2D Faure sequence in base 2: every aligned block of 2^m points is a
    (0, m, 2)-net, t = 0 being the smallest possible
    */
    it("given_bratleyFoxSet_when_alignedBlocksOfFirstTwoCoordinates_then_zeroMNets", () => {
        // 1. Arrange
        const sobol = new Sobol(2, SobolDirectionNumbers.BRATLEY_FOX_JOE_KUO);
        const mOfBlock: number[] = [];

        // 2. Action
        const blocks = alignedBlocksOfFirstTwoCoordinates(sobol, mOfBlock);

        // 3. Assert
        for (let b = 0; b < blocks.length; b++) {
            expect(isNet(blocks[b]!, NUMBER_OF_BITS, mOfBlock[b]!, 0), `block ${b} m ${mOfBlock[b]}`).toBe(true);
        }
    });

    /**
    The first two coordinates of the RenderPark set use x + 1 and x^2 + x + 1
    with every initial m_k = 1: measured on aligned blocks of 2^m points,
    m = 1 .. 10, the smallest t for which all of them are (t, m, 2)-nets is
    t = 1 (the Sobol' bound for these degrees, (1 - 1) + (2 - 1)); some blocks
    are not (0, m, 2)-nets
    */
    it("given_renderParkSet_when_alignedBlocksOfFirstTwoCoordinates_then_oneMNetsButNotAllZeroMNets", () => {
        // 1. Arrange
        const sobol = new Sobol(2, SobolDirectionNumbers.RENDERPARK);
        const mOfBlock: number[] = [];

        // 2. Action
        const blocks = alignedBlocksOfFirstTwoCoordinates(sobol, mOfBlock);

        // 3. Assert
        let zeroNets = 0;
        for (let b = 0; b < blocks.length; b++) {
            expect(isNet(blocks[b]!, NUMBER_OF_BITS, mOfBlock[b]!, 1), `block ${b} m ${mOfBlock[b]}`).toBe(true);
            zeroNets += isNet(blocks[b]!, NUMBER_OF_BITS, mOfBlock[b]!, 0) ? 1 : 0;
        }
        expect(zeroNets).toBeLessThan(blocks.length);
    });

    // When fatal errors neither exit nor throw, an invalid dimension gives the 1D sequence
    it("given_invalidDimension_when_fatalErrorReturns_then_dimensionOne", () => {
        // 1. Arrange
        vi.spyOn(console, "error").mockImplementation(() => {});
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(false);
        const dimensions = [-1, 0, MAXIMUM_DIMENSION + 1];

        for (const set of BOTH_SETS) {
            const oracle = new SobolOracle(1, set);
            for (const dimension of dimensions) {
                // 2. Action
                const sobol = new Sobol(dimension, set);
                const x = [0.0];
                const expected = [0.0];
                sobol.getPoint(4321, x);
                oracle.point(4321, expected);

                // 3. Assert
                expect(sobol.getDimension(), `dimension ${dimension}`).toBe(1);
                expect(x[0], `dimension ${dimension}`).toBe(expected[0]);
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
        const sobol = new Sobol(2, SobolDirectionNumbers.RENDERPARK);
        const x = [-1.0, -2.0];

        // 2. Action
        sobol.getPoint(-1, x);
        sobol.getPoint(sobol.getMaximumSeed() + 1, x);
        Logger.setWithFatalExceptions(true);

        // 3. Assert
        expect(x[0]).toBe(-1.0);
        expect(x[1]).toBe(-2.0);
    });
});
