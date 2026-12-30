#include <functional>
#include <string>
#include <thread>
#include <vector>

#include <gtest/gtest.h>

#include "java/io/ByteArrayOutputStream.h"
#include "vsdk/toolkit/io/ConcurrentPersistenceEventQueue.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/MonitoredPersistenceElement.h"

// Port of java/base/src/test/vsdk/toolkit/io/MonitoredPersistenceElementTest.java.
// C++ captures no call sites and has no socket reporter: those tests are
// replaced by the one of ConcurrentPersistenceEventQueue.

/// 20 bytes: int32 LE, uint16 BE, float32 LE, "ab" in 4, 2 skipped, "xy\0", 7
static const unsigned char SAMPLE[] = {4, 3, 2, 1, 0x12, 0x34, 0, 0, 0xc0, 0x3f,
                                       'a', 'b', 0, 0, 0xee, 0xee, 'x', 'y', 0, 7};

class EventList : public PersistenceEventSink {
  public:
    std::vector<PersistenceEvent> events;

    virtual void accept(const PersistenceEvent &event) { events.push_back(event); }
};

static std::string
describe(const PersistenceEvent &e)
{
    std::string text = std::to_string(e.getSequence()) + " " + PersistenceEvent::operationName(e.getOperation()) + " " +
                       PersistenceEvent::dataTypeName(e.getDataType()) + " " +
                       PersistenceEvent::byteOrderName(e.getByteOrder()) + " " + std::to_string(e.getOffset()) + "+" +
                       std::to_string(e.getLength());
    if ( e.getOperation() == PERSISTENCE_OP_SEEK ) {
        text += "->" + std::to_string(e.getTargetOffset());
    }
    if ( e.hasValue() ) {
        text += std::string(" value=") + e.getValue().c_str();
    }
    text += " label=" + std::to_string(e.getLabelId()) + "/" + std::to_string(e.getParentLabelId());
    if ( e.getOperation() == PERSISTENCE_OP_LABEL_START || e.getOperation() == PERSISTENCE_OP_LABEL_END ) {
        text += std::string(" ") + e.getLabelType().c_str() + ":" + e.getLabelName().c_str();
    }
    if ( e.hasError() ) {
        text += e.getOperation() == PERSISTENCE_OP_ERROR ? std::string(" error") :
                                                             std::string(" error=") + e.getError().c_str();
    }
    return text;
}

static std::vector<std::string>
describeAll(const EventList &list)
{
    std::vector<std::string> texts;
    for ( size_t i = 0; i < list.events.size(); i++ ) {
        texts.push_back(describe(list.events[i]));
    }
    return texts;
}

TEST(MonitoredPersistenceElementTest, given_aReadSequenceWithLabels_when_monitored_then_reportsEachOperation)
{
    // 1. Arrange
    EventList list;
    FilePersistenceElement *bytes = FilePersistenceElement::ofBytes(SAMPLE, 20);
    MonitoredPersistenceElement in(bytes, &list);
    int intValue = 0;
    float floatValue = 0;
    java::String text;

    // Action
    PersistenceLabel *header = in.startLabel("Header", "header");
    EXPECT_EQ(PERSISTENCE_OK, in.readInt32LE(&intValue));
    EXPECT_EQ(0x01020304, intValue);
    in.startLabel("vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd", "position");
    EXPECT_EQ(PERSISTENCE_OK, in.readUInt16BE(&intValue));
    EXPECT_EQ(0x1234, intValue);
    in.endLabel(header);
    in.endLabel(&PersistenceLabel::NONE);
    EXPECT_EQ(PERSISTENCE_OK, in.readFloat32LE(&floatValue));
    EXPECT_FLOAT_EQ(1.5f, floatValue);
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
    std::vector<std::string> expected = {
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
    EXPECT_EQ(expected, describeAll(list));
    EXPECT_STREQ("PERSISTENCE_END_OF_STREAM", list.events[13].getError().c_str());
    delete bytes;
}

TEST(MonitoredPersistenceElementTest, given_writes_when_monitored_then_reportsTheirWidths)
{
    // 1. Arrange
    EventList list;
    java::ByteArrayOutputStream bytes;
    FilePersistenceElement file(&bytes);
    MonitoredPersistenceElement out(&file, &list);
    const unsigned char data[] = {1, 2, 3};
    out.setValueCapture(false);

    // Action
    EXPECT_EQ(PERSISTENCE_OK, out.writeInt64BE(-1));
    EXPECT_EQ(PERSISTENCE_OK, out.writeUtf8Line("\xc3\xb1" "and\xc3\xba"));
    EXPECT_EQ(PERSISTENCE_OK, out.writeBytes(data, 1, 2));
    EXPECT_EQ(PERSISTENCE_OK, out.close());

    // Assert
    std::vector<std::string> expected = {
        "0 WRITE INT64 BIG_ENDIAN 0+8 label=-1/-1",
        "1 WRITE UTF8_LINE NOT_APPLICABLE 8+8 label=-1/-1",
        "2 WRITE BYTES NOT_APPLICABLE 16+2 label=-1/-1",
        "3 CLOSE NONE NOT_APPLICABLE 18+0 label=-1/-1"};
    EXPECT_EQ(expected, describeAll(list));
    EXPECT_EQ(18, bytes.size());
}

TEST(MonitoredPersistenceElementTest, given_stackedMonitors_when_queryingPositions_then_forwardLabelsAndReportTheQueries)
{
    // 1. Arrange
    EventList innerList;
    EventList outerList;
    FilePersistenceElement *bytes = FilePersistenceElement::ofBytes(SAMPLE, 20);
    MonitoredPersistenceElement inner(bytes, &innerList);
    MonitoredPersistenceElement outer(&inner, &outerList);
    int value = 0;
    long position = 0;
    outer.setPositionQueryCapture(true);

    // Action
    PersistenceLabel *label = outer.startLabel("Header", "header");
    outer.readInt32LE(&value);
    label->close();
    outer.position(&position);

    // Assert
    EXPECT_EQ(4, position);
    ASSERT_EQ(3u, innerList.events.size());
    EXPECT_EQ(PERSISTENCE_OP_LABEL_START, innerList.events[0].getOperation());
    EXPECT_EQ(PERSISTENCE_OP_READ, innerList.events[1].getOperation());
    EXPECT_EQ(PERSISTENCE_OP_LABEL_END, innerList.events[2].getOperation());
    ASSERT_EQ(4u, outerList.events.size());
    EXPECT_EQ(PERSISTENCE_OP_SEEK, outerList.events[3].getOperation());
    delete bytes;
}

TEST(MonitoredPersistenceElementTest, given_events_when_writtenAsJson_then_followTheWireFormat)
{
    // 1. Arrange
    PersistenceEvent read;
    read.setSequence(3);
    read.setOperation(PERSISTENCE_OP_READ);
    read.setDataType(PERSISTENCE_ASCII_STRING);
    read.setOffset(16);
    read.setLength(5);
    read.setValuePresent(true);
    read.setValue("a\"b\n");
    read.setParentLabelId(2);
    PersistenceEvent seek;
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

TEST(MonitoredPersistenceElementTest, given_aProducerThread_when_drainingTheQueue_then_getsEveryEventInOrder)
{
    // 1. Arrange
    ConcurrentPersistenceEventQueue queue;
    FilePersistenceElement *bytes = FilePersistenceElement::ofBytes(SAMPLE, 20);
    java::String lines;
    int drained = 0;

    // Action
    std::thread producer([&queue, bytes]() {
        MonitoredPersistenceElement in(bytes, &queue);
        int value = 0;
        for ( int i = 0; i < 20; i++ ) {
            in.readUInt8(&value);
        }
    });
    while ( drained < 20 ) {
        drained += queue.drainAsNdjson(&lines);
    }
    producer.join();

    // Assert
    EXPECT_TRUE(queue.isEmpty());
    EXPECT_EQ(0, lines.indexOf("{\"sequence\":0,\"operation\":\"READ\",\"dataType\":\"UINT8\""));
    EXPECT_EQ(lines.length() - 1, lines.lastIndexOf('\n'));
    EXPECT_NE(-1, lines.indexOf("\"offset\":19,\"length\":1,\"value\":\"7\""));
    delete bytes;
}

/// The writes of every type, with its value, after which the data have 70 bytes
static void
writeEveryType(PersistenceElement *out)
{
    const unsigned char data[] = {1, 2, 3};
    EXPECT_EQ(PERSISTENCE_OK, out->writeInt8(-5));
    EXPECT_EQ(PERSISTENCE_OK, out->writeInt16LE(-300));
    EXPECT_EQ(PERSISTENCE_OK, out->writeInt16BE(258));
    EXPECT_EQ(PERSISTENCE_OK, out->writeInt32LE(-70000));
    EXPECT_EQ(PERSISTENCE_OK, out->writeInt32BE(16909060));
    EXPECT_EQ(PERSISTENCE_OK, out->writeInt64LE(-5000000000LL));
    EXPECT_EQ(PERSISTENCE_OK, out->writeInt64BE(1234567890123LL));
    EXPECT_EQ(PERSISTENCE_OK, out->writeFloat32LE(1.5F));
    EXPECT_EQ(PERSISTENCE_OK, out->writeFloat32BE(-0.25F));
    EXPECT_EQ(PERSISTENCE_OK, out->writeFloat64LE(2.5));
    EXPECT_EQ(PERSISTENCE_OK, out->writeFloat64BE(-1024.125));
    EXPECT_EQ(PERSISTENCE_OK, out->writeBoolean(true));
    EXPECT_EQ(PERSISTENCE_OK, out->writeBoolean(false));
    EXPECT_EQ(PERSISTENCE_OK, out->writeAsciiString("ab"));
    EXPECT_EQ(PERSISTENCE_OK, out->writeUtf8String("cd"));
    EXPECT_EQ(PERSISTENCE_OK, out->writeAsciiLine("ef"));
    EXPECT_EQ(PERSISTENCE_OK, out->writeUtf8Line("gh"));
    EXPECT_EQ(PERSISTENCE_OK, out->writeBytes(data, 0, 3));
    EXPECT_EQ(PERSISTENCE_OK, out->flush());
}

static std::vector<std::string>
eventsOfEveryType(const std::string &operation)
{
    const char *texts[] = {
        "INT8 NOT_APPLICABLE 0+1 value=-5",
        "INT16 LITTLE_ENDIAN 1+2 value=-300",
        "INT16 BIG_ENDIAN 3+2 value=258",
        "INT32 LITTLE_ENDIAN 5+4 value=-70000",
        "INT32 BIG_ENDIAN 9+4 value=16909060",
        "INT64 LITTLE_ENDIAN 13+8 value=-5000000000",
        "INT64 BIG_ENDIAN 21+8 value=1234567890123",
        "FLOAT32 LITTLE_ENDIAN 29+4 value=1.5",
        "FLOAT32 BIG_ENDIAN 33+4 value=-0.25",
        "FLOAT64 LITTLE_ENDIAN 37+8 value=2.5",
        "FLOAT64 BIG_ENDIAN 45+8 value=-1024.125",
        "BOOLEAN NOT_APPLICABLE 53+1 value=true",
        "BOOLEAN NOT_APPLICABLE 54+1 value=false",
        "ASCII_STRING NOT_APPLICABLE 55+3 value=ab",
        "UTF8_STRING NOT_APPLICABLE 58+3 value=cd",
        "ASCII_LINE NOT_APPLICABLE 61+3 value=ef",
        "UTF8_LINE NOT_APPLICABLE 64+3 value=gh",
        "BYTES NOT_APPLICABLE 67+3 value="};
    std::vector<std::string> events;
    for ( size_t i = 0; i < sizeof(texts) / sizeof(texts[0]); i++ ) {
        events.push_back(std::to_string(i) + " " + operation + " " + texts[i] + " label=-1/-1");
    }
    return events;
}

TEST(MonitoredPersistenceElementTest, given_valuesOfEveryType_when_writingAndReadingThem_then_reportsTheirTypesWidthsAndValues)
{
    // 1. Arrange
    EventList writes;
    EventList reads;
    java::ByteArrayOutputStream bytes;
    FilePersistenceElement file(&bytes);
    MonitoredPersistenceElement out(&file, &writes);
    int number = 0;
    long long number64 = 0;
    float real32 = 0;
    double real64 = 0;
    bool flag = false;
    java::String text;
    unsigned char data[3] = {0, 0, 0};

    // Action
    writeEveryType(&out);
    FilePersistenceElement *source = FilePersistenceElement::ofBytes(bytes.toByteArray(), bytes.size());
    MonitoredPersistenceElement in(source, &reads);

    // Assert
    EXPECT_EQ(PERSISTENCE_OK, in.readInt8(&number));
    EXPECT_EQ(-5, number);
    EXPECT_EQ(PERSISTENCE_OK, in.readInt16LE(&number));
    EXPECT_EQ(-300, number);
    EXPECT_EQ(PERSISTENCE_OK, in.readInt16BE(&number));
    EXPECT_EQ(258, number);
    EXPECT_EQ(PERSISTENCE_OK, in.readInt32LE(&number));
    EXPECT_EQ(-70000, number);
    EXPECT_EQ(PERSISTENCE_OK, in.readInt32BE(&number));
    EXPECT_EQ(16909060, number);
    EXPECT_EQ(PERSISTENCE_OK, in.readInt64LE(&number64));
    EXPECT_EQ(-5000000000LL, number64);
    EXPECT_EQ(PERSISTENCE_OK, in.readInt64BE(&number64));
    EXPECT_EQ(1234567890123LL, number64);
    EXPECT_EQ(PERSISTENCE_OK, in.readFloat32LE(&real32));
    EXPECT_EQ(1.5F, real32);
    EXPECT_EQ(PERSISTENCE_OK, in.readFloat32BE(&real32));
    EXPECT_EQ(-0.25F, real32);
    EXPECT_EQ(PERSISTENCE_OK, in.readFloat64LE(&real64));
    EXPECT_EQ(2.5, real64);
    EXPECT_EQ(PERSISTENCE_OK, in.readFloat64BE(&real64));
    EXPECT_EQ(-1024.125, real64);
    EXPECT_EQ(PERSISTENCE_OK, in.readBoolean(&flag));
    EXPECT_TRUE(flag);
    EXPECT_EQ(PERSISTENCE_OK, in.readBoolean(&flag));
    EXPECT_FALSE(flag);
    EXPECT_EQ(PERSISTENCE_OK, in.readAsciiString(&text));
    EXPECT_STREQ("ab", text.c_str());
    EXPECT_EQ(PERSISTENCE_OK, in.readUtf8String(&text));
    EXPECT_STREQ("cd", text.c_str());
    EXPECT_EQ(PERSISTENCE_OK, in.readAsciiLine(&text));
    EXPECT_STREQ("ef", text.c_str());
    EXPECT_EQ(PERSISTENCE_OK, in.readUtf8Line(&text));
    EXPECT_STREQ("gh", text.c_str());
    EXPECT_EQ(PERSISTENCE_OK, in.readBytes(data, 0, 3));
    EXPECT_EQ(3, data[2]);
    EXPECT_EQ(eventsOfEveryType("WRITE"), describeAll(writes));
    EXPECT_EQ(eventsOfEveryType("READ"), describeAll(reads));
    delete source;
}

TEST(MonitoredPersistenceElementTest, given_unsignedNumbersAndTokens_when_readingThem_then_reportsTheirValues)
{
    // 1. Arrange
    const unsigned char data[] = {0xff, 0xff, 0xff, 0xff, 0x80, 0, 0, 1, 'x', 'y', ';', 'z', ','};
    const unsigned char separators[] = {',', ';'};
    EventList list;
    FilePersistenceElement *bytes = FilePersistenceElement::ofBytes(data, 13);
    MonitoredPersistenceElement in(bytes, &list);
    unsigned int little = 0;
    unsigned int big = 0;
    java::String first;
    java::String second;

    // Action
    in.readUInt32LE(&little);
    in.readUInt32BE(&big);
    in.readAsciiToken(separators, 2, &first);
    in.readAsciiToken(separators, 2, &second);

    // Assert
    EXPECT_EQ(4294967295U, little);
    EXPECT_EQ(2147483649U, big);
    EXPECT_STREQ("xy", first.c_str());
    EXPECT_STREQ("z", second.c_str());
    std::vector<std::string> expected = {
        "0 READ UINT32 LITTLE_ENDIAN 0+4 value=4294967295 label=-1/-1",
        "1 READ UINT32 BIG_ENDIAN 4+4 value=2147483649 label=-1/-1",
        "2 READ ASCII_TOKEN NOT_APPLICABLE 8+3 value=xy label=-1/-1",
        "3 READ ASCII_TOKEN NOT_APPLICABLE 11+2 value=z label=-1/-1"};
    EXPECT_EQ(expected, describeAll(list));
    delete bytes;
}

TEST(MonitoredPersistenceElementTest, given_dataAtTheirEnd_when_readingEveryType_then_reportsEachErrorAndGivesItBack)
{
    // 1. Arrange
    const unsigned char nothing[1] = {0};
    EventList list;
    FilePersistenceElement *bytes = FilePersistenceElement::ofBytes(nothing, 0);
    MonitoredPersistenceElement in(bytes, &list);
    int number = 0;
    unsigned int unsignedNumber = 0;
    long long number64 = 0;
    float real32 = 0;
    double real64 = 0;
    bool flag = false;
    unsigned char data[1] = {0};
    java::String text;
    struct Read {
        const char *type;
        std::function<int()> run;
    };
    const Read reads[] = {
        {"INT8 NOT_APPLICABLE", [&]() { return in.readInt8(&number); }},
        {"UINT8 NOT_APPLICABLE", [&]() { return in.readUInt8(&number); }},
        {"INT16 LITTLE_ENDIAN", [&]() { return in.readInt16LE(&number); }},
        {"INT16 BIG_ENDIAN", [&]() { return in.readInt16BE(&number); }},
        {"UINT16 LITTLE_ENDIAN", [&]() { return in.readUInt16LE(&number); }},
        {"UINT16 BIG_ENDIAN", [&]() { return in.readUInt16BE(&number); }},
        {"INT32 LITTLE_ENDIAN", [&]() { return in.readInt32LE(&number); }},
        {"INT32 BIG_ENDIAN", [&]() { return in.readInt32BE(&number); }},
        {"UINT32 LITTLE_ENDIAN", [&]() { return in.readUInt32LE(&unsignedNumber); }},
        {"UINT32 BIG_ENDIAN", [&]() { return in.readUInt32BE(&unsignedNumber); }},
        {"INT64 LITTLE_ENDIAN", [&]() { return in.readInt64LE(&number64); }},
        {"INT64 BIG_ENDIAN", [&]() { return in.readInt64BE(&number64); }},
        {"FLOAT32 LITTLE_ENDIAN", [&]() { return in.readFloat32LE(&real32); }},
        {"FLOAT32 BIG_ENDIAN", [&]() { return in.readFloat32BE(&real32); }},
        {"FLOAT64 LITTLE_ENDIAN", [&]() { return in.readFloat64LE(&real64); }},
        {"FLOAT64 BIG_ENDIAN", [&]() { return in.readFloat64BE(&real64); }},
        {"BOOLEAN NOT_APPLICABLE", [&]() { return in.readBoolean(&flag); }},
        {"BYTES NOT_APPLICABLE", [&]() { return in.readBytes(data, 0, 1); }},
        {"FIXED_ASCII_STRING NOT_APPLICABLE", [&]() { return in.readFixedSizeAsciiString(1, &text); }},
        {"ASCII_STRING NOT_APPLICABLE", [&]() { return in.readAsciiString(&text); }},
        {"UTF8_STRING NOT_APPLICABLE", [&]() { return in.readUtf8String(&text); }},
        {"ASCII_LINE NOT_APPLICABLE", [&]() { return in.readAsciiLine(&text); }},
        {"UTF8_LINE NOT_APPLICABLE", [&]() { return in.readUtf8Line(&text); }},
        {"NONE NOT_APPLICABLE", [&]() { return in.skip(1); }},
        {"NONE NOT_APPLICABLE", [&]() { return in.seek(1); }}};
    std::vector<std::string> expected;

    // Action / Assert
    for ( const Read &read : reads ) {
        expected.push_back(std::to_string(expected.size()) + " ERROR " + read.type + " 0+0 label=-1/-1 error");
        EXPECT_EQ(PERSISTENCE_END_OF_STREAM, read.run()) << read.type;
    }
    EXPECT_EQ(expected, describeAll(list));
    EXPECT_STREQ("PERSISTENCE_END_OF_STREAM", list.events[0].getError().c_str());
    delete bytes;
}

TEST(MonitoredPersistenceElementTest, given_anElementForReading_when_writingEveryType_then_reportsEachErrorAndGivesItBack)
{
    // 1. Arrange
    EventList list;
    FilePersistenceElement *bytes = FilePersistenceElement::ofBytes(SAMPLE, 20);
    MonitoredPersistenceElement out(bytes, &list);
    struct Write {
        const char *type;
        std::function<int()> run;
    };
    const Write writes[] = {
        {"INT8 NOT_APPLICABLE", [&]() { return out.writeInt8(1); }},
        {"INT16 LITTLE_ENDIAN", [&]() { return out.writeInt16LE(1); }},
        {"INT16 BIG_ENDIAN", [&]() { return out.writeInt16BE(1); }},
        {"INT32 LITTLE_ENDIAN", [&]() { return out.writeInt32LE(1); }},
        {"INT32 BIG_ENDIAN", [&]() { return out.writeInt32BE(1); }},
        {"INT64 LITTLE_ENDIAN", [&]() { return out.writeInt64LE(1); }},
        {"INT64 BIG_ENDIAN", [&]() { return out.writeInt64BE(1); }},
        {"FLOAT32 LITTLE_ENDIAN", [&]() { return out.writeFloat32LE(1); }},
        {"FLOAT32 BIG_ENDIAN", [&]() { return out.writeFloat32BE(1); }},
        {"FLOAT64 LITTLE_ENDIAN", [&]() { return out.writeFloat64LE(1); }},
        {"FLOAT64 BIG_ENDIAN", [&]() { return out.writeFloat64BE(1); }},
        {"BOOLEAN NOT_APPLICABLE", [&]() { return out.writeBoolean(true); }},
        {"BYTES NOT_APPLICABLE", [&]() { return out.writeBytes(SAMPLE, 0, 1); }},
        {"ASCII_STRING NOT_APPLICABLE", [&]() { return out.writeAsciiString("a"); }},
        {"UTF8_STRING NOT_APPLICABLE", [&]() { return out.writeUtf8String("a"); }},
        {"ASCII_LINE NOT_APPLICABLE", [&]() { return out.writeAsciiLine("a"); }},
        {"UTF8_LINE NOT_APPLICABLE", [&]() { return out.writeUtf8Line("a"); }}};
    std::vector<std::string> expected;

    // Action / Assert
    for ( const Write &write : writes ) {
        expected.push_back(std::to_string(expected.size()) + " ERROR " + write.type + " 0+0 label=-1/-1 error");
        EXPECT_EQ(PERSISTENCE_IO_ERROR, write.run()) << write.type;
    }
    EXPECT_EQ(expected, describeAll(list));
    EXPECT_STREQ("PERSISTENCE_IO_ERROR", list.events[0].getError().c_str());
    delete bytes;
}

TEST(MonitoredPersistenceElementTest, given_seeksThatFail_when_monitored_then_nameTheirStatus)
{
    // 1. Arrange
    EventList list;
    java::ByteArrayOutputStream bytes;
    FilePersistenceElement file(&bytes);
    MonitoredPersistenceElement out(&file, &list);
    long size = 0;

    // Action
    const int withoutPositions = out.seek(0);
    const int negative = out.seek(-1);
    const int withoutPlace = out.position(nullptr);
    const int lengthStatus = out.length(&size);

    // Assert
    EXPECT_EQ(PERSISTENCE_NOT_SEEKABLE, withoutPositions);
    EXPECT_EQ(PERSISTENCE_INVALID_ARGUMENT, negative);
    EXPECT_EQ(PERSISTENCE_INVALID_ARGUMENT, withoutPlace);
    EXPECT_EQ(PERSISTENCE_OK, lengthStatus);
    EXPECT_EQ(-1, size);
    EXPECT_FALSE(out.isSeekable());
    EXPECT_EQ(&file, out.getInner());
    ASSERT_EQ(2u, list.events.size());
    EXPECT_STREQ("PERSISTENCE_NOT_SEEKABLE", list.events[0].getError().c_str());
    EXPECT_STREQ("PERSISTENCE_INVALID_ARGUMENT", list.events[1].getError().c_str());
}

TEST(MonitoredPersistenceElementTest, given_aLongText_when_monitored_then_reportsItsFirstCharacters)
{
    // 1. Arrange
    const std::string text = std::string(60, 'a') + "bcdefgh";
    EventList list;
    java::ByteArrayOutputStream bytes;
    FilePersistenceElement file(&bytes);
    MonitoredPersistenceElement out(&file, &list);

    // Action
    out.writeAsciiString(text.c_str());

    // Assert
    ASSERT_EQ(1u, list.events.size());
    EXPECT_EQ(68, list.events[0].getLength());
    EXPECT_EQ(std::string(60, 'a') + "bcde", list.events[0].getValue().c_str());
    EXPECT_EQ(68, bytes.size());
}

TEST(MonitoredPersistenceElementTest, given_openLabels_when_destroyingTheMonitor_then_reportsNothingMore)
{
    // 1. Arrange
    EventList list;
    FilePersistenceElement *bytes = FilePersistenceElement::ofBytes(SAMPLE, 20);
    MonitoredPersistenceElement *in = new MonitoredPersistenceElement(bytes, &list);
    in->startLabel("Header", "header");
    in->startLabel("Body", "body");

    // Action
    delete in;

    // Assert
    EXPECT_EQ(2u, list.events.size());
    delete bytes;
}

TEST(MonitoredPersistenceElementTest, given_controlCharactersAndLabels_when_writtenAsJson_then_areEscaped)
{
    // 1. Arrange
    PersistenceEvent label;
    label.setSequence(5);
    label.setOperation(PERSISTENCE_OP_LABEL_END);
    label.setOffset(1);
    label.setLength(2);
    label.setLabelId(7);
    label.setLabelType("a\\b");
    label.setLabelName("\r\t\x01");
    label.setErrorPresent(true);
    label.setError("implicitly closed");

    // Action
    const java::String json = label.toJson();

    // Assert
    EXPECT_STREQ("{\"sequence\":5,\"operation\":\"LABEL_END\",\"dataType\":\"NONE\","
                 "\"byteOrder\":\"NOT_APPLICABLE\",\"offset\":1,\"length\":2,\"labelId\":7,\"parentLabelId\":-1,"
                 "\"labelType\":\"a\\\\b\",\"labelName\":\"\\r\\t\\u0001\",\"error\":\"implicitly closed\"}",
                 json.c_str());
}

TEST(MonitoredPersistenceElementTest, given_aQueue_when_polling_then_givesTheOldestEventUntilItIsEmpty)
{
    // 1. Arrange
    ConcurrentPersistenceEventQueue queue;
    FilePersistenceElement *bytes = FilePersistenceElement::ofBytes(SAMPLE, 20);
    MonitoredPersistenceElement in(bytes, &queue);
    int value = 0;
    in.readUInt8(&value);
    in.readUInt8(&value);
    PersistenceEvent event;

    // Action
    const bool first = queue.poll(&event);
    const long firstOffset = event.getOffset();
    const bool second = queue.poll(&event);
    const long secondOffset = event.getOffset();
    const bool third = queue.poll(&event);

    // Assert
    EXPECT_TRUE(first);
    EXPECT_EQ(0, firstOffset);
    EXPECT_TRUE(second);
    EXPECT_EQ(1, secondOffset);
    EXPECT_FALSE(third);
    delete bytes;
}
