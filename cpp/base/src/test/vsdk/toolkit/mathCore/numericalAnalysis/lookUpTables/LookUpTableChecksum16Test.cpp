#include <gtest/gtest.h>
#include "vsdk/toolkit/mathCore/numericalAnalysis/lookUpTables/LookUpTableChecksum16.h"

/// CRC-16/ARC polynomial x^16 + x^15 + x^2 + 1 with its bits reversed
const int REVERSED_POLYNOMIAL = 0xA001;

TEST(LookUpTableChecksum16Test, given_everyByte_when_eval_then_tableEntryIsTheBitwiseRemainder) {
    // 1. Arrange
    const LookUpTableChecksum16 table = LookUpTableChecksum16();

    for ( int value = 0; value < 256; value++ ) {
        int remainder = value;
        for ( int bit = 0; bit < 8; bit++ ) {
            remainder = (remainder & 1) != 0 ?
                (remainder >> 1) ^ REVERSED_POLYNOMIAL : remainder >> 1;
        }

        // Action
        const int entry = table.eval(value);
        const int wrappedEntry = table.eval(value + 256);

        // Assert
        EXPECT_EQ(entry, remainder);
        EXPECT_EQ(wrappedEntry, remainder);
    }
}

/**
0xBB3D is the published check value of CRC-16/ARC, that is, the checksum
of the nine digits "123456789".
*/
TEST(LookUpTableChecksum16Test, given_standardCheckString_when_eval_then_publishedChecksumIsObtained) {
    // 1. Arrange
    const LookUpTableChecksum16 table = LookUpTableChecksum16();
    const char *digits = "123456789-ignored";

    // Action
    const int checksum = table.eval(digits, 9);
    const int emptyChecksum = table.eval(digits, 0);

    // Assert
    EXPECT_EQ(checksum, 0xBB3D);
    EXPECT_EQ(emptyChecksum, 0);
}
