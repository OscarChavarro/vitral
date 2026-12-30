#include <stdio.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/io/ByteArrayOutputStream.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/MonitoredPersistenceElement.h"
#include "vsdk/toolkit/io/RingBufferPersistenceEventSink.h"

// Port of java/base/src/test/vsdk/toolkit/io/MonitoredPersistenceElementTest.java.
// Turbo C++ captures no call sites and has no threads: the socket and queue
// tests are replaced by the one of RingBufferPersistenceEventSink.

// 20 bytes: int32 LE, uint16 BE, float32 LE, "ab" in 4, 2 skipped, "xy\0", 7
static const unsigned char SAMPLE[] = {4, 3, 2, 1, 0x12, 0x34, 0, 0, 0xc0, 0x3f,
                                       'a', 'b', 0, 0, 0xee, 0xee, 'x', 'y', 0, 7};

static String
describe(const PersistenceEvent &e)
{
    char buffer[64];
    String text;

    sprintf(buffer, "%ld ", e.getSequence());
    text += buffer;
    text += PersistenceEvent::operationName(e.getOperation());
    text += " ";
    text += PersistenceEvent::dataTypeName(e.getDataType());
    text += " ";
    text += PersistenceEvent::byteOrderName(e.getByteOrder());
    sprintf(buffer, " %ld+%ld", e.getOffset(), e.getLength());
    text += buffer;
    if ( e.getOperation() == PERSISTENCE_OP_SEEK ) {
        sprintf(buffer, "->%ld", e.getTargetOffset());
        text += buffer;
    }
    if ( e.hasValue() ) {
        text += " value=";
        text += e.getValue();
    }
    sprintf(buffer, " label=%d/%d", e.getLabelId(), e.getParentLabelId());
    text += buffer;
    if ( e.getOperation() == PERSISTENCE_OP_LABEL_START || e.getOperation() == PERSISTENCE_OP_LABEL_END ) {
        text += " ";
        text += e.getLabelType();
        text += ":";
        text += e.getLabelName();
    }
    if ( e.hasError() ) {
        if ( e.getOperation() == PERSISTENCE_OP_ERROR ) {
            text += " error";
        }
        else {
            text += " error=";
            text += e.getError();
        }
    }
    return text;
}

/// Takes out the events of the sink and checks each one against its text
static void
expectEvents(RingBufferPersistenceEventSink &sink, const char *const *expected, int count)
{
    PersistenceEvent event;
    int i;

    EXPECT_EQ(count, sink.getSize());
    for ( i = 0; i < count && sink.poll(&event); i++ ) {
        EXPECT_STREQ(expected[i], describe(event).c_str());
    }
    EXPECT_TRUE(sink.isEmpty());
}

TEST(MonitoredPersistenceElementTest, given_aReadSequenceWithLabels_when_monitored_then_reportsEachOperation)
{
    // 1. Arrange
    RingBufferPersistenceEventSink sink(32);
    FilePersistenceElement *bytes = FilePersistenceElement::ofBytes(SAMPLE, 20);
    MonitoredPersistenceElement in(bytes, &sink);
    long longValue = 0;
    int intValue = 0;
    float floatValue = 0;
    String text;
    PersistenceLabel *header;
    static const char *const expected[] = {
        "0 LABEL_START NONE NOT_APPLICABLE 0+0 label=0/-1 Header:header",
        "1 READ INT32 LITTLE_ENDIAN 0+4 value=16909060 label=-1/0",
        "2 LABEL_START NONE NOT_APPLICABLE 4+0 label=1/0 vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd:position",
        "3 READ UINT16 BIG_ENDIAN 4+2 value=4660 label=-1/1",
        "4 LABEL_END NONE NOT_APPLICABLE 4+2 label=1/0 vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd:position "
        "error=implicitly closed",
        "5 LABEL_END NONE NOT_APPLICABLE 0+6 label=0/-1 Header:header",
        "6 READ FLOAT32 LITTLE_ENDIAN 6+4 value=1.5 label=-1/-1",
        "7 READ FIXED_ASCII_STRING NOT_APPLICABLE 10+4 value=ab label=-1/-1",
        "8 SKIP NONE NOT_APPLICABLE 14+2 label=-1/-1",
        "9 READ ASCII_STRING NOT_APPLICABLE 16+3 value=xy label=-1/-1",
        "10 SEEK NONE NOT_APPLICABLE 19+0->0 label=-1/-1",
        "11 SEEK NONE NOT_APPLICABLE 0+0->19 label=-1/-1",
        "12 READ UINT8 NOT_APPLICABLE 19+1 value=7 label=-1/-1",
        "13 ERROR UINT8 NOT_APPLICABLE 20+0 label=-1/-1 error",
        "14 LABEL_START NONE NOT_APPLICABLE 20+0 label=2/-1 Trailer:trailer",
        "15 LABEL_END NONE NOT_APPLICABLE 20+0 label=2/-1 Trailer:trailer error=implicitly closed",
        "16 CLOSE NONE NOT_APPLICABLE 20+0 label=-1/-1"};
    in.setValueCapture(TRUE);

    // Action
    header = in.startLabel("Header", "header");
    EXPECT_EQ(PERSISTENCE_OK, in.readInt32LE(&longValue));
    EXPECT_EQ(0x01020304L, longValue);
    in.startLabel("vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd", "position");
    EXPECT_EQ(PERSISTENCE_OK, in.readUInt16BE(&longValue));
    EXPECT_EQ(0x1234L, longValue);
    in.endLabel(header);
    in.endLabel(&PersistenceLabel::NONE);
    EXPECT_EQ(PERSISTENCE_OK, in.readFloat32LE(&floatValue));
    EXPECT_TRUE(floatValue == 1.5f);
    EXPECT_EQ(PERSISTENCE_OK, in.readFixedSizeAsciiString(4, &text));
    EXPECT_STREQ("ab", text.c_str());
    EXPECT_EQ(PERSISTENCE_OK, in.skip(2));
    EXPECT_EQ(PERSISTENCE_OK, in.readAsciiString(&text));
    EXPECT_STREQ("xy", text.c_str());
    EXPECT_EQ(PERSISTENCE_OK, in.seek(0));
    EXPECT_EQ(PERSISTENCE_OK, in.seek(19));
    EXPECT_EQ(PERSISTENCE_OK, in.readUInt8(&intValue));
    EXPECT_EQ(7, intValue);
    EXPECT_EQ(PERSISTENCE_END_OF_STREAM, in.readUInt8(&intValue));
    in.startLabel("Trailer", "trailer");
    EXPECT_EQ(PERSISTENCE_OK, in.close());

    // Assert
    expectEvents(sink, expected, 17);
    delete bytes;
}

TEST(MonitoredPersistenceElementTest, given_writes_when_monitored_then_reportsTheirWidths)
{
    // 1. Arrange
    RingBufferPersistenceEventSink sink(8);
    ByteArrayOutputStream bytes;
    FilePersistenceElement file(&bytes);
    MonitoredPersistenceElement out(&file, &sink);
    const unsigned char data[] = {1, 2, 3};
    static const char *const expected[] = {
        "0 WRITE INT64 BIG_ENDIAN 0+8 label=-1/-1",
        "1 WRITE UTF8_LINE NOT_APPLICABLE 8+8 label=-1/-1",
        "2 WRITE BYTES NOT_APPLICABLE 16+2 label=-1/-1",
        "3 CLOSE NONE NOT_APPLICABLE 18+0 label=-1/-1"};

    // Action
    EXPECT_EQ(PERSISTENCE_OK, out.writeInt64BE(-1));
    EXPECT_EQ(PERSISTENCE_OK, out.writeUtf8Line("\xc3\xb1" "and\xc3\xba"));
    EXPECT_EQ(PERSISTENCE_OK, out.writeBytes(data, 1, 2));
    EXPECT_EQ(PERSISTENCE_OK, out.close());

    // Assert
    expectEvents(sink, expected, 4);
    EXPECT_EQ(18L, (long)bytes.size());
}

TEST(MonitoredPersistenceElementTest, given_stackedMonitors_when_queryingPositions_then_forwardLabels)
{
    // 1. Arrange
    RingBufferPersistenceEventSink innerSink(8);
    RingBufferPersistenceEventSink outerSink(8);
    FilePersistenceElement *bytes = FilePersistenceElement::ofBytes(SAMPLE, 20);
    MonitoredPersistenceElement inner(bytes, &innerSink);
    MonitoredPersistenceElement outer(&inner, &outerSink);
    PersistenceEvent event;
    PersistenceLabel *label;
    long value = 0;
    long position = 0;
    outer.setPositionQueryCapture(TRUE);

    // Action
    label = outer.startLabel("Header", "header");
    outer.readInt32LE(&value);
    label->close();
    outer.position(&position);

    // Assert
    EXPECT_EQ(4L, position);
    EXPECT_EQ(3, innerSink.getSize());
    EXPECT_EQ(4, outerSink.getSize());
    EXPECT_TRUE(innerSink.poll(&event));
    EXPECT_TRUE(event.getOperation() == PERSISTENCE_OP_LABEL_START);
    EXPECT_FALSE(event.hasValue());
    delete bytes;
}

TEST(MonitoredPersistenceElementTest, given_events_when_writtenAsJson_then_followTheWireFormat)
{
    // 1. Arrange
    PersistenceEvent read;
    PersistenceEvent seek;
    read.setSequence(3);
    read.setOperation(PERSISTENCE_OP_READ);
    read.setDataType(PERSISTENCE_ASCII_STRING);
    read.setOffset(16);
    read.setLength(5);
    read.setValuePresent(TRUE);
    read.setValue("a\"b\n");
    read.setParentLabelId(2);
    seek.setSequence(4);
    seek.setOperation(PERSISTENCE_OP_SEEK);
    seek.setOffset(21);
    seek.setTargetOffset(100);

    // Action / Assert
    EXPECT_STREQ("{\"sequence\":3,\"operation\":\"READ\",\"dataType\":\"ASCII_STRING\","
                 "\"byteOrder\":\"NOT_APPLICABLE\",\"offset\":16,\"length\":5,\"value\":\"a\\\"b\\n\","
                 "\"labelId\":-1,\"parentLabelId\":2}",
                 read.toJson().c_str());
    EXPECT_STREQ("{\"sequence\":4,\"operation\":\"SEEK\",\"dataType\":\"NONE\",\"byteOrder\":\"NOT_APPLICABLE\","
                 "\"offset\":21,\"length\":0,\"targetOffset\":100,\"labelId\":-1,\"parentLabelId\":-1}",
                 seek.toJson().c_str());
}

TEST(MonitoredPersistenceElementTest, given_aFullRingBuffer_when_accepting_then_dropsTheNewestEvents)
{
    // 1. Arrange
    RingBufferPersistenceEventSink sink(2);
    FilePersistenceElement *bytes = FilePersistenceElement::ofBytes(SAMPLE, 20);
    MonitoredPersistenceElement in(bytes, &sink);
    PersistenceEvent event;
    int value = 0;

    // Action
    in.readInt8(&value);
    in.readInt8(&value);
    in.readInt8(&value);

    // Assert
    EXPECT_EQ(1L, sink.getDroppedCount());
    EXPECT_TRUE(sink.poll(&event));
    EXPECT_EQ(0L, event.getOffset());
    in.readInt8(&value);
    EXPECT_TRUE(sink.poll(&event));
    EXPECT_EQ(1L, event.getOffset());
    EXPECT_TRUE(sink.poll(&event));
    EXPECT_EQ(3L, event.getOffset());
    EXPECT_FALSE(sink.poll(&event));
    delete bytes;
}

VITRAL_TEST_MAIN()
