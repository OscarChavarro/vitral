#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#ifdef VITRAL_WITH_ZLIB
#include "java/lang/ArrayIndexOutOfBoundsException.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/NullPointerException.h"
#include "java/lang/StringBuilder.h"
#include "java/util/zip/DataFormatException.h"
#include "java/util/zip/Inflater.h"

// The expected values are the ones that JDK 17 gives

enum { TEXT_LENGTH = 23 };
static const char TEXT[] = "hello world hello world";
static const long TEXT_ADLER = 1776748761L;
static const unsigned char DICTIONARY[] = {'w', 'o', 'r', 'l', 'd', ' ', 'h', 'e', 'l', 'l', 'o'};
enum { DICTIONARY_LENGTH = 11 };

// The text as Java's Deflater writes it: with the format of zlib, alone, and with a dictionary. Three other bytes
// follow each one.
enum { ZLIB_LENGTH = 22 };
static const unsigned char ZLIB[] = {120, 156, 203, 72, 205, 201, 201, 87, 40, 207, 47, 202, 73, 81, 200, 64, 176, 1,
    105, 231, 8, 217, 0, 0, 0};
enum { RAW_LENGTH = 16 };
static const unsigned char RAW[] = {203, 72, 205, 201, 201, 87, 40, 207, 47, 202, 73, 81, 200, 64, 176, 1, 0, 0, 0};
enum { WITH_DICTIONARY_LENGTH = 19 };
static const unsigned char WITH_DICTIONARY[] = {120, 187, 26, 131, 4, 93, 3, 19, 10, 229, 8, 1, 8, 27, 0, 105, 231, 8,
    217, 0, 0, 0};

/// BORROW: `bytesRef`: valid during the call; never deleted here.
static String
textOf(const unsigned char *bytesRef, int length)
{
    StringBuilder text;
    text.append(((const char *)(bytesRef)), 0, length);
    return text.toString();
}

#ifndef VSDK_WITHOUT_EXCEPTIONS
/// @return the message of `DataFormatException`, with a byte changed
/// BORROW: `bytesRef`: valid during the call; never deleted here.
static String
problemOf(const unsigned char *bytesRef, int length, BOOLEAN nowrap, int place, int bytesRead, int bytesWritten)
{
    unsigned char bytes[64];
    for ( int i = 0; i < length; i++ ) {
        bytes[i] = bytesRef[i];
    }
    bytes[place] ^= 0x55;
    unsigned char result[64];
    Inflater inflater(nowrap);
    inflater.setInput(bytes, length);
    try {
        inflater.inflate(result, 64);
    }
    catch ( const DataFormatException &problem ) {
        EXPECT_EQ(bytesRead, inflater.getTotalIn());
        EXPECT_EQ(bytesWritten, inflater.getTotalOut());
        return problem.getMessage();
    }
    return String("no problem");
}
#endif

TEST(InflaterTest, given_zlibOrRawData_when_inflating_then_theTextAndTheCounts)
{
    for ( int i = 0; i < 2; i++ ) {
        // Arrange
        const BOOLEAN nowrap = i == 1;
        const int length = nowrap ? ((int)(RAW_LENGTH)) : ((int)(ZLIB_LENGTH));
        unsigned char result[100];
        Inflater inflater(nowrap);
        EXPECT_TRUE(inflater.needsInput());
        EXPECT_EQ(nowrap ? 0L : 1L, inflater.getAdler());

        // Action
        inflater.setInput(nowrap ? RAW : ZLIB, 0, length + 3);
        const int count = inflater.inflate(result, 100);

        // Assert
        EXPECT_STREQ(TEXT, textOf(result, count).c_str());
        EXPECT_TRUE(inflater.finished());
        EXPECT_FALSE(inflater.needsDictionary());
        EXPECT_FALSE(inflater.needsInput());
        EXPECT_EQ(3, inflater.getRemaining());
        EXPECT_EQ(length, inflater.getTotalIn());
        EXPECT_EQ(length, inflater.getBytesRead());
        EXPECT_EQ(TEXT_LENGTH, inflater.getTotalOut());
        EXPECT_EQ(TEXT_LENGTH, inflater.getBytesWritten());
        EXPECT_EQ(nowrap ? 0L : TEXT_ADLER, inflater.getAdler());
        EXPECT_EQ(0, inflater.inflate(result, 100));
    }
}

TEST(InflaterTest, given_oneByteEachTime_when_inflating_then_theSameText)
{
    // Arrange
    unsigned char result[TEXT_LENGTH + 1];
    int count = 0;
    int used = 0;
    Inflater inflater;

    // Action
    while ( !inflater.finished() && used <= ZLIB_LENGTH ) {
        if ( inflater.needsInput() && used < ZLIB_LENGTH ) {
            inflater.setInput(ZLIB, used, 1);
            used++;
        }
        count += inflater.inflate(result, count, count < TEXT_LENGTH ? 1 : 0);
    }

    // Assert
    EXPECT_TRUE(inflater.finished());
    EXPECT_STREQ(TEXT, textOf(result, count).c_str());
    EXPECT_EQ(ZLIB_LENGTH, inflater.getTotalIn());
}

TEST(InflaterTest, given_dataWithADictionary_when_inflating_then_asksForIt)
{
    // Arrange
    unsigned char result[100];
    Inflater inflater;
    inflater.setInput(WITH_DICTIONARY, WITH_DICTIONARY_LENGTH + 3);

    // Action, Assert
    EXPECT_THROW(inflater.setDictionary(DICTIONARY, DICTIONARY_LENGTH), IllegalArgumentException);
    EXPECT_EQ(0, inflater.inflate(result, 100));
    EXPECT_TRUE(inflater.needsDictionary());
    EXPECT_FALSE(inflater.finished());
    EXPECT_EQ(444793949L, inflater.getAdler());
    EXPECT_EQ(16, inflater.getRemaining());
    EXPECT_EQ(6, inflater.getTotalIn());
    EXPECT_THROW(inflater.setDictionary(DICTIONARY, 5), IllegalArgumentException);
    inflater.setDictionary(DICTIONARY, DICTIONARY_LENGTH);
    EXPECT_FALSE(inflater.needsDictionary());
    EXPECT_STREQ(TEXT, textOf(result, inflater.inflate(result, 100)).c_str());
    EXPECT_EQ(TEXT_ADLER, inflater.getAdler());
    EXPECT_TRUE(inflater.finished());
}

TEST(InflaterTest, given_buffers_when_inflating_then_theirPositionsAdvance)
{
    // Arrange
    unsigned char compressed[WITH_DICTIONARY_LENGTH + 1];
    for ( int i = 0; i < WITH_DICTIONARY_LENGTH; i++ ) {
        compressed[i + 1] = WITH_DICTIONARY[i];
    }
    unsigned char words[DICTIONARY_LENGTH];
    for ( int j = 0; j < DICTIONARY_LENGTH; j++ ) {
        words[j] = DICTIONARY[j];
    }
    unsigned char result[40];
    ByteBuffer input = ByteBuffer::wrap(compressed, WITH_DICTIONARY_LENGTH + 1);
    input.position(1);
    ByteBuffer dictionary = ByteBuffer::wrap(words, DICTIONARY_LENGTH);
    ByteBuffer output = ByteBuffer::wrap(result, 40);
    output.position(2);
    Inflater inflater;
    inflater.setInput(&input);

    // Action
    EXPECT_EQ(0, inflater.inflate(output));
    EXPECT_EQ(7, input.position());
    inflater.setDictionary(dictionary);
    const int count = inflater.inflate(output);

    // Assert
    EXPECT_EQ(TEXT_LENGTH, count);
    EXPECT_EQ(DICTIONARY_LENGTH, dictionary.position());
    EXPECT_EQ(WITH_DICTIONARY_LENGTH + 1, input.position());
    EXPECT_EQ(TEXT_LENGTH + 2, output.position());
    EXPECT_TRUE(inflater.needsInput());
    EXPECT_STREQ(TEXT, textOf(result + 2, count).c_str());
}

#ifndef VSDK_WITHOUT_EXCEPTIONS
TEST(InflaterTest, given_damagedBytes_when_inflating_then_theMessageAndTheCountsOfJava)
{
    EXPECT_STREQ("incorrect header check", problemOf(ZLIB, ZLIB_LENGTH, FALSE, 0, 2, 0).c_str());
    EXPECT_STREQ("invalid block type", problemOf(ZLIB, ZLIB_LENGTH, FALSE, 2, 3, 0).c_str());
    EXPECT_STREQ("incorrect data check", problemOf(ZLIB, ZLIB_LENGTH, FALSE, 21, 22, 23).c_str());
    EXPECT_STREQ("invalid block type", problemOf(RAW, RAW_LENGTH, TRUE, 0, 1, 0).c_str());
    EXPECT_STREQ("invalid distance too far back", problemOf(RAW, RAW_LENGTH, TRUE, 1, 4, 1).c_str());
}
#endif

TEST(InflaterTest, given_aWrongDistanceAfterTheOutputIsFull_when_inflating_then_onlyTheNextCallThrows)
{
    // Arrange
    unsigned char damaged[RAW_LENGTH];
    for ( int i = 0; i < RAW_LENGTH; i++ ) {
        damaged[i] = RAW[i];
    }
    damaged[1] ^= 0x55;
    unsigned char result[1];
    Inflater inflater(TRUE);
    inflater.setInput(damaged, RAW_LENGTH);

    // Action, Assert
    EXPECT_EQ(1, inflater.inflate(result, 1));
    EXPECT_THROW(inflater.inflate(result, 1), DataFormatException);
    EXPECT_EQ(1, inflater.getTotalOut());
}

TEST(InflaterTest, given_aReset_when_inflatingOtherData_then_itsText)
{
    unsigned char result[100];
    Inflater inflater;
    for ( int i = 0; i < 2; i++ ) {
        inflater.setInput(ZLIB, ZLIB_LENGTH + 3);
        EXPECT_EQ(TEXT_LENGTH, inflater.inflate(result, 100));
        inflater.reset();
        EXPECT_FALSE(inflater.finished());
        EXPECT_TRUE(inflater.needsInput());
        EXPECT_EQ(0, inflater.getTotalIn());
        EXPECT_EQ(0, inflater.getTotalOut());
        EXPECT_EQ(1, inflater.getAdler());
    }
}

TEST(InflaterTest, given_wrongArgumentsOrAnEndedObject_when_using_then_theExceptionsOfJava)
{
    unsigned char result[10];
    Inflater inflater;
    EXPECT_THROW(inflater.setInput(ZLIB, -1, 2), ArrayIndexOutOfBoundsException);
    EXPECT_THROW(inflater.setInput(((ByteBuffer *)(NULL))), NullPointerException);
    EXPECT_THROW(inflater.inflate(result, 0, -1), ArrayIndexOutOfBoundsException);
    EXPECT_EQ(0, inflater.inflate(result, 10));
    inflater.end();
    inflater.end();
    EXPECT_TRUE(inflater.needsInput());
    EXPECT_THROW(inflater.inflate(result, 10), NullPointerException);
    EXPECT_THROW(inflater.getTotalIn(), NullPointerException);
    EXPECT_THROW(inflater.reset(), NullPointerException);
}
#endif

VITRAL_TEST_MAIN()
