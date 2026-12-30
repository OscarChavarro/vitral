package vsdk.toolkit.mathCore.numericalAnalysis.lowDiscrepancySequences;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.numericalAnalysis.CharacterizationHash;

import static org.assertj.core.api.Assertions.assertThat;

/**
Port note: the cpp Index (`unsigned`) is an int read as unsigned, so the
unsigned multiplications of the cpp tests are int multiplications (both
wrap modulo 2^32) and the unsigned right shifts are >>>.
*/
class Niederreiter31Test
{
    // 2654435761u and 40503u * 69069u (modulo 2^32) as ints
    private static final int MULTIPLIER1 = (int)2654435761L;
    private static final int MULTIPLIER2 = 40503 * 69069;

    @Test
    void given_generator_when_getters_then_describeTheSequence()
    {
        // 1. Arrange and 2. Action
        final Niederreiter31 generator = new Niederreiter31();

        // 3. Assert
        assertThat(generator.getDimension()).isEqualTo(4);
        assertThat(generator.getNumberOfBits()).isEqualTo(31);
        assertThat(generator.getSkip()).isEqualTo(4096);
        // A cpp Point is an Index[4]: here an int[] of getDimension() components
        assertThat(new int[generator.getDimension()]).hasSize(4);
    }

    // Components are NBITS-bit fractions: component / 2^NBITS and back
    @Test
    void given_components_when_convertedToUnitIntervalAndBack_then_exact()
    {
        // 1. Arrange
        final Niederreiter31 generator = new Niederreiter31();
        final int one = 1;
        final int top = (one << 31) - 1;

        // 2. Action and 3. Assert
        assertThat(generator.toUnitInterval(0)).isEqualTo(0.0);
        assertThat(generator.toUnitInterval(one << (31 - 1))).isEqualTo(0.5);
        assertThat(generator.toUnitInterval(top)).isLessThan(1.0);
        assertThat(generator.fromUnitInterval(0.5)).isEqualTo(one << (31 - 1));
        assertThat(generator.fromUnitInterval(0.25)).isEqualTo(one << (31 - 2));
        // Any 31-bit component is an exact double
        for ( int n = 0; n < 100000; n++ ) {
            final int component = (n * MULTIPLIER1) >>> 1;
            assertThat(generator.fromUnitInterval(generator.toUnitInterval(component))).isEqualTo(component);
        }
    }

    @Test
    void given_anyIndex_when_radicalInverse_then_bitsMirrored()
    {
        // 1. Arrange
        final Niederreiter31 generator = new Niederreiter31();
        final NiederreiterTestSupport.Generator support = NiederreiterTestSupport.of(generator);
        final long rangeSize = NiederreiterTestSupport.rangeSize(support);

        for ( int n = 0; n < 100000; n++ ) {
            // 2. Action
            final int value = (int)(Integer.toUnsignedLong(n * MULTIPLIER1) & (rangeSize - 1));

            // 3. Assert
            assertThat(Integer.toUnsignedLong(generator.radicalInverse(value))).as("value %d", value)
                .isEqualTo(NiederreiterTestSupport.mirroredBits(Integer.toUnsignedLong(value),
                    generator.getNumberOfBits()));
        }
        assertThat(generator.radicalInverse(0)).isZero();
        assertThat(Integer.toUnsignedLong(generator.radicalInverse(1))).isEqualTo(rangeSize >>> 1);
        assertThat(Integer.toUnsignedLong(generator.radicalInverse((int)(rangeSize - 1)))).isEqualTo(rangeSize - 1);
    }

    // The generator matrix of the first component is the identity [BRAT1992]:
    // component 0 is the radical inverse of the unskipped index
    @Test
    void given_anyIndex_when_pointGenerated_then_firstComponentIsRadicalInverse()
    {
        // 1. Arrange
        final Niederreiter31 generator = new Niederreiter31();
        final int[] point = new int[4];

        for ( int n = 0; n < 100000; n++ ) {
            // 2. Action
            generator.getPoint(n, point);

            // 3. Assert
            assertThat(Integer.toUnsignedLong(point[0])).as("index %d", n)
                .isEqualTo(NiederreiterTestSupport.mirroredBits(Integer.toUnsignedLong(n + generator.getSkip()),
                    generator.getNumberOfBits()));
        }
    }

    @Test
    void given_everyComponent_when_alignedBlockOfPoints_then_oneInEachCell()
    {
        // 1. Arrange
        final Niederreiter31 generator = new Niederreiter31();

        // 2. Action and 3. Assert
        NiederreiterTestSupport.checkComponentStratification(NiederreiterTestSupport.of(generator));
    }

    @Test
    void given_dyadicBoxes_when_nextPointInRangeSearched_then_firstPointInBoxFound()
    {
        // 1. Arrange
        final Niederreiter31 generator = new Niederreiter31();

        // 2. Action and 3. Assert
        NiederreiterTestSupport.checkRangeSearch(NiederreiterTestSupport.of(generator));
    }

    // Fixed bug: the old static search corrupted its state on overflow and
    // returned nullptr; now it fails without side effects
    @Test
    void given_endOfIndexRange_when_nextPointInRangeSearched_then_failsWithoutChanges()
    {
        // 1. Arrange
        final Niederreiter31 generator = new Niederreiter31();

        // 2. Action and 3. Assert
        NiederreiterTestSupport.checkOverflow(NiederreiterTestSupport.of(generator));
    }

    @Test
    void given_pointsOfUnitSquare_when_folded_then_inStandardTriangle()
    {
        // 1. Arrange
        final Niederreiter31 generator = new Niederreiter31();

        // 2. Action and 3. Assert
        NiederreiterTestSupport.checkFolding(NiederreiterTestSupport.of(generator),
            Integer.toUnsignedLong(MULTIPLIER1), Integer.toUnsignedLong(MULTIPLIER2));
    }

    @Test
    void given_anyIndex_when_samePointRequestedTwice_then_identical()
    {
        // 1. Arrange
        final Niederreiter31 generator = new Niederreiter31();
        final int[] first = new int[4];
        final int[] other = new int[4];
        final int[] again = new int[4];
        generator.getPoint(123456, first);

        // 2. Action
        generator.getPoint(7, other);
        generator.getPoint(123456, again);

        // 3. Assert
        for ( int c = 0; c < generator.getDimension(); c++ ) {
            assertThat(again[c]).isEqualTo(first[c]);
        }
    }

    /**
    Hash of points, radical inverses and folded samples, from the static
    implementation before the immutable redesign (RenderPark, 2026)
    */
    @Test
    void given_pointsRadicalInversesAndFolds_when_hashed_then_matchPreRedesignOutput()
    {
        // 1. Arrange
        final Niederreiter31 generator = new Niederreiter31();
        final CharacterizationHash hash = new CharacterizationHash();
        final int[] point = new int[4];

        // 2. Action
        for ( int n = 0; n < 300000; n++ ) {
            generator.getPoint(n, point);
            for ( int c = 0; c < generator.getDimension(); c++ ) {
                hash.addUnsigned(point[c]);
            }
        }
        for ( int n = 2147483647 - 4096 - 1000; n < 2147483647 - 4096; n++ ) {
            generator.getPoint(n, point);
            for ( int c = 0; c < generator.getDimension(); c++ ) {
                hash.addUnsigned(point[c]);
            }
        }
        for ( int n = 0; n < 100000; n++ ) {
            hash.addUnsigned(generator.radicalInverse(n * MULTIPLIER1));
        }
        for ( int n = 0; n < 100000; n++ ) {
            final int[] a = {n * MULTIPLIER1 >>> 1};
            final int[] b = {n * 40503 * 69069 >>> 1};
            generator.foldSample(a, b);
            hash.addUnsigned(a[0]);
            hash.addUnsigned(b[0]);
        }

        // 3. Assert
        assertThat(hash.getHash()).isEqualTo(0xd764e2057ebf00f2L);
    }

    /**
    Hash of 40 consecutive range searches up and down, for the boxes of up to
    8 bits, from the static implementation before the immutable redesign
    */
    @Test
    void given_dyadicBoxes_when_rangeSearchesHashed_then_matchPreRedesignOutput()
    {
        // 1. Arrange
        final Niederreiter31 generator = new Niederreiter31();
        final CharacterizationHash hash = new CharacterizationHash();

        // 2. Action
        for ( int nmsb = 0; nmsb <= 8; nmsb++ ) {
            for ( int cell = 0; cell < (1 << (2 * nmsb)) && cell < 64; cell++ ) {
                final int msb1 = cell & ((1 << nmsb) - 1);
                final int rmsb2 = nmsb != 0 ? ((cell >>> nmsb) << (generator.getNumberOfBits() - nmsb)) : 0;
                for ( int direction = -1; direction <= 1; direction += 2 ) {
                    final int[] index = {direction > 0 ? 0 : (1 << 28)};
                    for ( int k = 0; k < 40; k++ ) {
                        final int[] point = new int[4];
                        if ( !generator.getNextPointInRange(index, direction, nmsb, msb1, rmsb2, point) ) {
                            hash.addUnsigned(0xDEAD);
                            break;
                        }
                        hash.addUnsigned(index[0]);
                        for ( int c = 0; c < generator.getDimension(); c++ ) {
                            hash.addUnsigned(point[c]);
                        }
                        index[0] += direction;
                    }
                }
            }
        }

        // 3. Assert
        assertThat(hash.getHash()).isEqualTo(0x95d046418c1c525aL);
    }

    @Test
    void given_alignedBlocks_when_firstTwoComponents_then_zeroMNets()
    {
        // 1. Arrange
        final Niederreiter31 generator = new Niederreiter31();

        // 2. Action and 3. Assert
        NiederreiterTestSupport.checkFirstTwoComponentsAreZeroMNets(NiederreiterTestSupport.of(generator), 1L << 28);
    }

    @Test
    void given_consecutiveIndices_when_pointsGenerated_then_matchSequentialDefinition()
    {
        // 1. Arrange
        final Niederreiter31 generator = new Niederreiter31();
        final NiederreiterTestSupport.Generator support = NiederreiterTestSupport.of(generator);

        // 2. Action and 3. Assert
        NiederreiterTestSupport.checkSequentialDefinition(support, 0, 1 << 17);
        // The last 2^16 points of the index range
        NiederreiterTestSupport.checkSequentialDefinition(support,
            NiederreiterTestSupport.rangeSize(support) - support.getSkip() - 65537, 1 << 16);
    }

    @Test
    void given_anyIndex_when_pointGenerated_then_secondComponentIsPascalMatrixProduct()
    {
        // 1. Arrange
        final Niederreiter31 generator = new Niederreiter31();

        // 2. Action and 3. Assert
        NiederreiterTestSupport.checkSecondComponentIsPascalMatrixProduct(NiederreiterTestSupport.of(generator),
            Integer.toUnsignedLong(MULTIPLIER1));
    }

    @Test
    void given_stratifiedPoints_when_folded_then_cellsMapToCellsTwoToOne()
    {
        // 1. Arrange
        final Niederreiter31 generator = new Niederreiter31();

        // 2. Action and 3. Assert
        NiederreiterTestSupport.checkFoldingKeepsStratification(NiederreiterTestSupport.of(generator),
            Integer.toUnsignedLong(MULTIPLIER1));
    }
}
