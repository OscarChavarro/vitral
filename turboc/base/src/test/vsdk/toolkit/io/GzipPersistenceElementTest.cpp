#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include <stdio.h>
#include <string.h>
#include "java/io/ByteArrayOutputStream.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/GzipPersistenceElement.h"

/**
`GzipPersistenceElement` over `etc/geometry/vrml/earth.wrl.gz`, made by `gzip`
from `etc/geometry/vrml/earth.wrl`. C++ only: Java and TypeScript read gzip with
their platforms' classes.

Turbo C++ port note: the bytes are kept in `ByteArrayOutputStream`s
instead of `std::string`s.
*/
static void fileBytes(const char* path, ByteArrayOutputStream& bytes)
{
    FILE* in = fopen(path, "rb");
    if ( in == NULL ) {
        return;
    }
    int c;
    while ( (c = fgetc(in)) != EOF ) {
        bytes.write(c);
    }
    fclose(in);
}

/// The bytes are not copied: they must live as long as the element
static PersistenceElement* elementOf(const ByteArrayOutputStream& bytes)
{
    return FilePersistenceElement::ofBytes(bytes.toByteArray(), bytes.size());
}

// Helpers of the cases that inflate, built only with zlib
#ifdef VITRAL_WITH_ZLIB

/// Appends the first `count` bytes of `from` to `to`
static void appendBytes(ByteArrayOutputStream& to, const ByteArrayOutputStream& from, int count)
{
    to.write(from.toByteArray(), 0, count);
}

/// Every byte the element gives, up to its end
static void readAll(PersistenceElement* element, ByteArrayOutputStream& bytes)
{
    int value = 0;
    while ( element->readUInt8(&value) == PERSISTENCE_OK ) {
        bytes.write(value);
    }
}

/// True when the first `count` bytes of both are the same
static BOOLEAN sameBytes(const ByteArrayOutputStream& a, const ByteArrayOutputStream& b, int count)
{
    if ( a.size() < count || b.size() < count ) {
        return FALSE;
    }
    return memcmp(a.toByteArray(), b.toByteArray(), count) == 0;
}

/// True when both have the same bytes
static BOOLEAN sameBytes(const ByteArrayOutputStream& a, const ByteArrayOutputStream& b)
{
    return a.size() == b.size() && sameBytes(a, b, a.size());
}

#endif

const char* const PLAIN = VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml/earth.wrl";
const char* const COMPRESSED = VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml/earth.wrl.gz";

TEST(GzipPersistenceElementTest, given_elements_when_checkingTheMagicNumber_then_findsGzipAndKeepsThePosition)
{
    // 1. Arrange
    ByteArrayOutputStream compressed;
    fileBytes(COMPRESSED, compressed);
    ByteArrayOutputStream plain;
    fileBytes(PLAIN, plain);
    ASSERT_GT(compressed.size(), 2);
    PersistenceElement* gzip = elementOf(compressed);
    PersistenceElement* text = elementOf(plain);

    // Action and assert
    EXPECT_TRUE(GzipPersistenceElement::startsWithGzipMagic(gzip));
    EXPECT_FALSE(GzipPersistenceElement::startsWithGzipMagic(text));
    long position = -1;
    ASSERT_EQ(gzip->position(&position), PERSISTENCE_OK);
    EXPECT_EQ(position, 0);
    int first = 0;
    ASSERT_EQ(gzip->readUInt8(&first), PERSISTENCE_OK);
    EXPECT_EQ(first, 0x1f);
    EXPECT_FALSE(GzipPersistenceElement::startsWithGzipMagic(NULL));
    delete gzip;
    delete text;
}

#ifdef VITRAL_WITH_ZLIB

TEST(GzipPersistenceElementTest, given_gzipFile_when_reading_then_givesTheBytesOfTheOriginal)
{
    // 1. Arrange
    ByteArrayOutputStream compressed;
    fileBytes(COMPRESSED, compressed);
    ByteArrayOutputStream plain;
    fileBytes(PLAIN, plain);
    ASSERT_GT(plain.size(), 0);
    GzipPersistenceElement* element = GzipPersistenceElement::of(elementOf(compressed));
    ASSERT_TRUE(element != NULL);

    // Action
    ByteArrayOutputStream inflated;
    readAll(element, inflated);

    // Assert
    EXPECT_TRUE(GzipPersistenceElement::isAvailable());
    EXPECT_TRUE(sameBytes(inflated, plain));
    EXPECT_TRUE(element->getProblem().isEmpty());
    EXPECT_FALSE(element->isSeekable());
    delete element;
}

TEST(GzipPersistenceElementTest, given_twoGzipMembers_when_reading_then_givesBothOneAfterTheOther)
{
    // 1. Arrange: RFC 1952, 2.2: a gzip file is a series of members
    ByteArrayOutputStream compressed;
    fileBytes(COMPRESSED, compressed);
    ByteArrayOutputStream plain;
    fileBytes(PLAIN, plain);
    ByteArrayOutputStream twice;
    appendBytes(twice, compressed, compressed.size());
    appendBytes(twice, compressed, compressed.size());
    ByteArrayOutputStream plainTwice;
    appendBytes(plainTwice, plain, plain.size());
    appendBytes(plainTwice, plain, plain.size());
    GzipPersistenceElement* element = GzipPersistenceElement::of(elementOf(twice));

    // Action
    ByteArrayOutputStream inflated;
    readAll(element, inflated);

    // Assert
    EXPECT_TRUE(sameBytes(inflated, plainTwice));
    EXPECT_TRUE(element->getProblem().isEmpty());
    delete element;
}

TEST(GzipPersistenceElementTest, given_zeroPaddingAfterTheLastMember_when_reading_then_ignoresIt)
{
    // 1. Arrange: as Java's GZIPInputStream, bytes after the last member
    // that do not start another one are not data
    ByteArrayOutputStream compressed;
    fileBytes(COMPRESSED, compressed);
    ByteArrayOutputStream plain;
    fileBytes(PLAIN, plain);
    ByteArrayOutputStream padded;
    appendBytes(padded, compressed, compressed.size());
    int i;
    for ( i = 0; i < 16; i++ ) {
        padded.write(0);
    }
    GzipPersistenceElement* element = GzipPersistenceElement::of(elementOf(padded));

    // Action
    ByteArrayOutputStream inflated;
    readAll(element, inflated);

    // Assert
    EXPECT_TRUE(sameBytes(inflated, plain));
    EXPECT_TRUE(element->getProblem().isEmpty());
    delete element;
}

TEST(GzipPersistenceElementTest, given_truncatedGzipFile_when_reading_then_endsAndTellsTheProblem)
{
    // 1. Arrange
    ByteArrayOutputStream compressed;
    fileBytes(COMPRESSED, compressed);
    ByteArrayOutputStream plain;
    fileBytes(PLAIN, plain);
    ByteArrayOutputStream half;
    appendBytes(half, compressed, compressed.size() / 2);
    GzipPersistenceElement* element = GzipPersistenceElement::of(elementOf(half));

    // Action
    ByteArrayOutputStream inflated;
    readAll(element, inflated);

    // Assert
    EXPECT_LT(inflated.size(), plain.size());
    EXPECT_TRUE(sameBytes(inflated, plain, inflated.size()));
    EXPECT_FALSE(element->getProblem().isEmpty());
    delete element;
}

TEST(GzipPersistenceElementTest, given_corruptGzipFile_when_reading_then_endsAndTellsTheProblem)
{
    // 1. Arrange: a changed byte of the deflated data breaks its codes or
    // its CRC-32
    ByteArrayOutputStream original;
    fileBytes(COMPRESSED, original);
    int middle = original.size() / 2;
    ByteArrayOutputStream compressed;
    appendBytes(compressed, original, middle);
    compressed.write(original.toByteArray()[middle] ^ 0x5a);
    compressed.write(original.toByteArray(), middle + 1, original.size() - middle - 1);
    GzipPersistenceElement* element = GzipPersistenceElement::of(elementOf(compressed));

    // Action
    ByteArrayOutputStream inflated;
    readAll(element, inflated);

    // Assert
    EXPECT_FALSE(element->getProblem().isEmpty());
    delete element;
}

#else

TEST(GzipPersistenceElementTest, given_buildWithoutZlib_when_decorating_then_givesNothing)
{
    // 1. Arrange
    ByteArrayOutputStream compressed;
    fileBytes(COMPRESSED, compressed);

    // Action and assert
    EXPECT_FALSE(GzipPersistenceElement::isAvailable());
    EXPECT_TRUE(GzipPersistenceElement::of(elementOf(compressed)) == NULL);
}

#endif

VITRAL_TEST_MAIN()
