package vsdk.toolkit.mathCore.numericalAnalysis.lowDiscrepancySequences;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.numericalAnalysis.CharacterizationHash;

import static org.assertj.core.api.Assertions.assertThat;

/**
Port note: the cpp Index (`unsigned long long`) is a long read as unsigned,
so the unsigned multiplications of the cpp tests are long multiplications
(both wrap modulo 2^64) and the unsigned right shifts are >>>.
*/
class Niederreiter63Test
{
    private static final long MULTIPLIER1 = 0x9E3779B97F4A7C15L;
    private static final long MULTIPLIER2 = 0xC2B2AE3D27D4EB4FL;

    @Test
    void given_generator_when_getters_then_describeTheSequence()
    {
        // 1. Arrange and 2. Action
        final Niederreiter63 generator = new Niederreiter63();

        // 3. Assert
        assertThat(generator.getDimension()).isEqualTo(4);
        assertThat(generator.getNumberOfBits()).isEqualTo(63);
        assertThat(generator.getSkip()).isEqualTo(4096L);
        // A cpp Point is an Index[4]: here a long[] of getDimension() components
        assertThat(new long[generator.getDimension()]).hasSize(4);
    }

    // Components are NBITS-bit fractions: component / 2^NBITS and back
    @Test
    void given_components_when_convertedToUnitIntervalAndBack_then_exact()
    {
        // 1. Arrange
        final Niederreiter63 generator = new Niederreiter63();
        final long one = 1;
        final long top = (one << 63) - 1;

        // 2. Action and 3. Assert
        assertThat(generator.toUnitInterval(0)).isEqualTo(0.0);
        assertThat(generator.toUnitInterval(one << (63 - 1))).isEqualTo(0.5);
        // A double has 53 significant bits, so components from
        // 2^63 - 512 up round to 2^63 and give the coordinate 1.0, not below it
        assertThat(generator.toUnitInterval(top)).isEqualTo(1.0);
        assertThat(generator.toUnitInterval((one << 63) - 512)).isEqualTo(1.0);
        assertThat(generator.toUnitInterval((one << 63) - 513)).isLessThan(1.0);
        assertThat(generator.fromUnitInterval(0.5)).isEqualTo(one << (63 - 1));
        assertThat(generator.fromUnitInterval(0.25)).isEqualTo(one << (63 - 2));
        // 63-bit components with at most 53 significant bits: exact doubles
        for ( long n = 0; n < 100000; n++ ) {
            final long component = ((n * MULTIPLIER1) >>> 11) << 10;
            assertThat(generator.fromUnitInterval(generator.toUnitInterval(component))).isEqualTo(component);
        }
    }

    @Test
    void given_anyIndex_when_radicalInverse_then_bitsMirrored()
    {
        // 1. Arrange
        final Niederreiter63 generator = new Niederreiter63();
        final long rangeSize = NiederreiterTestSupport.rangeSize(NiederreiterTestSupport.of(generator));

        for ( long n = 0; n < 100000; n++ ) {
            // 2. Action
            final long value = (n * MULTIPLIER1) & (rangeSize - 1);

            // 3. Assert
            assertThat(generator.radicalInverse(value)).as("value %d", value)
                .isEqualTo(NiederreiterTestSupport.mirroredBits(value, generator.getNumberOfBits()));
        }
        assertThat(generator.radicalInverse(0)).isZero();
        assertThat(generator.radicalInverse(1)).isEqualTo(rangeSize >>> 1);
        assertThat(generator.radicalInverse(rangeSize - 1)).isEqualTo(rangeSize - 1);
    }

    // The generator matrix of the first component is the identity [BRAT1992]:
    // component 0 is the radical inverse of the unskipped index
    @Test
    void given_anyIndex_when_pointGenerated_then_firstComponentIsRadicalInverse()
    {
        // 1. Arrange
        final Niederreiter63 generator = new Niederreiter63();
        final long[] point = new long[4];

        for ( long n = 0; n < 100000; n++ ) {
            // 2. Action
            generator.getPoint(n, point);

            // 3. Assert
            assertThat(point[0]).as("index %d", n)
                .isEqualTo(NiederreiterTestSupport.mirroredBits(n + generator.getSkip(), generator.getNumberOfBits()));
        }
    }

    @Test
    void given_everyComponent_when_alignedBlockOfPoints_then_oneInEachCell()
    {
        // 1. Arrange
        final Niederreiter63 generator = new Niederreiter63();

        // 2. Action and 3. Assert
        NiederreiterTestSupport.checkComponentStratification(NiederreiterTestSupport.of(generator));
    }

    @Test
    void given_dyadicBoxes_when_nextPointInRangeSearched_then_firstPointInBoxFound()
    {
        // 1. Arrange
        final Niederreiter63 generator = new Niederreiter63();

        // 2. Action and 3. Assert
        NiederreiterTestSupport.checkRangeSearch(NiederreiterTestSupport.of(generator));
    }

    // Fixed bug: the old static search corrupted its state on overflow and
    // returned nullptr; now it fails without side effects
    @Test
    void given_endOfIndexRange_when_nextPointInRangeSearched_then_failsWithoutChanges()
    {
        // 1. Arrange
        final Niederreiter63 generator = new Niederreiter63();

        // 2. Action and 3. Assert
        NiederreiterTestSupport.checkOverflow(NiederreiterTestSupport.of(generator));
    }

    @Test
    void given_pointsOfUnitSquare_when_folded_then_inStandardTriangle()
    {
        // 1. Arrange
        final Niederreiter63 generator = new Niederreiter63();

        // 2. Action and 3. Assert
        NiederreiterTestSupport.checkFolding(NiederreiterTestSupport.of(generator), MULTIPLIER1, MULTIPLIER2);
    }

    @Test
    void given_anyIndex_when_samePointRequestedTwice_then_identical()
    {
        // 1. Arrange
        final Niederreiter63 generator = new Niederreiter63();
        final long[] first = new long[4];
        final long[] other = new long[4];
        final long[] again = new long[4];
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
        final Niederreiter63 generator = new Niederreiter63();
        final CharacterizationHash hash = new CharacterizationHash();
        final long[] point = new long[4];

        // 2. Action
        for ( long n = 0; n < 300000; n++ ) {
            generator.getPoint(n, point);
            for ( int c = 0; c < generator.getDimension(); c++ ) {
                hash.addUnsignedLongLong(point[c]);
            }
        }
        for ( long n = (1L << 40); n < (1L << 40) + 1000; n++ ) {
            generator.getPoint(n, point);
            for ( int c = 0; c < generator.getDimension(); c++ ) {
                hash.addUnsignedLongLong(point[c]);
            }
        }
        for ( long n = 0; n < 100000; n++ ) {
            hash.addUnsignedLongLong(generator.radicalInverse(n * MULTIPLIER1));
        }
        for ( long n = 0; n < 100000; n++ ) {
            final long[] a = {(n * MULTIPLIER1) >>> 1};
            final long[] b = {(n * MULTIPLIER2) >>> 1};
            generator.foldSample(a, b);
            hash.addUnsignedLongLong(a[0]);
            hash.addUnsignedLongLong(b[0]);
        }

        // 3. Assert
        assertThat(hash.getHash()).isEqualTo(0x88a7199922f103fcL);
    }

    /**
    Hash of 40 consecutive range searches up and down, for the boxes of up to
    8 bits, from the static implementation before the immutable redesign
    */
    @Test
    void given_dyadicBoxes_when_rangeSearchesHashed_then_matchPreRedesignOutput()
    {
        // 1. Arrange
        final Niederreiter63 generator = new Niederreiter63();
        final CharacterizationHash hash = new CharacterizationHash();

        // 2. Action
        for ( int nmsb = 0; nmsb <= 8; nmsb++ ) {
            for ( long cell = 0; cell < (1L << (2 * nmsb)) && cell < 64; cell++ ) {
                final long msb1 = cell & ((1L << nmsb) - 1);
                final long rmsb2 = nmsb != 0 ? ((cell >>> nmsb) << (generator.getNumberOfBits() - nmsb)) : 0;
                for ( int direction = -1; direction <= 1; direction += 2 ) {
                    final long[] index = {direction > 0 ? 0 : (1L << 40)};
                    for ( int k = 0; k < 40; k++ ) {
                        final long[] point = new long[4];
                        if ( !generator.getNextPointInRange(index, direction, nmsb, msb1, rmsb2, point) ) {
                            hash.addUnsignedLongLong(0xDEAD);
                            break;
                        }
                        hash.addUnsignedLongLong(index[0]);
                        for ( int c = 0; c < generator.getDimension(); c++ ) {
                            hash.addUnsignedLongLong(point[c]);
                        }
                        index[0] += direction;
                    }
                }
            }
        }

        // 3. Assert
        assertThat(hash.getHash()).isEqualTo(0xc19030cb7f811fe5L);
    }

    @Test
    void given_alignedBlocks_when_firstTwoComponents_then_zeroMNets()
    {
        // 1. Arrange
        final Niederreiter63 generator = new Niederreiter63();

        // 2. Action and 3. Assert
        NiederreiterTestSupport.checkFirstTwoComponentsAreZeroMNets(NiederreiterTestSupport.of(generator), 1L << 40);
    }

    @Test
    void given_consecutiveIndices_when_pointsGenerated_then_matchSequentialDefinition()
    {
        // 1. Arrange
        final Niederreiter63 generator = new Niederreiter63();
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
        final Niederreiter63 generator = new Niederreiter63();

        // 2. Action and 3. Assert
        NiederreiterTestSupport.checkSecondComponentIsPascalMatrixProduct(NiederreiterTestSupport.of(generator),
            MULTIPLIER1);
    }

    @Test
    void given_stratifiedPoints_when_folded_then_cellsMapToCellsTwoToOne()
    {
        // 1. Arrange
        final Niederreiter63 generator = new Niederreiter63();

        // 2. Action and 3. Assert
        NiederreiterTestSupport.checkFoldingKeepsStratification(NiederreiterTestSupport.of(generator),
            MULTIPLIER1);
    }

    /**
    The generator matrices of [BRAT1994] do not depend on the number of bits:
    the first 31 digits (rows) of the first 31 columns of the 63-bit matrices
    are the 31-bit matrices, so, for every unskipped index below 2^31, the top
    31 bits of each 63-bit component are the 31-bit component. Port note: the
    31-bit indices and components are ints read as unsigned
    */
    @Test
    void given_indicesOf31BitRange_when_comparedWithNiederreiter31_then_top31BitsEqual()
    {
        // 1. Arrange
        final Niederreiter63 generator = new Niederreiter63();
        final Niederreiter31 generator31 = new Niederreiter31();
        final int multiplier31 = (int)2654435761L;
        final List<Integer> indices = new ArrayList<>();
        for ( int n = 0; n < 200000; n++ ) {
            indices.add(n);
            indices.add((n * multiplier31) >>> 2);
        }
        // The last indices of the 31-bit range
        for ( int n = 2147483647 - 4096 - 1000; n < 2147483647 - 4096; n++ ) {
            indices.add(n);
        }

        for ( int n : indices ) {
            // 2. Action
            final long[] point = new long[4];
            final int[] point31 = new int[4];
            generator.getPoint(Integer.toUnsignedLong(n), point);
            generator31.getPoint(n, point31);

            // 3. Assert
            for ( int c = 0; c < generator.getDimension(); c++ ) {
                assertThat(point[c] >>> 32).as("index %d component %d", n, c)
                    .isEqualTo(Integer.toUnsignedLong(point31[c]));
            }
        }
    }
}
