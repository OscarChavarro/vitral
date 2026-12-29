#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/lang/ArrayIndexOutOfBoundsException.h"
#include "java/lang/NullPointerException.h"
#include "java/util/zip/CRC32.h"

// The expected values are the ones that JDK 17 gives

TEST(CRC32Test, given_bytes_when_updating_then_theirChecksum)
{
    // Arrange
    const unsigned char digits[] = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};
    CRC32 whole;
    CRC32 pieces;

    // Action
    whole.update(digits, 9);
    pieces.update(digits, 0, 4);
    pieces.update(digits, 4, 5);

    // Assert
    EXPECT_EQ(0xCBF43926UL, whole.getValue());
    EXPECT_EQ(0xCBF43926UL, pieces.getValue());
}

TEST(CRC32Test, given_anInt_when_updatingAfterAReset_then_onlyItsLowestByteCounts)
{
    CRC32 checksum;
    checksum.update(7);
    checksum.reset();
    EXPECT_EQ(0UL, checksum.getValue());
    checksum.update(0x161);
    EXPECT_EQ(0xE8B7BE43UL, checksum.getValue());
}

TEST(CRC32Test, given_wrongArguments_when_updating_then_theExceptionsOfJava)
{
    const unsigned char byte = 0;
    CRC32 checksum;
    EXPECT_THROW(checksum.update(NULL, 0, 1), NullPointerException);
    EXPECT_THROW(checksum.update(&byte, -1, 1), ArrayIndexOutOfBoundsException);
    EXPECT_THROW(checksum.update(&byte, 0, -1), ArrayIndexOutOfBoundsException);
}

VITRAL_TEST_MAIN()
