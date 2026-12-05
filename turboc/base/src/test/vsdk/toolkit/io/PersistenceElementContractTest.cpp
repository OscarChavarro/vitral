#include <stdio.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/io/ByteArrayInputStream.h"
#include "java/io/ByteArrayOutputStream.h"
#include "java/io/TemporaryFile.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"

// The instance operations of `PersistenceElement`, on the sources of
// `FilePersistenceElement`: a file, a memory buffer and plain streams

// Turbo C++ 3.0 has no 64 bit integers: the sample keeps to 32 bits there
#ifdef VSDK_HAS_LONG_LONG
#define SAMPLE_INT64 VSDK_LL(0x0102030405060708)
#else
#define SAMPLE_INT64 VSDK_LL(0x01020304)
#endif

static const long SAMPLE_SIZE = 1 + 2 + 2 + 4 + 4 + 8 + 8 + 4 + 4 + 8 + 8 + 1 + 5 + 8;

static void
writeSample(PersistenceElement &out)
{
    EXPECT_EQ(PERSISTENCE_OK, out.writeInt8(-2));
    EXPECT_EQ(PERSISTENCE_OK, out.writeInt16LE(0x1234));
    EXPECT_EQ(PERSISTENCE_OK, out.writeInt16BE(0x1234));
    EXPECT_EQ(PERSISTENCE_OK, out.writeInt32LE(0x12345678L));
    EXPECT_EQ(PERSISTENCE_OK, out.writeInt32BE(0x12345678L));
    EXPECT_EQ(PERSISTENCE_OK, out.writeInt64LE(SAMPLE_INT64));
    EXPECT_EQ(PERSISTENCE_OK, out.writeInt64BE(SAMPLE_INT64));
    EXPECT_EQ(PERSISTENCE_OK, out.writeFloat32LE(1.5f));
    EXPECT_EQ(PERSISTENCE_OK, out.writeFloat32BE(-2.0f));
    EXPECT_EQ(PERSISTENCE_OK, out.writeFloat64LE(0.1));
    EXPECT_EQ(PERSISTENCE_OK, out.writeFloat64BE(-0.25));
    EXPECT_EQ(PERSISTENCE_OK, out.writeBoolean(TRUE));
    EXPECT_EQ(PERSISTENCE_OK, out.writeAsciiString("name"));
    EXPECT_EQ(PERSISTENCE_OK, out.writeUtf8Line("\xc3\xb1" "and\xc3\xba"));
}

static void
expectSample(PersistenceElement &in)
{
    int intValue = 0;
    long longIntValue = 0;
    unsigned long unsignedValue = 0;
    long long longValue = 0;
    float floatValue = 0.0f;
    double doubleValue = 0.0;
    BOOLEAN boolValue = FALSE;
    String text;

    EXPECT_EQ(PERSISTENCE_OK, in.readInt8(&intValue));
    EXPECT_EQ(-2, intValue);
    EXPECT_EQ(PERSISTENCE_OK, in.readUInt16LE(&longIntValue));
    EXPECT_EQ(0x1234L, longIntValue);
    EXPECT_EQ(PERSISTENCE_OK, in.readInt16BE(&intValue));
    EXPECT_EQ(0x1234, intValue);
    EXPECT_EQ(PERSISTENCE_OK, in.readInt32LE(&longIntValue));
    EXPECT_EQ(0x12345678L, longIntValue);
    EXPECT_EQ(PERSISTENCE_OK, in.readUInt32BE(&unsignedValue));
    EXPECT_EQ(0x12345678UL, unsignedValue);
    EXPECT_EQ(PERSISTENCE_OK, in.readInt64LE(&longValue));
    EXPECT_EQ(SAMPLE_INT64, longValue);
    EXPECT_EQ(PERSISTENCE_OK, in.readInt64BE(&longValue));
    EXPECT_EQ(SAMPLE_INT64, longValue);
    EXPECT_EQ(PERSISTENCE_OK, in.readFloat32LE(&floatValue));
    EXPECT_FLOAT_EQ(1.5f, floatValue);
    EXPECT_EQ(PERSISTENCE_OK, in.readFloat32BE(&floatValue));
    EXPECT_FLOAT_EQ(-2.0f, floatValue);
    EXPECT_EQ(PERSISTENCE_OK, in.readFloat64LE(&doubleValue));
    EXPECT_DOUBLE_EQ(0.1, doubleValue);
    EXPECT_EQ(PERSISTENCE_OK, in.readFloat64BE(&doubleValue));
    EXPECT_DOUBLE_EQ(-0.25, doubleValue);
    EXPECT_EQ(PERSISTENCE_OK, in.readBoolean(&boolValue));
    EXPECT_TRUE(boolValue);
    EXPECT_EQ(PERSISTENCE_OK, in.readAsciiString(&text));
    EXPECT_STREQ("name", text.c_str());
    EXPECT_EQ(PERSISTENCE_OK, in.readUtf8Line(&text));
    EXPECT_STREQ("\xc3\xb1" "and\xc3\xba", text.c_str());
}

TEST(PersistenceElementContractTest, given_aFile_when_writingAndReadingTheSample_then_readsItBackAndSeeks)
{
    // 1. Arrange
    TemporaryFile file;
    FilePersistenceElement *out = FilePersistenceElement::open(file.name(), FilePersistenceElement::OPEN_WRITE);
    ASSERT_NE(NULL, out);
    writeSample(*out);
    long offset = 0;
    EXPECT_EQ(PERSISTENCE_OK, out->position(&offset));
    EXPECT_EQ(SAMPLE_SIZE, offset);
    EXPECT_EQ(PERSISTENCE_OK, out->close());
    delete out;

    // Action
    FilePersistenceElement *in = FilePersistenceElement::open(file.name(), FilePersistenceElement::OPEN_READ);

    // Assert
    ASSERT_NE(NULL, in);
    long size = 0;
    long value = 0;
    int shortValue = 0;
    EXPECT_TRUE(in->isSeekable());
    EXPECT_EQ(PERSISTENCE_OK, in->length(&size));
    EXPECT_EQ(SAMPLE_SIZE, size);
    expectSample(*in);
    EXPECT_EQ(PERSISTENCE_OK, in->position(&offset));
    EXPECT_EQ(SAMPLE_SIZE, offset);
    EXPECT_EQ(PERSISTENCE_OK, in->seek(1));
    EXPECT_EQ(PERSISTENCE_OK, in->readInt16LE(&shortValue));
    EXPECT_EQ(0x1234, shortValue);
    EXPECT_EQ(PERSISTENCE_OK, in->skip(2));
    EXPECT_EQ(PERSISTENCE_OK, in->readInt32LE(&value));
    EXPECT_EQ(0x12345678L, value);
    EXPECT_EQ(PERSISTENCE_OK, in->position(&offset));
    EXPECT_EQ(9L, offset);
    delete in;
}

TEST(PersistenceElementContractTest, given_streams_when_writingAndReadingTheSample_then_countPositions)
{
    // 1. Arrange
    ByteArrayOutputStream bytes;
    FilePersistenceElement out(&bytes);
    writeSample(out);
    EXPECT_FALSE(out.isSeekable());

    // Action
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(bytes.toByteArray(), (int)bytes.size());

    // Assert
    long size = 0;
    EXPECT_TRUE(in->isSeekable());
    EXPECT_EQ(PERSISTENCE_OK, in->length(&size));
    EXPECT_EQ(SAMPLE_SIZE, size);
    expectSample(*in);
    delete in;
}

TEST(PersistenceElementContractTest, given_shortData_when_readingPastTheirEnd_then_returnEndOfStream)
{
    // 1. Arrange
    const unsigned char data[] = {1, 2, 3};
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(data, 3);
    long value = 0;
    long offset = 0;

    // Action / Assert
    EXPECT_EQ(PERSISTENCE_END_OF_STREAM, in->readInt32LE(&value));
    EXPECT_EQ(PERSISTENCE_OK, in->seek(2));
    EXPECT_EQ(PERSISTENCE_END_OF_STREAM, in->skip(5));
    EXPECT_EQ(PERSISTENCE_OK, in->position(&offset));
    EXPECT_EQ(3L, offset);
    EXPECT_EQ(PERSISTENCE_END_OF_STREAM, in->seek(4));
    EXPECT_EQ(PERSISTENCE_INVALID_ARGUMENT, in->readInt8((int *)NULL));
    delete in;
}

TEST(PersistenceElementContractTest, given_paddedNames_when_readingFixedSizeStrings_then_dropThePadding)
{
    // 1. Arrange
    const unsigned char data[] = {'s', 't', 'a', 'n', 'd', 0, 0, 0, 'r', 'u', 'n', '\r', '\n', 'a', ',', 'b'};
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(data, 16);
    const unsigned char separators[] = {','};
    String text;
    long offset = 0;

    // Action / Assert
    EXPECT_EQ(PERSISTENCE_OK, in->readFixedSizeAsciiString(8, &text));
    EXPECT_STREQ("stand", text.c_str());
    EXPECT_EQ(PERSISTENCE_OK, in->readAsciiLine(&text));
    EXPECT_STREQ("run", text.c_str());
    EXPECT_EQ(PERSISTENCE_OK, in->readAsciiToken(separators, 1, &text));
    EXPECT_STREQ("a", text.c_str());
    EXPECT_EQ(PERSISTENCE_OK, in->position(&offset));
    EXPECT_EQ(15L, offset);
    delete in;
}

TEST(PersistenceElementContractTest, given_theFileElement_when_usingLabels_then_ignoresThem)
{
    // 1. Arrange
    const unsigned char data[4] = {0, 0, 0, 0};
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(data, 4);
    long value = 0;
    long offset = 0;

    // Action
    PersistenceLabel *label = in->startLabel("java.lang.Object", "value");
    in->readInt32LE(&value);
    in->endLabel(label);

    // Assert
    EXPECT_EQ(&PersistenceLabel::NONE, label);
    EXPECT_EQ(PERSISTENCE_OK, in->position(&offset));
    EXPECT_EQ(4L, offset);
    delete in;
}

VITRAL_TEST_MAIN()
