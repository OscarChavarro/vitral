import { describe, expect, it } from "vitest";
import { Niederreiter31 } from "vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/Niederreiter31.js";
import { CharacterizationHash } from "../CharacterizationHash.js";
import { NiederreiterTestSupport as Support, viewOf31 } from "./NiederreiterTestSupport.js";

/**
Translation of `cpp/base/src/test/vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/Niederreiter31Test.cpp`.
The cpp `unsigned` products wrap modulo 2^32: they are Math.imul(...) >>> 0
here. The checks of NiederreiterTestSupport see the generator with bigints.
*/

/** cpp `n * multiplier` on `unsigned` */
function times(n: number, multiplier: number): number {
    return Math.imul(n, multiplier) >>> 0;
}

describe("Niederreiter31Test", () => {
    it("given_generator_when_getters_then_describeTheSequence", () => {
        // 1. Arrange and 2. Action
        const generator = new Niederreiter31();
        // cpp sizeof(Point) / sizeof(Index): the tuple type has 4 elements
        const point: Niederreiter31.Point = [0, 0, 0, 0];

        // 3. Assert
        expect(generator.getDimension()).toBe(4);
        expect(generator.getNumberOfBits()).toBe(31);
        expect(generator.getSkip()).toBe(4096);
        expect(point.length).toBe(4);
    });

    // Components are NBITS-bit fractions: component / 2^NBITS and back
    it("given_components_when_convertedToUnitIntervalAndBack_then_exact", () => {
        // 1. Arrange
        const generator = new Niederreiter31();
        const top = 2147483648 - 1;

        // 2. Action and 3. Assert
        expect(generator.toUnitInterval(0)).toBe(0.0);
        expect(generator.toUnitInterval(1 << (31 - 1))).toBe(0.5);
        expect(generator.toUnitInterval(top)).toBeLessThan(1.0);
        expect(generator.fromUnitInterval(0.5)).toBe(1 << (31 - 1));
        expect(generator.fromUnitInterval(0.25)).toBe(1 << (31 - 2));
        // Any 31-bit component is an exact double
        for (let n = 0; n < 100000; n++) {
            const component = times(n, 2654435761) >>> 1;
            if (generator.fromUnitInterval(generator.toUnitInterval(component)) !== component) {
                expect(generator.fromUnitInterval(generator.toUnitInterval(component))).toBe(component);
            }
        }
    });

    it("given_anyIndex_when_radicalInverse_then_bitsMirrored", () => {
        // 1. Arrange
        const generator = new Niederreiter31();
        const view = viewOf31(generator);

        for (let n = 0; n < 100000; n++) {
            // 2. Action
            const value = (times(n, 2654435761) & (Number(Support.rangeSize(view)) - 1)) >>> 0;

            // 3. Assert
            const expected = Number(Support.mirroredBits(BigInt(value), generator.getNumberOfBits()));
            if (generator.radicalInverse(value) !== expected) {
                expect(generator.radicalInverse(value), `value ${value}`).toBe(expected);
            }
        }
        expect(generator.radicalInverse(0)).toBe(0);
        expect(generator.radicalInverse(1)).toBe(Number(Support.rangeSize(view) >> 1n));
        expect(generator.radicalInverse(Number(Support.rangeSize(view)) - 1)).toBe(Number(Support.rangeSize(view)) - 1);
    }, 60_000);

    // The generator matrix of the first component is the identity [BRAT1992]:
    // component 0 is the radical inverse of the unskipped index
    it("given_anyIndex_when_pointGenerated_then_firstComponentIsRadicalInverse", () => {
        // 1. Arrange
        const generator = new Niederreiter31();
        const point: Niederreiter31.Point = [0, 0, 0, 0];

        for (let n = 0; n < 100000; n++) {
            // 2. Action
            generator.getPoint(n, point);

            // 3. Assert
            const expected = Number(Support.mirroredBits(BigInt(n + generator.getSkip()), generator.getNumberOfBits()));
            if (point[0] !== expected) {
                expect(point[0], `index ${n}`).toBe(expected);
            }
        }
    }, 60_000);

    it("given_everyComponent_when_alignedBlockOfPoints_then_oneInEachCell", () => {
        // 1. Arrange
        const generator = new Niederreiter31();

        // 2. Action and 3. Assert
        Support.checkComponentStratification(viewOf31(generator));
    });

    it("given_dyadicBoxes_when_nextPointInRangeSearched_then_firstPointInBoxFound", () => {
        // 1. Arrange
        const generator = new Niederreiter31();

        // 2. Action and 3. Assert
        Support.checkRangeSearch(viewOf31(generator));
    }, 60_000);

    // Fixed bug: the old static search corrupted its state on overflow and
    // returned nullptr; now it fails without side effects
    it("given_endOfIndexRange_when_nextPointInRangeSearched_then_failsWithoutChanges", () => {
        // 1. Arrange
        const generator = new Niederreiter31();

        // 2. Action and 3. Assert
        Support.checkOverflow(viewOf31(generator));
    });

    it("given_pointsOfUnitSquare_when_folded_then_inStandardTriangle", () => {
        // 1. Arrange
        const generator = new Niederreiter31();

        // 2. Action and 3. Assert
        Support.checkFolding(viewOf31(generator), 2654435761n, BigInt(times(40503, 69069)));
    });

    it("given_anyIndex_when_samePointRequestedTwice_then_identical", () => {
        // 1. Arrange
        const generator = new Niederreiter31();
        const first: Niederreiter31.Point = [0, 0, 0, 0];
        const other: Niederreiter31.Point = [0, 0, 0, 0];
        const again: Niederreiter31.Point = [0, 0, 0, 0];
        generator.getPoint(123456, first);

        // 2. Action
        generator.getPoint(7, other);
        generator.getPoint(123456, again);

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
        const generator = new Niederreiter31();
        const hash = new CharacterizationHash();
        const point: Niederreiter31.Point = [0, 0, 0, 0];

        // 2. Action
        for (let n = 0; n < 300000; n++) {
            generator.getPoint(n, point);
            for (let c = 0; c < generator.getDimension(); c++) {
                hash.addUnsigned(point[c]!);
            }
        }
        for (let n = 2147483647 - 4096 - 1000; n < 2147483647 - 4096; n++) {
            generator.getPoint(n, point);
            for (let c = 0; c < generator.getDimension(); c++) {
                hash.addUnsigned(point[c]!);
            }
        }
        for (let n = 0; n < 100000; n++) {
            hash.addUnsigned(generator.radicalInverse(times(n, 2654435761)));
        }
        for (let n = 0; n < 100000; n++) {
            const a = [times(n, 2654435761) >>> 1];
            const b = [times(times(n, 40503), 69069) >>> 1];
            generator.foldSample(a, b);
            hash.addUnsigned(a[0]!);
            hash.addUnsigned(b[0]!);
        }

        // 3. Assert
        expect(hash.getHash()).toBe(0xd764e2057ebf00f2n);
    });

    /**
    Hash of 40 consecutive range searches up and down, for the boxes of up to
    8 bits, from the static implementation before the immutable redesign
    */
    it("given_dyadicBoxes_when_rangeSearchesHashed_then_matchPreRedesignOutput", () => {
        // 1. Arrange
        const generator = new Niederreiter31();
        const hash = new CharacterizationHash();

        // 2. Action
        for (let nmsb = 0; nmsb <= 8; nmsb++) {
            for (let cell = 0; cell < 1 << (2 * nmsb) && cell < 64; cell++) {
                const msb1 = cell & ((1 << nmsb) - 1);
                const rmsb2 = nmsb !== 0 ? ((cell >>> nmsb) << (generator.getNumberOfBits() - nmsb)) >>> 0 : 0;
                for (let direction = -1; direction <= 1; direction += 2) {
                    const index = [direction > 0 ? 0 : 1 << 28];
                    for (let k = 0; k < 40; k++) {
                        const point: Niederreiter31.Point = [0, 0, 0, 0];
                        if (!generator.getNextPointInRange(index, direction, nmsb, msb1, rmsb2, point)) {
                            hash.addUnsigned(0xdead);
                            break;
                        }
                        hash.addUnsigned(index[0]!);
                        for (let c = 0; c < generator.getDimension(); c++) {
                            hash.addUnsigned(point[c]!);
                        }
                        index[0] = (index[0]! + direction) >>> 0;
                    }
                }
            }
        }

        // 3. Assert
        expect(hash.getHash()).toBe(0x95d046418c1c525an);
    });

    it("given_alignedBlocks_when_firstTwoComponents_then_zeroMNets", () => {
        // 1. Arrange
        const generator = new Niederreiter31();

        // 2. Action and 3. Assert
        Support.checkFirstTwoComponentsAreZeroMNets(viewOf31(generator), 1n << 28n);
    });

    it("given_consecutiveIndices_when_pointsGenerated_then_matchSequentialDefinition", () => {
        // 1. Arrange
        const generator = new Niederreiter31();
        const view = viewOf31(generator);

        // 2. Action and 3. Assert
        Support.checkSequentialDefinition(view, 0n, 1n << 17n);
        // The last 2^16 points of the index range
        Support.checkSequentialDefinition(view, Support.rangeSize(view) - view.getSkip() - 65537n, 1n << 16n);
    }, 60_000);

    it("given_anyIndex_when_pointGenerated_then_secondComponentIsPascalMatrixProduct", () => {
        // 1. Arrange
        const generator = new Niederreiter31();

        // 2. Action and 3. Assert
        Support.checkSecondComponentIsPascalMatrixProduct(viewOf31(generator), 2654435761n);
    }, 60_000);

    it("given_stratifiedPoints_when_folded_then_cellsMapToCellsTwoToOne", () => {
        // 1. Arrange
        const generator = new Niederreiter31();

        // 2. Action and 3. Assert
        Support.checkFoldingKeepsStratification(viewOf31(generator), 2654435761n);
    }, 60_000);
});
