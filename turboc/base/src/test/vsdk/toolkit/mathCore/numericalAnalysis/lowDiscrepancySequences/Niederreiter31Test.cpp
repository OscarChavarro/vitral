#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/CharacterizationHash.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/Niederreiter31.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/NiederreiterTestSupport.h"

/**
C++ port notes: Index is `unsigned long`, 64 bits wide on LP64 hosts, so the
products and sums that wrap modulo 2^32 in the cpp test go through
NiederreiterTestSupport::word(); the 64 bit hash constants are compared by
their high and low 32 bit halves; 1 << 17 and 1 << 16 are long constants
(int has 16 bits on Turbo C++ 3.0)
*/
typedef Niederreiter31::Index Index;
typedef NiederreiterTestSupport Support;

TEST(Niederreiter31Test, given_generator_when_getters_then_describeTheSequence) {
    // 1. Arrange and 2. Action
    const Niederreiter31 generator;

    // 3. Assert
    EXPECT_EQ(generator.getDimension(), 4u);
    EXPECT_EQ(generator.getNumberOfBits(), 31u);
    EXPECT_EQ(generator.getSkip(), (Index)4096);
    EXPECT_EQ(sizeof(Niederreiter31::Point) / sizeof(Index), 4u);
}

// Components are NBITS-bit fractions: component / 2^NBITS and back
TEST(Niederreiter31Test, given_components_when_convertedToUnitIntervalAndBack_then_exact) {
    // 1. Arrange
    const Niederreiter31 generator;
    const Index one = 1;
    const Index top = (one << 31) - 1;
    Index n;

    // 2. Action and 3. Assert
    EXPECT_EQ(generator.toUnitInterval(0), 0.0);
    EXPECT_EQ(generator.toUnitInterval(one << (31 - 1)), 0.5);
    EXPECT_LT(generator.toUnitInterval(top), 1.0);
    EXPECT_EQ(generator.fromUnitInterval(0.5), one << (31 - 1));
    EXPECT_EQ(generator.fromUnitInterval(0.25), one << (31 - 2));
    // Any 31-bit component is an exact double
    for ( n = 0; n < 100000UL; n++ ) {
        const Index component = Support::word(n * 2654435761UL) >> 1;
        ASSERT_EQ(generator.fromUnitInterval(generator.toUnitInterval(component)), component);
    }
}

TEST(Niederreiter31Test, given_anyIndex_when_radicalInverse_then_bitsMirrored) {
    // 1. Arrange
    const Niederreiter31 generator;
    Index n;

    for ( n = 0; n < 100000UL; n++ ) {
        // 2. Action
        const Index value = Support::word(n * 2654435761UL) & (Support::rangeSize(generator) - 1);

        // 3. Assert
        ASSERT_EQ(generator.radicalInverse(value), Support::mirroredBits(value, generator.getNumberOfBits()));
    }
    EXPECT_EQ(generator.radicalInverse(0), (Index)0);
    EXPECT_EQ(generator.radicalInverse(1), Support::rangeSize(generator) >> 1);
    EXPECT_EQ(generator.radicalInverse(Support::rangeSize(generator) - 1), Support::rangeSize(generator) - 1);
}

// The generator matrix of the first component is the identity [BRAT1992]:
// component 0 is the radical inverse of the unskipped index
TEST(Niederreiter31Test, given_anyIndex_when_pointGenerated_then_firstComponentIsRadicalInverse) {
    // 1. Arrange
    const Niederreiter31 generator;
    Niederreiter31::Point point;
    Index n;

    for ( n = 0; n < 100000UL; n++ ) {
        // 2. Action
        generator.getPoint(n, point);

        // 3. Assert
        ASSERT_EQ(point[0], Support::mirroredBits(n + generator.getSkip(), generator.getNumberOfBits()));
    }
}

TEST(Niederreiter31Test, given_everyComponent_when_alignedBlockOfPoints_then_oneInEachCell) {
    // 1. Arrange
    const Niederreiter31 generator;

    // 2. Action and 3. Assert
    Support::checkComponentStratification(generator);
}

TEST(Niederreiter31Test, given_dyadicBoxes_when_nextPointInRangeSearched_then_firstPointInBoxFound) {
    // 1. Arrange
    const Niederreiter31 generator;

    // 2. Action and 3. Assert
    Support::checkRangeSearch(generator);
}

// Fixed bug: the old static search corrupted its state on overflow and
// returned nullptr; now it fails without side effects
TEST(Niederreiter31Test, given_endOfIndexRange_when_nextPointInRangeSearched_then_failsWithoutChanges) {
    // 1. Arrange
    const Niederreiter31 generator;

    // 2. Action and 3. Assert
    Support::checkOverflow(generator);
}

TEST(Niederreiter31Test, given_pointsOfUnitSquare_when_folded_then_inStandardTriangle) {
    // 1. Arrange
    const Niederreiter31 generator;

    // 2. Action and 3. Assert
    Support::checkFolding(generator, 2654435761UL, Support::word(40503UL * 69069UL));
}

TEST(Niederreiter31Test, given_anyIndex_when_samePointRequestedTwice_then_identical) {
    // 1. Arrange
    const Niederreiter31 generator;
    Niederreiter31::Point first;
    Niederreiter31::Point other;
    Niederreiter31::Point again;
    unsigned c;
    generator.getPoint(123456UL, first);

    // 2. Action
    generator.getPoint(7, other);
    generator.getPoint(123456UL, again);

    // 3. Assert
    for ( c = 0; c < generator.getDimension(); c++ ) {
        EXPECT_EQ(again[c], first[c]);
    }
}

/**
Hash of points, radical inverses and folded samples, from the static
implementation before the immutable redesign (RenderPark, 2026)
*/
TEST(Niederreiter31Test, given_pointsRadicalInversesAndFolds_when_hashed_then_matchPreRedesignOutput) {
    // 1. Arrange
    const Niederreiter31 generator;
    CharacterizationHash hash;
    Niederreiter31::Point point;
    Index n;
    unsigned c;

    // 2. Action
    for ( n = 0; n < 300000UL; n++ ) {
        generator.getPoint(n, point);
        for ( c = 0; c < generator.getDimension(); c++ ) {
            hash.addUnsigned(point[c]);
        }
    }
    for ( n = 2147483647UL - 4096UL - 1000UL; n < 2147483647UL - 4096UL; n++ ) {
        generator.getPoint(n, point);
        for ( c = 0; c < generator.getDimension(); c++ ) {
            hash.addUnsigned(point[c]);
        }
    }
    for ( n = 0; n < 100000UL; n++ ) {
        hash.addUnsigned(generator.radicalInverse(Support::word(n * 2654435761UL)));
    }
    for ( n = 0; n < 100000UL; n++ ) {
        Index a = Support::word(n * 2654435761UL) >> 1;
        Index b = Support::word(n * 40503UL * 69069UL) >> 1;
        generator.foldSample(&a, &b);
        hash.addUnsigned(a);
        hash.addUnsigned(b);
    }

    // 3. Assert
    if ( !EXPECT_TRUE(hash.matches(0xd764e205UL, 0x7ebf00f2UL)) ) {
        printf("hash 0x%08lx%08lx\n", hash.getHigh(), hash.getLow());
    }
}

/**
Hash of 40 consecutive range searches up and down, for the boxes of up to
8 bits, from the static implementation before the immutable redesign
*/
TEST(Niederreiter31Test, given_dyadicBoxes_when_rangeSearchesHashed_then_matchPreRedesignOutput) {
    // 1. Arrange
    const Niederreiter31 generator;
    CharacterizationHash hash;
    int nmsb;
    int direction;
    int k;
    Index cell;
    unsigned c;

    // 2. Action
    for ( nmsb = 0; nmsb <= 8; nmsb++ ) {
        for ( cell = 0; cell < ((Index)1 << (2 * nmsb)) && cell < 64; cell++ ) {
            const Index msb1 = cell & (((Index)1 << nmsb) - 1);
            const Index rmsb2 = nmsb ? ((cell >> nmsb) << (generator.getNumberOfBits() - nmsb)) : 0;
            for ( direction = -1; direction <= 1; direction += 2 ) {
                Index index = direction > 0 ? 0 : (1UL << 28);
                for ( k = 0; k < 40; k++ ) {
                    Niederreiter31::Point point;
                    if ( !generator.getNextPointInRange(&index, direction, nmsb, msb1, rmsb2, point) ) {
                        hash.addUnsigned(0xDEAD);
                        break;
                    }
                    hash.addUnsigned(index);
                    for ( c = 0; c < generator.getDimension(); c++ ) {
                        hash.addUnsigned(point[c]);
                    }
                    index = Support::word(index + (Index)(long)direction);
                }
            }
        }
    }

    // 3. Assert
    if ( !EXPECT_TRUE(hash.matches(0x95d04641UL, 0x8c1c525aUL)) ) {
        printf("hash 0x%08lx%08lx\n", hash.getHigh(), hash.getLow());
    }
}

TEST(Niederreiter31Test, given_alignedBlocks_when_firstTwoComponents_then_zeroMNets) {
    // 1. Arrange
    const Niederreiter31 generator;

    // 2. Action and 3. Assert
    Support::checkFirstTwoComponentsAreZeroMNets(generator, (Index)1 << 28);
}

TEST(Niederreiter31Test, given_consecutiveIndices_when_pointsGenerated_then_matchSequentialDefinition) {
    // 1. Arrange
    const Niederreiter31 generator;

    // 2. Action and 3. Assert
    Support::checkSequentialDefinition(generator, 0, 1UL << 17);
    // The last 2^16 points of the index range
    Support::checkSequentialDefinition(generator, Support::rangeSize(generator) - generator.getSkip() - 65537UL,
                                       1UL << 16);
}

TEST(Niederreiter31Test, given_anyIndex_when_pointGenerated_then_secondComponentIsPascalMatrixProduct) {
    // 1. Arrange
    const Niederreiter31 generator;

    // 2. Action and 3. Assert
    Support::checkSecondComponentIsPascalMatrixProduct(generator, 2654435761UL);
}

TEST(Niederreiter31Test, given_stratifiedPoints_when_folded_then_cellsMapToCellsTwoToOne) {
    // 1. Arrange
    const Niederreiter31 generator;

    // 2. Action and 3. Assert
    Support::checkFoldingKeepsStratification(generator, 2654435761UL);
}

VITRAL_TEST_MAIN()
