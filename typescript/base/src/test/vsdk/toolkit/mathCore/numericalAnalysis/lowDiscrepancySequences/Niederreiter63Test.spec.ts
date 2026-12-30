import { describe, expect, it } from "vitest";
import { Niederreiter31 } from "vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/Niederreiter31.js";
import { Niederreiter63 } from "vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/Niederreiter63.js";
import { CharacterizationHash } from "../CharacterizationHash.js";
import { NiederreiterTestSupport as Support, viewOf63 } from "./NiederreiterTestSupport.js";

/**
Translation of `cpp/base/src/test/vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/Niederreiter63Test.cpp`.
The cpp `unsigned long long` products wrap modulo 2^64: they are
BigInt.asUintN(64, ...) here.
*/

/** cpp `n * multiplier` on `unsigned long long` */
function times(n: bigint, multiplier: bigint): bigint {
    return BigInt.asUintN(64, n * multiplier);
}

function newPoint(): Niederreiter63.Point {
    return [0n, 0n, 0n, 0n];
}

describe("Niederreiter63Test", () => {
    it("given_generator_when_getters_then_describeTheSequence", () => {
        // 1. Arrange and 2. Action
        const generator = new Niederreiter63();
        // cpp sizeof(Point) / sizeof(Index): the tuple type has 4 elements
        const point = newPoint();

        // 3. Assert
        expect(generator.getDimension()).toBe(4);
        expect(generator.getNumberOfBits()).toBe(63);
        expect(generator.getSkip()).toBe(4096n);
        expect(point.length).toBe(4);
    });

    // Components are NBITS-bit fractions: component / 2^NBITS and back
    it("given_components_when_convertedToUnitIntervalAndBack_then_exact", () => {
        // 1. Arrange
        const generator = new Niederreiter63();
        const one = 1n;
        const top = (one << 63n) - 1n;

        // 2. Action and 3. Assert
        expect(generator.toUnitInterval(0n)).toBe(0.0);
        expect(generator.toUnitInterval(one << (63n - 1n))).toBe(0.5);
        // A double has 53 significant bits, so components from
        // 2^63 - 512 up round to 2^63 and give the coordinate 1.0, not below it
        expect(generator.toUnitInterval(top)).toBe(1.0);
        expect(generator.toUnitInterval((one << 63n) - 512n)).toBe(1.0);
        expect(generator.toUnitInterval((one << 63n) - 513n)).toBeLessThan(1.0);
        expect(generator.fromUnitInterval(0.5)).toBe(one << (63n - 1n));
        expect(generator.fromUnitInterval(0.25)).toBe(one << (63n - 2n));
        // 63-bit components with at most 53 significant bits: exact doubles
        for (let n = 0n; n < 100000n; n++) {
            const component = BigInt.asUintN(64, (times(n, 0x9e3779b97f4a7c15n) >> 11n) << 10n);
            if (generator.fromUnitInterval(generator.toUnitInterval(component)) !== component) {
                expect(generator.fromUnitInterval(generator.toUnitInterval(component))).toBe(component);
            }
        }
    });

    it("given_anyIndex_when_radicalInverse_then_bitsMirrored", () => {
        // 1. Arrange
        const generator = new Niederreiter63();
        const view = viewOf63(generator);

        for (let n = 0n; n < 100000n; n++) {
            // 2. Action
            const value = times(n, 0x9e3779b97f4a7c15n) & (Support.rangeSize(view) - 1n);

            // 3. Assert
            const expected = Support.mirroredBits(value, generator.getNumberOfBits());
            if (generator.radicalInverse(value) !== expected) {
                expect(generator.radicalInverse(value), `value ${value}`).toBe(expected);
            }
        }
        expect(generator.radicalInverse(0n)).toBe(0n);
        expect(generator.radicalInverse(1n)).toBe(Support.rangeSize(view) >> 1n);
        expect(generator.radicalInverse(Support.rangeSize(view) - 1n)).toBe(Support.rangeSize(view) - 1n);
    }, 60_000);

    // The generator matrix of the first component is the identity [BRAT1992]:
    // component 0 is the radical inverse of the unskipped index
    it("given_anyIndex_when_pointGenerated_then_firstComponentIsRadicalInverse", () => {
        // 1. Arrange
        const generator = new Niederreiter63();
        const point = newPoint();

        for (let n = 0n; n < 100000n; n++) {
            // 2. Action
            generator.getPoint(n, point);

            // 3. Assert
            const expected = Support.mirroredBits(n + generator.getSkip(), generator.getNumberOfBits());
            if (point[0] !== expected) {
                expect(point[0], `index ${n}`).toBe(expected);
            }
        }
    }, 60_000);

    it("given_everyComponent_when_alignedBlockOfPoints_then_oneInEachCell", () => {
        // 1. Arrange
        const generator = new Niederreiter63();

        // 2. Action and 3. Assert
        Support.checkComponentStratification(viewOf63(generator));
    });

    it("given_dyadicBoxes_when_nextPointInRangeSearched_then_firstPointInBoxFound", () => {
        // 1. Arrange
        const generator = new Niederreiter63();

        // 2. Action and 3. Assert
        Support.checkRangeSearch(viewOf63(generator));
    }, 60_000);

    // Fixed bug: the old static search corrupted its state on overflow and
    // returned nullptr; now it fails without side effects
    it("given_endOfIndexRange_when_nextPointInRangeSearched_then_failsWithoutChanges", () => {
        // 1. Arrange
        const generator = new Niederreiter63();

        // 2. Action and 3. Assert
        Support.checkOverflow(viewOf63(generator));
    });

    it("given_pointsOfUnitSquare_when_folded_then_inStandardTriangle", () => {
        // 1. Arrange
        const generator = new Niederreiter63();

        // 2. Action and 3. Assert
        Support.checkFolding(viewOf63(generator), 0x9e3779b97f4a7c15n, 0xc2b2ae3d27d4eb4fn);
    }, 60_000);

    it("given_anyIndex_when_samePointRequestedTwice_then_identical", () => {
        // 1. Arrange
        const generator = new Niederreiter63();
        const first = newPoint();
        const other = newPoint();
        const again = newPoint();
        generator.getPoint(123456n, first);

        // 2. Action
        generator.getPoint(7n, other);
        generator.getPoint(123456n, again);

        // 3. Assert
        for (let c = 0; c < generator.getDimension(); c++) {
            expect(again[c]).toBe(first[c]);
        }
    });

    /**
    Hash of points, radical inverses and folded samples, from the static
    implementation before the immutable redesign (RenderPark, 2026)
    */
    it("given_pointsRadicalInversesAndFolds_when_hashed_then_matchPreRedesignOutput", () => {
        // 1. Arrange
        const generator = new Niederreiter63();
        const hash = new CharacterizationHash();
        const point = newPoint();

        // 2. Action
        for (let n = 0n; n < 300000n; n++) {
            generator.getPoint(n, point);
            for (let c = 0; c < generator.getDimension(); c++) {
                hash.addUnsignedLongLong(point[c]!);
            }
        }
        for (let n = 1n << 40n; n < (1n << 40n) + 1000n; n++) {
            generator.getPoint(n, point);
            for (let c = 0; c < generator.getDimension(); c++) {
                hash.addUnsignedLongLong(point[c]!);
            }
        }
        for (let n = 0n; n < 100000n; n++) {
            hash.addUnsignedLongLong(generator.radicalInverse(times(n, 0x9e3779b97f4a7c15n)));
        }
        for (let n = 0n; n < 100000n; n++) {
            const a = [times(n, 0x9e3779b97f4a7c15n) >> 1n];
            const b = [times(n, 0xc2b2ae3d27d4eb4fn) >> 1n];
            generator.foldSample(a, b);
            hash.addUnsignedLongLong(a[0]!);
            hash.addUnsignedLongLong(b[0]!);
        }

        // 3. Assert
        expect(hash.getHash()).toBe(0x88a7199922f103fcn);
    }, 60_000);

    /**
    Hash of 40 consecutive range searches up and down, for the boxes of up to
    8 bits, from the static implementation before the immutable redesign
    */
    it("given_dyadicBoxes_when_rangeSearchesHashed_then_matchPreRedesignOutput", () => {
        // 1. Arrange
        const generator = new Niederreiter63();
        const hash = new CharacterizationHash();

        // 2. Action
        for (let nmsb = 0; nmsb <= 8; nmsb++) {
            for (let cell = 0n; cell < 1n << BigInt(2 * nmsb) && cell < 64n; cell++) {
                const msb1 = cell & ((1n << BigInt(nmsb)) - 1n);
                const rmsb2 = nmsb !== 0 ? (cell >> BigInt(nmsb)) << BigInt(generator.getNumberOfBits() - nmsb) : 0n;
                for (let direction = -1; direction <= 1; direction += 2) {
                    const index = [direction > 0 ? 0n : 1n << 40n];
                    for (let k = 0; k < 40; k++) {
                        const point = newPoint();
                        if (!generator.getNextPointInRange(index, direction, nmsb, msb1, rmsb2, point)) {
                            hash.addUnsignedLongLong(0xdeadn);
                            break;
                        }
                        hash.addUnsignedLongLong(index[0]!);
                        for (let c = 0; c < generator.getDimension(); c++) {
                            hash.addUnsignedLongLong(point[c]!);
                        }
                        index[0] = BigInt.asUintN(64, index[0]! + BigInt(direction));
                    }
                }
            }
        }

        // 3. Assert
        expect(hash.getHash()).toBe(0xc19030cb7f811fe5n);
    }, 60_000);

    it("given_alignedBlocks_when_firstTwoComponents_then_zeroMNets", () => {
        // 1. Arrange
        const generator = new Niederreiter63();

        // 2. Action and 3. Assert
        Support.checkFirstTwoComponentsAreZeroMNets(viewOf63(generator), 1n << 40n);
    });

    it("given_consecutiveIndices_when_pointsGenerated_then_matchSequentialDefinition", () => {
        // 1. Arrange
        const generator = new Niederreiter63();
        const view = viewOf63(generator);

        // 2. Action and 3. Assert
        Support.checkSequentialDefinition(view, 0n, 1n << 17n);
        // The last 2^16 points of the index range
        Support.checkSequentialDefinition(view, Support.rangeSize(view) - view.getSkip() - 65537n, 1n << 16n);
    }, 60_000);

    it("given_anyIndex_when_pointGenerated_then_secondComponentIsPascalMatrixProduct", () => {
        // 1. Arrange
        const generator = new Niederreiter63();

        // 2. Action and 3. Assert
        Support.checkSecondComponentIsPascalMatrixProduct(viewOf63(generator), 0x9e3779b97f4a7c15n);
    }, 60_000);

    it("given_stratifiedPoints_when_folded_then_cellsMapToCellsTwoToOne", () => {
        // 1. Arrange
        const generator = new Niederreiter63();

        // 2. Action and 3. Assert
        Support.checkFoldingKeepsStratification(viewOf63(generator), 0x9e3779b97f4a7c15n);
    });

    /**
    The generator matrices of [BRAT1994] do not depend on the number of bits:
    the first 31 digits (rows) of the first 31 columns of the 63-bit matrices
    are the 31-bit matrices, so, for every unskipped index below 2^31, the top
    31 bits of each 63-bit component are the 31-bit component
    */
    it("given_indicesOf31BitRange_when_comparedWithNiederreiter31_then_top31BitsEqual", () => {
        // 1. Arrange
        const generator = new Niederreiter63();
        const generator31 = new Niederreiter31();
        const indices: number[] = [];
        for (let n = 0; n < 200000; n++) {
            indices.push(n);
            indices.push((Math.imul(n, 2654435761) >>> 0) >>> 2);
        }
        // The last indices of the 31-bit range
        for (let n = 2147483647 - 4096 - 1000; n < 2147483647 - 4096; n++) {
            indices.push(n);
        }

        const point = newPoint();
        const point31: Niederreiter31.Point = [0, 0, 0, 0];
        for (const n of indices) {
            // 2. Action
            generator.getPoint(BigInt(n), point);
            generator31.getPoint(n, point31);

            // 3. Assert
            for (let c = 0; c < generator.getDimension(); c++) {
                if (point[c]! >> 32n !== BigInt(point31[c]!)) {
                    expect(point[c]! >> 32n, `index ${n} component ${c}`).toBe(BigInt(point31[c]!));
                }
            }
        }
    }, 60_000);
});
