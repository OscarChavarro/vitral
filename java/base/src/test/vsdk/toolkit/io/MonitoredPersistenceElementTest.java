package vsdk.toolkit.io;

import java.io.BufferedReader;
import java.io.ByteArrayOutputStream;
import java.io.EOFException;
import java.io.IOException;
import java.io.InputStreamReader;
import java.net.InetAddress;
import java.net.ServerSocket;
import java.net.Socket;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.concurrent.CompletableFuture;
import java.util.concurrent.TimeUnit;

import org.assertj.core.api.ThrowableAssert.ThrowingCallable;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

/**
The events of `MonitoredPersistenceElement`, and their transport through
`QueuePersistenceEventSink` and `SocketPersistenceEventReporter`.
*/
class MonitoredPersistenceElementTest
{
    /** 20 bytes: int32 LE, uint16 BE, float32 LE, "ab" in 4, 2 skipped, "xy\0", 7. */
    private static final byte[] SAMPLE = {
        4, 3, 2, 1, 0x12, 0x34, 0, 0, (byte)0xc0, 0x3f, 'a', 'b', 0, 0,
        (byte)0xee, (byte)0xee, 'x', 'y', 0, 7};

    private static String describe(PersistenceEvent e)
    {
        StringBuilder text = new StringBuilder()
            .append(e.sequence()).append(' ').append(e.operation())
            .append(' ').append(e.dataType()).append(' ')
            .append(e.byteOrder()).append(' ').append(e.offset())
            .append('+').append(e.length());
        if ( e.operation() == PersistenceOperation.SEEK ) {
            text.append("->").append(e.targetOffset());
        }
        if ( e.value() != null ) {
            text.append(" value=").append(e.value());
        }
        text.append(" label=").append(e.labelId()).append('/')
            .append(e.parentLabelId());
        if ( e.labelName() != null ) {
            text.append(' ').append(e.labelType()).append(':')
                .append(e.labelName());
        }
        if ( e.error() != null ) {
            text.append(e.operation() == PersistenceOperation.ERROR ?
                " error" : " error=" + e.error());
        }
        return text.toString();
    }

    @Test
    void given_aReadSequenceWithLabels_when_monitored_then_reportsEachOperation()
        throws Exception
    {
        // 1. Arrange
        List<PersistenceEvent> events = new ArrayList<>();
        MonitoredPersistenceElement in = new MonitoredPersistenceElement(
            FilePersistenceElement.ofBytes(SAMPLE), events::add);

        // Action
        PersistenceLabel header = in.startLabel("Header", "header");
        assertThat(in.readInt32LE()).isEqualTo(0x01020304);
        in.startLabel(Vector3Dd.class, "position");
        assertThat(in.readUInt16BE()).isEqualTo(0x1234);
        in.endLabel(header);
        in.endLabel(PersistenceLabel.NONE);
        assertThat(in.readFloat32LE()).isEqualTo(1.5f);
        assertThat(in.readFixedSizeAsciiString(4)).isEqualTo("ab");
        in.skip(2);
        assertThat(in.readAsciiString()).isEqualTo("xy");
        in.seek(0);
        in.seek(19);
        assertThat(in.readUInt8()).isEqualTo(7);
        assertThatThrownBy(in::readUInt8)
            .isInstanceOf(java.io.EOFException.class);
        in.startLabel("Trailer", "trailer");
        in.close();

        // Assert
        assertThat(events).extracting(MonitoredPersistenceElementTest::describe)
            .containsExactly(
                "0 LABEL_START NONE NOT_APPLICABLE 0+0 label=0/-1 Header:header",
                "1 READ INT32 LITTLE_ENDIAN 0+4 value=16909060 label=-1/0",
                "2 LABEL_START NONE NOT_APPLICABLE 4+0 label=1/0 " +
                    "vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd:position",
                "3 READ UINT16 BIG_ENDIAN 4+2 value=4660 label=-1/1",
                "4 LABEL_END NONE NOT_APPLICABLE 4+2 label=1/0 " +
                    "vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd:position " +
                    "error=implicitly closed",
                "5 LABEL_END NONE NOT_APPLICABLE 0+6 label=0/-1 Header:header",
                "6 READ FLOAT32 LITTLE_ENDIAN 6+4 value=1.5 label=-1/-1",
                "7 READ FIXED_ASCII_STRING NOT_APPLICABLE 10+4 value=ab " +
                    "label=-1/-1",
                "8 SKIP NONE NOT_APPLICABLE 14+2 label=-1/-1",
                "9 READ ASCII_STRING NOT_APPLICABLE 16+3 value=xy label=-1/-1",
                "10 SEEK NONE NOT_APPLICABLE 19+0->0 label=-1/-1",
                "11 SEEK NONE NOT_APPLICABLE 0+0->19 label=-1/-1",
                "12 READ UINT8 NOT_APPLICABLE 19+1 value=7 label=-1/-1",
                "13 ERROR UINT8 NOT_APPLICABLE 20+0 label=-1/-1 error",
                "14 LABEL_START NONE NOT_APPLICABLE 20+0 label=2/-1 " +
                    "Trailer:trailer",
                "15 LABEL_END NONE NOT_APPLICABLE 20+0 label=2/-1 " +
                    "Trailer:trailer error=implicitly closed",
                "16 CLOSE NONE NOT_APPLICABLE 20+0 label=-1/-1");
    }

    @Test
    void given_writes_when_monitored_then_reportsTheirWidths() throws Exception
    {
        // 1. Arrange
        List<PersistenceEvent> events = new ArrayList<>();
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        MonitoredPersistenceElement out = new MonitoredPersistenceElement(
            new FilePersistenceElement(bytes), events::add);
        out.setValueCapture(false);

        // Action
        out.writeInt64BE(-1);
        out.writeUtf8Line("ñandú");
        out.writeBytes(new byte[] {1, 2, 3}, 1, 2);
        out.close();

        // Assert
        assertThat(events).extracting(MonitoredPersistenceElementTest::describe)
            .containsExactly(
                "0 WRITE INT64 BIG_ENDIAN 0+8 label=-1/-1",
                "1 WRITE UTF8_LINE NOT_APPLICABLE 8+8 label=-1/-1",
                "2 WRITE BYTES NOT_APPLICABLE 16+2 label=-1/-1",
                "3 CLOSE NONE NOT_APPLICABLE 18+0 label=-1/-1");
        assertThat(bytes.size()).isEqualTo(18);
    }

    @Test
    void given_stackedMonitors_when_capturingCallSites_then_forwardLabelsAndNameTheCaller()
        throws Exception
    {
        // 1. Arrange
        List<PersistenceEvent> innerEvents = new ArrayList<>();
        List<PersistenceEvent> outerEvents = new ArrayList<>();
        MonitoredPersistenceElement inner = new MonitoredPersistenceElement(
            FilePersistenceElement.ofBytes(SAMPLE), innerEvents::add);
        MonitoredPersistenceElement outer = new MonitoredPersistenceElement(
            inner, outerEvents::add);
        outer.setCallSiteCapture(true);
        outer.setPositionQueryCapture(true);

        // Action
        try ( PersistenceLabel label = outer.startLabel("Header", "header") ) {
            outer.readInt32LE();
        }
        long position = outer.position();

        // Assert
        assertThat(position).isEqualTo(4);
        assertThat(innerEvents).extracting(PersistenceEvent::operation)
            .containsExactly(PersistenceOperation.LABEL_START,
                PersistenceOperation.READ, PersistenceOperation.LABEL_END);
        assertThat(outerEvents).hasSize(4);
        assertThat(outerEvents.get(3).operation())
            .isEqualTo(PersistenceOperation.SEEK);
        PersistenceCallSite site = outerEvents.get(1).callSite();
        assertThat(site.className())
            .isEqualTo(MonitoredPersistenceElementTest.class.getName());
        assertThat(site.method()).startsWith(
            "given_stackedMonitors_when_capturingCallSites");
        assertThat(site.file())
            .isEqualTo("MonitoredPersistenceElementTest.java");
        assertThat(outerEvents.get(0).callSite().className())
            .isEqualTo(MonitoredPersistenceElementTest.class.getName());
        assertThat(innerEvents.get(1).callSite()).isNull();
    }

    @Test
    void given_events_when_writtenAsJson_then_followTheWireFormat()
    {
        // 1. Arrange
        PersistenceEvent read = new PersistenceEvent(3,
            PersistenceOperation.READ, PersistenceDataType.ASCII_STRING,
            PersistenceByteOrder.NOT_APPLICABLE, 16, 5, -1, "a\"b\n", -1, 2,
            null, null, new PersistenceCallSite("p.Reader", "read", null, 7),
            null);
        PersistenceEvent seek = new PersistenceEvent(4,
            PersistenceOperation.SEEK, PersistenceDataType.NONE,
            PersistenceByteOrder.NOT_APPLICABLE, 21, 0, 100, null, -1, -1,
            null, null, null, null);

        // Action / Assert
        assertThat(read.toJson()).isEqualTo("{\"sequence\":3," +
            "\"operation\":\"READ\",\"dataType\":\"ASCII_STRING\"," +
            "\"byteOrder\":\"NOT_APPLICABLE\",\"offset\":16,\"length\":5," +
            "\"value\":\"a\\\"b\\n\",\"labelId\":-1,\"parentLabelId\":2," +
            "\"callSite\":{\"className\":\"p.Reader\",\"method\":\"read\"," +
            "\"file\":null,\"line\":7}}");
        assertThat(seek.toJson()).isEqualTo("{\"sequence\":4," +
            "\"operation\":\"SEEK\",\"dataType\":\"NONE\"," +
            "\"byteOrder\":\"NOT_APPLICABLE\",\"offset\":21,\"length\":0," +
            "\"targetOffset\":100,\"labelId\":-1,\"parentLabelId\":-1}");
    }

    @Test
    void given_aBoundedQueue_when_full_then_dropsTheNewestEvents()
        throws Exception
    {
        // 1. Arrange
        QueuePersistenceEventSink queue = new QueuePersistenceEventSink(2,
            QueuePersistenceEventSink.Policy.DROP_NEWEST);
        MonitoredPersistenceElement in = new MonitoredPersistenceElement(
            FilePersistenceElement.ofBytes(SAMPLE), queue);

        // Action
        in.readInt8();
        in.readInt8();
        in.readInt8();

        // Assert
        assertThat(queue.getDroppedCount()).isEqualTo(1);
        assertThat(queue.poll().offset()).isEqualTo(0);
        assertThat(queue.poll(10, TimeUnit.MILLISECONDS).offset())
            .isEqualTo(1);
        assertThat(queue.poll(10, TimeUnit.MILLISECONDS)).isNull();
        assertThatThrownBy(() -> new QueuePersistenceEventSink(
            new java.util.concurrent.ConcurrentLinkedQueue<>(),
            QueuePersistenceEventSink.Policy.BLOCK))
            .isInstanceOf(IllegalArgumentException.class);
    }

    @Test
    void given_aReporterOnASocket_when_closed_then_theOtherEndReadsEveryEvent()
        throws Exception
    {
        // 1. Arrange
        QueuePersistenceEventSink queue = new QueuePersistenceEventSink();
        try ( ServerSocket server = new ServerSocket(0, 1,
            InetAddress.getLoopbackAddress()) ) {
            CompletableFuture<List<String>> received =
                CompletableFuture.supplyAsync(() -> {
                    List<String> lines = new ArrayList<>();
                    try ( Socket client = server.accept();
                          BufferedReader reader = new BufferedReader(
                              new InputStreamReader(client.getInputStream(),
                                  StandardCharsets.UTF_8)) ) {
                        for ( String line = reader.readLine(); line != null;
                              line = reader.readLine() ) {
                            lines.add(line);
                        }
                    }
                    catch ( java.io.IOException e ) {
                        throw new java.io.UncheckedIOException(e);
                    }
                    return lines;
                });
            SocketPersistenceEventReporter reporter =
                new SocketPersistenceEventReporter(queue,
                    new Socket(server.getInetAddress(), server.getLocalPort()));
            reporter.start();

            // Action
            try ( MonitoredPersistenceElement in =
                new MonitoredPersistenceElement(
                    FilePersistenceElement.ofBytes(SAMPLE), queue) ) {
                in.readInt32LE();
                in.readUInt16BE();
            }
            reporter.close();

            // Assert
            List<String> lines = received.get(10, TimeUnit.SECONDS);
            assertThat(reporter.getReportedCount()).isEqualTo(3);
            assertThat(lines).hasSize(3);
            assertThat(lines.get(0)).startsWith(
                "{\"sequence\":0,\"operation\":\"READ\",\"dataType\":\"INT32\"");
            assertThat(lines.get(2)).contains("\"operation\":\"CLOSE\"");
        }
    }

    /** The writes of every type, after which the data have 70 bytes. */
    private static void writeEveryType(PersistenceElement out)
        throws IOException
    {
        out.writeInt8(-5);
        out.writeInt16LE(-300);
        out.writeInt16BE(258);
        out.writeInt32LE(-70000);
        out.writeInt32BE(16909060);
        out.writeInt64LE(-5000000000L);
        out.writeInt64BE(1234567890123L);
        out.writeFloat32LE(1.5f);
        out.writeFloat32BE(-0.25f);
        out.writeFloat64LE(2.5);
        out.writeFloat64BE(-1024.125);
        out.writeBoolean(true);
        out.writeBoolean(false);
        out.writeAsciiString("ab");
        out.writeUtf8String("cd");
        out.writeAsciiLine("ef");
        out.writeUtf8Line("gh");
        out.writeBytes(new byte[] {1, 2, 3}, 0, 3);
        out.flush();
    }

    private static List<String> eventsOfEveryType(String operation)
    {
        String[] texts = {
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
        List<String> events = new ArrayList<>();
        for ( int i = 0; i < texts.length; i++ ) {
            events.add(i + " " + operation + " " + texts[i] +
                " label=-1/-1");
        }
        return events;
    }

    @Test
    void given_valuesOfEveryType_when_writingAndReadingThem_then_reportsTheirTypesWidthsAndValues()
        throws Exception
    {
        // 1. Arrange
        List<PersistenceEvent> writes = new ArrayList<>();
        List<PersistenceEvent> reads = new ArrayList<>();
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        MonitoredPersistenceElement out = new MonitoredPersistenceElement(
            new FilePersistenceElement(bytes), writes::add);
        byte[] data = new byte[3];

        // Action
        writeEveryType(out);
        MonitoredPersistenceElement in = new MonitoredPersistenceElement(
            FilePersistenceElement.ofBytes(bytes.toByteArray()), reads::add);

        // Assert
        assertThat(in.readInt8()).isEqualTo(-5);
        assertThat(in.readInt16LE()).isEqualTo(-300);
        assertThat(in.readInt16BE()).isEqualTo(258);
        assertThat(in.readInt32LE()).isEqualTo(-70000);
        assertThat(in.readInt32BE()).isEqualTo(16909060);
        assertThat(in.readInt64LE()).isEqualTo(-5000000000L);
        assertThat(in.readInt64BE()).isEqualTo(1234567890123L);
        assertThat(in.readFloat32LE()).isEqualTo(1.5f);
        assertThat(in.readFloat32BE()).isEqualTo(-0.25f);
        assertThat(in.readFloat64LE()).isEqualTo(2.5);
        assertThat(in.readFloat64BE()).isEqualTo(-1024.125);
        assertThat(in.readBoolean()).isTrue();
        assertThat(in.readBoolean()).isFalse();
        assertThat(in.readAsciiString()).isEqualTo("ab");
        assertThat(in.readUtf8String()).isEqualTo("cd");
        assertThat(in.readAsciiLine()).isEqualTo("ef");
        assertThat(in.readUtf8Line()).isEqualTo("gh");
        in.readBytes(data, 0, 3);
        assertThat(data).containsExactly(1, 2, 3);
        assertThat(writes).extracting(MonitoredPersistenceElementTest::describe)
            .isEqualTo(eventsOfEveryType("WRITE"));
        assertThat(reads).extracting(MonitoredPersistenceElementTest::describe)
            .isEqualTo(eventsOfEveryType("READ"));
    }

    @Test
    void given_unsignedNumbersAndTokens_when_readingThem_then_reportsTheirValues()
        throws Exception
    {
        // 1. Arrange
        byte[] data = {-1, -1, -1, -1, (byte)0x80, 0, 0, 1,
            'x', 'y', ';', 'z', ','};
        byte[] separators = {',', ';'};
        List<PersistenceEvent> events = new ArrayList<>();
        MonitoredPersistenceElement in = new MonitoredPersistenceElement(
            FilePersistenceElement.ofBytes(data), events::add);

        // Action
        long little = in.readUInt32LE();
        long big = in.readUInt32BE();
        String first = in.readAsciiToken(separators);
        String second = in.readAsciiToken(separators);

        // Assert
        assertThat(little).isEqualTo(4294967295L);
        assertThat(big).isEqualTo(2147483649L);
        assertThat(first).isEqualTo("xy");
        assertThat(second).isEqualTo("z");
        assertThat(events).extracting(MonitoredPersistenceElementTest::describe)
            .containsExactly(
                "0 READ UINT32 LITTLE_ENDIAN 0+4 value=4294967295 label=-1/-1",
                "1 READ UINT32 BIG_ENDIAN 4+4 value=2147483649 label=-1/-1",
                "2 READ ASCII_TOKEN NOT_APPLICABLE 8+3 value=xy label=-1/-1",
                "3 READ ASCII_TOKEN NOT_APPLICABLE 11+2 value=z label=-1/-1");
    }

    private static void assertEachFails(List<PersistenceEvent> events,
        Class<? extends Throwable> error, Map<String, ThrowingCallable> calls)
    {
        List<String> expected = new ArrayList<>();

        calls.forEach((type, call) -> {
            expected.add(expected.size() + " ERROR " + type +
                " 0+0 label=-1/-1 error");
            assertThatThrownBy(call).as(type).isInstanceOf(error);
        });
        assertThat(events).extracting(MonitoredPersistenceElementTest::describe)
            .isEqualTo(expected);
    }

    @Test
    void given_dataAtTheirEnd_when_readingEveryType_then_reportsEachErrorAndGivesItBack() throws IOException
    {
        // 1. Arrange
        List<PersistenceEvent> events = new ArrayList<>();
        MonitoredPersistenceElement in = new MonitoredPersistenceElement(
            FilePersistenceElement.ofBytes(new byte[0]), events::add);
        Map<String, ThrowingCallable> reads = new LinkedHashMap<>();
        reads.put("INT8 NOT_APPLICABLE", in::readInt8);
        reads.put("UINT8 NOT_APPLICABLE", in::readUInt8);
        reads.put("INT16 LITTLE_ENDIAN", in::readInt16LE);
        reads.put("INT16 BIG_ENDIAN", in::readInt16BE);
        reads.put("UINT16 LITTLE_ENDIAN", in::readUInt16LE);
        reads.put("UINT16 BIG_ENDIAN", in::readUInt16BE);
        reads.put("INT32 LITTLE_ENDIAN", in::readInt32LE);
        reads.put("INT32 BIG_ENDIAN", in::readInt32BE);
        reads.put("UINT32 LITTLE_ENDIAN", in::readUInt32LE);
        reads.put("UINT32 BIG_ENDIAN", in::readUInt32BE);
        reads.put("INT64 LITTLE_ENDIAN", in::readInt64LE);
        reads.put("INT64 BIG_ENDIAN", in::readInt64BE);
        reads.put("FLOAT32 LITTLE_ENDIAN", in::readFloat32LE);
        reads.put("FLOAT32 BIG_ENDIAN", in::readFloat32BE);
        reads.put("FLOAT64 LITTLE_ENDIAN", in::readFloat64LE);
        reads.put("FLOAT64 BIG_ENDIAN", in::readFloat64BE);
        reads.put("BOOLEAN NOT_APPLICABLE", in::readBoolean);
        reads.put("BYTES NOT_APPLICABLE",
            () -> in.readBytes(new byte[1], 0, 1));
        reads.put("FIXED_ASCII_STRING NOT_APPLICABLE",
            () -> in.readFixedSizeAsciiString(1));
        reads.put("ASCII_STRING NOT_APPLICABLE", in::readAsciiString);
        reads.put("UTF8_STRING NOT_APPLICABLE", in::readUtf8String);
        reads.put("ASCII_LINE NOT_APPLICABLE", in::readAsciiLine);
        reads.put("UTF8_LINE NOT_APPLICABLE", in::readUtf8Line);
        reads.put("NONE NOT_APPLICABLE", () -> in.skip(1));

        // Action / Assert
        assertEachFails(events, EOFException.class, reads);
    }

    @Test
    void given_anElementForReading_when_writingEveryType_then_reportsEachErrorAndGivesItBack() throws IOException
    {
        // 1. Arrange
        List<PersistenceEvent> events = new ArrayList<>();
        MonitoredPersistenceElement out = new MonitoredPersistenceElement(
            FilePersistenceElement.ofBytes(SAMPLE), events::add);
        Map<String, ThrowingCallable> writes = new LinkedHashMap<>();
        writes.put("INT8 NOT_APPLICABLE", () -> out.writeInt8(1));
        writes.put("INT16 LITTLE_ENDIAN", () -> out.writeInt16LE(1));
        writes.put("INT16 BIG_ENDIAN", () -> out.writeInt16BE(1));
        writes.put("INT32 LITTLE_ENDIAN", () -> out.writeInt32LE(1));
        writes.put("INT32 BIG_ENDIAN", () -> out.writeInt32BE(1));
        writes.put("INT64 LITTLE_ENDIAN", () -> out.writeInt64LE(1));
        writes.put("INT64 BIG_ENDIAN", () -> out.writeInt64BE(1));
        writes.put("FLOAT32 LITTLE_ENDIAN", () -> out.writeFloat32LE(1));
        writes.put("FLOAT32 BIG_ENDIAN", () -> out.writeFloat32BE(1));
        writes.put("FLOAT64 LITTLE_ENDIAN", () -> out.writeFloat64LE(1));
        writes.put("FLOAT64 BIG_ENDIAN", () -> out.writeFloat64BE(1));
        writes.put("BOOLEAN NOT_APPLICABLE", () -> out.writeBoolean(true));
        writes.put("BYTES NOT_APPLICABLE", () -> out.writeBytes(SAMPLE, 0, 1));
        writes.put("ASCII_STRING NOT_APPLICABLE",
            () -> out.writeAsciiString("a"));
        writes.put("UTF8_STRING NOT_APPLICABLE",
            () -> out.writeUtf8String("a"));
        writes.put("ASCII_LINE NOT_APPLICABLE", () -> out.writeAsciiLine("a"));
        writes.put("UTF8_LINE NOT_APPLICABLE", () -> out.writeUtf8Line("a"));

        // Action / Assert
        assertEachFails(events, IOException.class, writes);
    }

    @Test
    void given_seeksThatFail_when_monitored_then_nameTheirStatus()
        throws Exception
    {
        // 1. Arrange
        List<PersistenceEvent> events = new ArrayList<>();
        FilePersistenceElement file = new FilePersistenceElement(
            new ByteArrayOutputStream());
        MonitoredPersistenceElement out = new MonitoredPersistenceElement(
            file, events::add);

        // Action / Assert
        assertThatThrownBy(() -> out.seek(0)).isInstanceOf(IOException.class);
        assertThatThrownBy(() -> out.seek(-1)).isInstanceOf(IOException.class);
        assertThat(out.length()).isEqualTo(-1);
        assertThat(out.isSeekable()).isFalse();
        assertThat(out.getInner()).isSameAs(file);
        assertThat(events).extracting(PersistenceEvent::operation)
            .containsExactly(PersistenceOperation.ERROR,
                PersistenceOperation.ERROR);
        assertThat(events.get(0).error()).contains("can not seek");
        assertThat(events.get(1).error()).contains("Negative position");
    }

    @Test
    void given_aLongText_when_monitored_then_reportsItsFirstCharacters()
        throws Exception
    {
        // 1. Arrange
        List<PersistenceEvent> events = new ArrayList<>();
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        MonitoredPersistenceElement out = new MonitoredPersistenceElement(
            new FilePersistenceElement(bytes), events::add);

        // Action
        out.writeAsciiString("a".repeat(60) + "bcdefgh");

        // Assert
        assertThat(events).hasSize(1);
        assertThat(events.get(0).length()).isEqualTo(68);
        assertThat(events.get(0).value()).isEqualTo("a".repeat(60) + "bcde");
        assertThat(bytes.size()).isEqualTo(68);
    }

    @Test
    void given_controlCharactersAndLabels_when_writtenAsJson_then_areEscaped()
    {
        // 1. Arrange
        PersistenceEvent label = new PersistenceEvent(5,
            PersistenceOperation.LABEL_END, PersistenceDataType.NONE,
            PersistenceByteOrder.NOT_APPLICABLE, 1, 2, -1, null, 7, -1,
            "a\\b", "\r\t\u0001", null, "implicitly closed");

        // Action
        String json = label.toJson();

        // Assert
        assertThat(json).isEqualTo("{\"sequence\":5," +
            "\"operation\":\"LABEL_END\",\"dataType\":\"NONE\"," +
            "\"byteOrder\":\"NOT_APPLICABLE\",\"offset\":1,\"length\":2," +
            "\"labelId\":7,\"parentLabelId\":-1,\"labelType\":\"a\\\\b\"," +
            "\"labelName\":\"\\r\\t\\u0001\"," +
            "\"error\":\"implicitly closed\"}");
    }
}

//===========================================================================
//= EOF                                                                     =
//===========================================================================
