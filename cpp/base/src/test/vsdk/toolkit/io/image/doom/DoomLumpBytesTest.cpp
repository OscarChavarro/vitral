#include <gtest/gtest.h>

#include "java/io/IOException.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/image/doom/DoomLumpBytes.h"

/**
The tests of DoomLumpBytes, with their helpers.
*/
class DoomLumpBytesTest : public ::testing::Test
{
  protected:
    /**
    The message of the reading of a lump of a length from the bytes, or an empty text
    */
    static java::String messageOf(const unsigned char *bytes, int size, int length);
};

java::String DoomLumpBytesTest::messageOf(const unsigned char *bytes, int size, int length)
{
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(bytes, size);
    java::String message;
    try
    {
        const DoomLumpBytes lump(*in, length, "Reader", "byte[]", "lump");
    }
    catch (const java::IOException &e)
    {
        message = e.getMessage();
    }
    delete in;
    return message;
}

TEST_F(DoomLumpBytesTest, ReadsNumbersAndNames)
{
    // Arrange: -2 in 16 bits, then 0x80000001 in 32 bits, a name that ends in a zero and one of 8 characters
    const unsigned char bytes[] = { 0xFE, 0xFF, 1, 0, 0, 0x80, 'S', 'K', 'Y', '1', 0, 'x', 'x', 'x',
                                    'S', 'T', 'A', 'R', 'T', 'A', 'N', '3' };
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(bytes, static_cast<int>(sizeof(bytes)));

    // Action
    const DoomLumpBytes lump(*in, static_cast<int>(sizeof(bytes)), "Reader", "byte[]", "lump");
    delete in;

    // Assert
    EXPECT_EQ(22, lump.size());
    EXPECT_EQ(0xFE, lump.readUnsignedByte(0));
    EXPECT_EQ(-2, lump.readShort(0));
    EXPECT_EQ(1, lump.readShort(2));
    EXPECT_EQ(-2147483647, lump.readInt(2));
    EXPECT_STREQ("SKY1", lump.readName(6).c_str());
    EXPECT_STREQ("STARTAN3", lump.readName(14).c_str());
    EXPECT_STREQ("KY", lump.readText(7, 2).c_str());
    EXPECT_THROW(lump.readUnsignedByte(-1), java::IOException);
    EXPECT_THROW(lump.readShort(21), java::IOException);
    EXPECT_THROW(lump.readName(15), java::IOException);
}

TEST_F(DoomLumpBytesTest, ReportsWhatItCanNotRead)
{
    // Arrange
    const unsigned char bytes[] = { 1, 2, 3 };

    // Action and assert: the messages start with the reader of the lump
    EXPECT_STREQ("", messageOf(bytes, 3, 3).c_str());
    EXPECT_STREQ("", messageOf(bytes, 3, 0).c_str());
    EXPECT_STREQ("Reader: can not read the lump", messageOf(bytes, 3, 4).c_str());
    EXPECT_STREQ("Reader: negative length", messageOf(bytes, 3, -1).c_str());
}
