import { expect } from "vitest";
import { Niederreiter31 } from "vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/Niederreiter31.js";
import { Niederreiter63 } from "vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/Niederreiter63.js";

/**
A Niederreiter generator seen with bigint indices and components: the
template parameter `Generator` of the cpp `NiederreiterTestSupport`. Every
operation of the checks below either stays below 2^63 or is masked to fewer
bits than the index type, so unbounded bigint arithmetic gives the cpp
`unsigned` and `unsigned long long` results for both generators.
*/
export interface NiederreiterGeneratorView {
    getDimension(): number;
    getNumberOfBits(): number;
    getSkip(): bigint;
    getPoint(index: bigint, point: bigint[]): void;
    getNextPointInRange(
        index: bigint[],
        direction: number,
        nmsb: number,
        msb1: bigint,
        rmsb2: bigint,
        point: bigint[],
    ): boolean;
    foldSample(xi1: bigint[], xi2: bigint[]): void;
}

/** The 31-bit generator, its number indices and components converted to bigints */
export function viewOf31(generator: Niederreiter31): NiederreiterGeneratorView {
    const toBigInts = (from: Niederreiter31.Point, to: bigint[]): void => {
        for (let c = 0; c < 4; c++) {
            to[c] = BigInt(from[c]!);
        }
    };
    return {
        getDimension: () => generator.getDimension(),
        getNumberOfBits: () => generator.getNumberOfBits(),
        getSkip: () => BigInt(generator.getSkip()),
        getPoint: (index, point) => {
            const point31: Niederreiter31.Point = [0, 0, 0, 0];
            generator.getPoint(Number(index), point31);
            toBigInts(point31, point);
        },
        getNextPointInRange: (index, direction, nmsb, msb1, rmsb2, point) => {
            const index31 = [Number(index[0]!)];
            const point31: Niederreiter31.Point = [
                Number(point[0]!),
                Number(point[1]!),
                Number(point[2]!),
                Number(point[3]!),
            ];
            const found = generator.getNextPointInRange(index31, direction, nmsb, Number(msb1), Number(rmsb2), point31);
            index[0] = BigInt(index31[0]!);
            toBigInts(point31, point);
            return found;
        },
        foldSample: (xi1, xi2) => {
            const u = [Number(xi1[0]!)];
            const v = [Number(xi2[0]!)];
            generator.foldSample(u, v);
            xi1[0] = BigInt(u[0]!);
            xi2[0] = BigInt(v[0]!);
        },
    };
}

/** The 63-bit generator, whose indices and components are bigints already */
export function viewOf63(generator: Niederreiter63): NiederreiterGeneratorView {
    return {
        getDimension: () => generator.getDimension(),
        getNumberOfBits: () => generator.getNumberOfBits(),
        getSkip: () => generator.getSkip(),
        getPoint: (index, point) => generator.getPoint(index, point as Niederreiter63.Point),
        getNextPointInRange: (index, direction, nmsb, msb1, rmsb2, point) =>
            generator.getNextPointInRange(index, direction, nmsb, msb1, rmsb2, point as Niederreiter63.Point),
        foldSample: (xi1, xi2) => generator.foldSample(xi1, xi2),
    };
}

function newPoint(): bigint[] {
    return [0n, 0n, 0n, 0n];
}

/**
Checks shared by the tests of Niederreiter31 and Niederreiter63, written
from the definitions of [NIED1988], [BRAT1992] and the dyadic boxes of
NiederreiterCore::nextInRange, independently of the generator code

Port of the cpp test helper `NiederreiterTestSupport<Generator>`, over a
NiederreiterGeneratorView. GoogleTest ASSERT_* inside long loops are
checked first and reach `expect` only on a failure, which keeps the loops
fast and still stops at the first failure with its message.
*/
export class NiederreiterTestSupport {
    /** numberOfBits-bit radical inverse: bit k of n goes to bit numberOfBits - 1 - k */
    public static mirroredBits(n: bigint, numberOfBits: number): bigint {
        let result = 0n;
        for (let k = 0; k < numberOfBits; k++) {
            if (((n >> BigInt(k)) & 1n) !== 0n) {
                result |= 1n << BigInt(numberOfBits - 1 - k);
            }
        }
        return result;
    }

    /** 2^numberOfBits */
    public static rangeSize(generator: NiederreiterGeneratorView): bigint {
        return 1n << BigInt(generator.getNumberOfBits());
    }

    /**
    True when the first two components lie in the dyadic box of
    getNextPointInRange: the nmsb most significant bits of component 0 are
    those of the radical inverse of msb1, and those of component 1 are rmsb2
    */
    public static inBox(
        point: readonly bigint[],
        numberOfBits: number,
        nmsb: number,
        msb1: bigint,
        rmsb2: bigint,
    ): boolean {
        if (nmsb === 0) {
            return true;
        }
        const shift = BigInt(numberOfBits - nmsb);
        const mask = (1n << BigInt(nmsb)) - 1n;
        return (
            point[0]! >> shift === NiederreiterTestSupport.mirroredBits(msb1 & mask, numberOfBits) >> shift &&
            point[1]! >> shift === rmsb2 >> shift
        );
    }

    /**
    For every box of up to nmsb = 4 bits and several start indices, in both
    directions: the point found lies in the box, equals getPoint of the index
    returned, and no index between the start and it has a point in the box
    */
    public static checkRangeSearch(generator: NiederreiterGeneratorView): void {
        const bits = generator.getNumberOfBits();
        for (let nmsb = 0; nmsb <= 4; nmsb++) {
            const cells = 1n << BigInt(2 * nmsb);
            for (let cell = 0n; cell < cells; cell += 1n + cells / 16n) {
                const msb1 = cell & ((1n << BigInt(nmsb)) - 1n);
                const rmsb2 = nmsb !== 0 ? (cell >> BigInt(nmsb)) << BigInt(bits - nmsb) : 0n;
                for (let start = 5000n; start < 200000n; start += 48611n) {
                    for (let direction = -1; direction <= 1; direction += 2) {
                        const index = [start];
                        const point = newPoint();
                        expect(generator.getNextPointInRange(index, direction, nmsb, msb1, rmsb2, point)).toBe(true);
                        expect(
                            NiederreiterTestSupport.inBox(point, bits, nmsb, msb1, rmsb2),
                            `nmsb ${nmsb} cell ${cell}`,
                        ).toBe(true);
                        const expected = newPoint();
                        generator.getPoint(index[0]!, expected);
                        for (let c = 0; c < generator.getDimension(); c++) {
                            expect(point[c]).toBe(expected[c]);
                        }
                        const first = direction > 0 ? start : index[0]! + 1n;
                        const last = direction > 0 ? index[0]! : start + 1n;
                        if (direction > 0) {
                            expect(index[0]! >= start).toBe(true);
                        } else {
                            expect(index[0]! <= start).toBe(true);
                        }
                        const other = newPoint();
                        for (let skipped = first; skipped < last; skipped++) {
                            generator.getPoint(skipped, other);
                            if (NiederreiterTestSupport.inBox(other, bits, nmsb, msb1, rmsb2)) {
                                expect.fail(
                                    `index ${skipped} in the box was skipped, nmsb ${nmsb} cell ${cell}` +
                                        ` start ${start} direction ${direction}`,
                                );
                            }
                        }
                    }
                }
            }
        }
    }

    /** Each component alone: an aligned block of 2^k points has one point in each of 2^k cells */
    public static checkComponentStratification(generator: NiederreiterGeneratorView): void {
        const k = 10;
        const n = 1n << BigInt(k);
        // The skip is a multiple of n, so index 0 starts an aligned block
        expect(generator.getSkip() % n).toBe(0n);
        const point = newPoint();
        for (let c = 0; c < generator.getDimension(); c++) {
            const hits = new Array<number>(Number(n)).fill(0);
            for (let index = 0n; index < n; index++) {
                generator.getPoint(index, point);
                hits[Number(point[c]! >> BigInt(generator.getNumberOfBits() - k))]!++;
            }
            for (let cell = 0; cell < Number(n); cell++) {
                expect(hits[cell], `component ${c} cell ${cell}`).toBe(1);
            }
        }
    }

    /**
    The folded point lies in the standard triangle (u + v <= 2^NBITS) and
    its bit 0 is 1, so it is not on a cell boundary (folding mirrors the
    lower bits, which turns the 01 set first into 11); points whose
    coordinates have no common 1 bit above bit 0 are already in the triangle
    and keep their coordinates, with the two lowest bits set to 01
    */
    public static checkFolding(generator: NiederreiterGeneratorView, multiplier1: bigint, multiplier2: bigint): void {
        const size = NiederreiterTestSupport.rangeSize(generator);
        for (let n = 0n; n < 100000n; n++) {
            const u = [(n * multiplier1) & (size - 1n)];
            const v = [(n * multiplier2) & (size - 1n)];
            const u01 = (u[0]! & ~3n) | 1n;
            const v01 = (v[0]! & ~3n) | 1n;
            const alreadyInside = (u01 & v01 & ~1n) === 0n;
            generator.foldSample(u, v);
            const ok =
                (u[0]! & 1n) === 1n &&
                (v[0]! & 1n) === 1n &&
                u[0]! + v[0]! <= size &&
                (!alreadyInside || (u[0] === u01 && v[0] === v01));
            if (!ok) {
                expect(u[0]! & 1n).toBe(1n);
                expect(v[0]! & 1n).toBe(1n);
                expect(u[0]! + v[0]! <= size, `n ${n}`).toBe(true);
                if (alreadyInside) {
                    expect(u[0]).toBe(u01);
                    expect(v[0]).toBe(v01);
                }
            }
        }
    }

    /**
    True when the first two components of the points form a (t, m, 2)-net in
    base 2: every elementary interval [p 2^-d1, (p + 1) 2^-d1) x
    [q 2^-d2, (q + 1) 2^-d2) with d1 + d2 = m - t holds exactly 2^t points
    */
    public static isNet(points: readonly (readonly bigint[])[], numberOfBits: number, m: number, t: number): boolean {
        const q = m - t;
        for (let d1 = 0; d1 <= q; d1++) {
            const d2 = q - d1;
            const hits = new Array<number>(1 << q).fill(0);
            for (const p of points) {
                // A shift by the full width is undefined: 0 bits give cell 0
                const cell1 = d1 !== 0 ? p[0]! >> BigInt(numberOfBits - d1) : 0n;
                const cell2 = d2 !== 0 ? p[1]! >> BigInt(numberOfBits - d2) : 0n;
                hits[Number((cell1 << BigInt(d2)) | cell2)]!++;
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
    [NIED1988]: a base-2 Niederreiter sequence is a (t, s)-sequence, so every
    aligned block of 2^m points, m > t, is a (t, m, s)-net. Its first two
    components use the polynomials x (identity matrix: the van der Corput
    sequence) and x + 1 (the Pascal matrix mod 2), so in 2D t = 0: checked
    for m = 1 .. 12 on the blocks starting at index 0 (the skip is a multiple
    of 2^12), at 5 2^m and at farStart
    */
    public static checkFirstTwoComponentsAreZeroMNets(generator: NiederreiterGeneratorView, farStart: bigint): void {
        expect(generator.getSkip() % (1n << 12n)).toBe(0n);
        for (let m = 1; m <= 12; m++) {
            const size = 1n << BigInt(m);
            const starts = [0n, 5n * size, farStart];
            for (const start of starts) {
                const points: bigint[][] = [];
                for (let index = start; index < start + size; index++) {
                    const point = newPoint();
                    generator.getPoint(index, point);
                    points.push(point.slice(0, 2));
                }
                expect(
                    NiederreiterTestSupport.isNet(points, generator.getNumberOfBits(), m, 0),
                    `m ${m} start ${start}`,
                ).toBe(true);
            }
        }
    }

    /**
    Sequential definition of a digital sequence without Gray code [BRAT1992]:
    the point of the unskipped index i is the xor of the columns c_k of the
    generator matrices over the 1 bits k of i, so going from i to i + 1,
    which flips the trailing 1 bits of i and the 0 above them, xors the
    columns of those bits. The columns are read once through single-bit
    unskipped indices (the skip is a power of 2, its bit s apart):
    c_s = P(0), c_k = P(2^k) xor P(0) for k < s, c_k = P(2^k - skip) for k > s.
    The walk starts from the xor of the columns of start + skip, and every
    point is compared with the random access getPoint
    */
    public static checkSequentialDefinition(generator: NiederreiterGeneratorView, start: bigint, count: bigint): void {
        const bits = generator.getNumberOfBits();
        const skip = generator.getSkip();
        expect(skip & (skip - 1n)).toBe(0n);
        const columns: bigint[][] = [];
        const origin = newPoint();
        generator.getPoint(0n, origin);
        for (let k = 0; k < bits; k++) {
            const bit = 1n << BigInt(k);
            const point = newPoint();
            const column = newPoint();
            if (bit < skip) {
                generator.getPoint(bit, point);
                for (let c = 0; c < 4; c++) {
                    column[c] = point[c]! ^ origin[c]!;
                }
            } else {
                generator.getPoint(bit - skip, point);
                for (let c = 0; c < 4; c++) {
                    column[c] = point[c]!;
                }
            }
            columns.push(column);
        }

        const state = newPoint();
        const first = start + skip;
        for (let k = 0; k < bits; k++) {
            if (((first >> BigInt(k)) & 1n) !== 0n) {
                for (let c = 0; c < 4; c++) {
                    state[c] = state[c]! ^ columns[k]![c]!;
                }
            }
        }
        const point = newPoint();
        for (let n = start; n < start + count; n++) {
            generator.getPoint(n, point);
            for (let c = 0; c < 4; c++) {
                if (point[c] !== state[c]) {
                    expect(point[c], `index ${n} component ${c}`).toBe(state[c]);
                }
            }
            const i = n + skip;
            for (let k = 0; k < bits; k++) {
                for (let c = 0; c < 4; c++) {
                    state[c] = state[c]! ^ columns[k]![c]!;
                }
                if (((i >> BigInt(k)) & 1n) === 0n) {
                    break;
                }
            }
        }
    }

    /**
    The generator matrix of component 1 (polynomial x + 1) is the Pascal
    matrix mod 2 [NIED1988], [BRAT1992]: bit k of the unskipped index i
    contributes binomial(k, j) mod 2 to the digit j of the component, the
    digit j being bit numberOfBits - 1 - j
    */
    public static checkSecondComponentIsPascalMatrixProduct(
        generator: NiederreiterGeneratorView,
        multiplier: bigint,
    ): void {
        const bits = generator.getNumberOfBits();
        const pascal: number[][] = [];
        for (let k = 0; k < bits; k++) {
            pascal.push(new Array<number>(bits).fill(0));
        }
        for (let k = 0; k < bits; k++) {
            pascal[k]![0] = 1;
            for (let j = 1; j <= k; j++) {
                pascal[k]![j] = (pascal[k - 1]![j - 1]! + pascal[k - 1]![j]!) % 2;
            }
        }
        // Column k: the digits binomial(k, j) mod 2 of bit k of the index
        const column = new Array<bigint>(bits).fill(0n);
        for (let k = 0; k < bits; k++) {
            for (let j = 0; j <= k; j++) {
                if (pascal[k]![j] !== 0) {
                    column[k] = column[k]! | (1n << BigInt(bits - 1 - j));
                }
            }
        }
        const point = newPoint();
        for (let n = 0n; n < 100000n; n++) {
            // Below 2^(bits - 1), so that the unskipped index fits in bits bits
            const index =
                n < 1000n ? n : (n * multiplier) & ((NiederreiterTestSupport.rangeSize(generator) >> 1n) - 1n);
            const i = index + generator.getSkip();
            let expected = 0n;
            for (let k = 0; k < bits; k++) {
                if (((i >> BigInt(k)) & 1n) !== 0n) {
                    expected ^= column[k]!;
                }
            }
            generator.getPoint(index, point);
            if (point[1] !== expected) {
                expect(point[1], `index ${index}`).toBe(expected);
            }
        }
    }

    /**
    Folding keeps the dyadic stratification: at every level k = 1 .. 6, all
    points of one cell of the 2^k x 2^k grid fold into one same cell, and
    over the 4^k cells each cell (p, q) of the triangle receives 2 cells
    when p + q < 2^k - 1 (below the anti-diagonal), 1 cell when
    p + q = 2^k - 1 (on it, half inside the triangle) and none above it:
    the fold maps the square two to one onto the triangle
    */
    public static checkFoldingKeepsStratification(
        generator: NiederreiterGeneratorView,
        lowBitsMultiplier: bigint,
    ): void {
        const bits = generator.getNumberOfBits();
        for (let k = 1; k <= 6; k++) {
            const cells = 1n << BigInt(k);
            const shift = BigInt(bits - k);
            const lowMask = (1n << shift) - 1n;
            const received = new Array<number>(Number(cells * cells)).fill(0);
            for (let p = 0n; p < cells; p++) {
                for (let q = 0n; q < cells; q++) {
                    let target = 0n;
                    for (let sample = 0n; sample < 4n; sample++) {
                        const u = [(p << shift) | ((sample * lowBitsMultiplier + p) & lowMask)];
                        const v = [(q << shift) | ((sample * lowBitsMultiplier * 3n + q) & lowMask)];
                        generator.foldSample(u, v);
                        const cell = ((u[0]! >> shift) << BigInt(k)) | (v[0]! >> shift);
                        if (sample === 0n) {
                            target = cell;
                        }
                        expect(cell, `level ${k} cell ${p},${q} sample ${sample}`).toBe(target);
                    }
                    received[Number(target)]!++;
                }
            }
            for (let p = 0n; p < cells; p++) {
                for (let q = 0n; q < cells; q++) {
                    const expected = p + q < cells - 1n ? 2 : p + q === cells - 1n ? 1 : 0;
                    expect(received[Number(p * cells + q)], `level ${k} cell ${p},${q}`).toBe(expected);
                }
            }
        }
    }

    /**
    Past the end of the index range the search fails and leaves index and
    point as they were: upwards from the last index, downwards from index 0
    through a box with no point among the indices below
    */
    public static checkOverflow(generator: NiederreiterGeneratorView): void {
        const point = [11n, 22n, 33n, 44n];
        const last = NiederreiterTestSupport.rangeSize(generator) - generator.getSkip() - 2n;
        const index = [last];
        expect(generator.getNextPointInRange(index, +1, 1, 0n, 0n, point)).toBe(false);
        expect(index[0]).toBe(last);
        expect(point[0]).toBe(11n);
        expect(point[3]).toBe(44n);

        let failed = false;
        for (let cell = 0n; cell < 256n && !failed; cell++) {
            const rmsb2 = cell << BigInt(generator.getNumberOfBits() - 8);
            index[0] = 0n;
            if (!generator.getNextPointInRange(index, -1, 8, 0n, rmsb2, point)) {
                failed = true;
                expect(index[0]).toBe(0n);
                expect(point[1]).toBe(22n);
            }
        }
        expect(failed).toBe(true);
    }
}
