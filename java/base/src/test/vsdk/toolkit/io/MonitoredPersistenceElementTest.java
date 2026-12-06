package vsdk.toolkit.io;

import java.io.BufferedReader;
import java.io.ByteArrayOutputStream;
import java.io.InputStreamReader;
import java.net.InetAddress;
import java.net.ServerSocket;
import java.net.Socket;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.CompletableFuture;
import java.util.concurrent.TimeUnit;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;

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
                    "vsdk.toolkit.common.linealAlgebra.Vector3Dd:position",
                "3 READ UINT16 BIG_ENDIAN 4+2 value=4660 label=-1/1",
                "4 LABEL_END NONE NOT_APPLICABLE 4+2 label=1/0 " +
                    "vsdk.toolkit.common.linealAlgebra.Vector3Dd:position " +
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
}

//===========================================================================
//= EOF                                                                     =
//===========================================================================
