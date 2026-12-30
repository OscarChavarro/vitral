// Port of java/base/src/test/vsdk/toolkit/io/MonitoredPersistenceElementTest.java.
// TypeScript captures no call sites and has no socket reporter: those tests
// are replaced by the ones of PersistenceEventQueue and
// PostMessagePersistenceEventReporter.
import { describe, expect, it } from "vitest";
import { ByteArrayOutputStream } from "java/io/ByteArrayOutputStream.js";
import { EOFException } from "java/io/EOFException.js";
import { FilePersistenceElement } from "vsdk/toolkit/io/FilePersistenceElement.js";
import { MonitoredPersistenceElement } from "vsdk/toolkit/io/MonitoredPersistenceElement.js";
import { PersistenceByteOrder } from "vsdk/toolkit/io/PersistenceByteOrder.js";
import { PersistenceDataType } from "vsdk/toolkit/io/PersistenceDataType.js";
import { PersistenceEvent } from "vsdk/toolkit/io/PersistenceEvent.js";
import { PersistenceEventQueue } from "vsdk/toolkit/io/PersistenceEventQueue.js";
import { PersistenceLabel } from "vsdk/toolkit/io/PersistenceLabel.js";
import { PersistenceOperation } from "vsdk/toolkit/io/PersistenceOperation.js";
import { PostMessagePersistenceEventReporter } from "vsdk/toolkit/io/PostMessagePersistenceEventReporter.js";

/** 20 bytes: int32 LE, uint16 BE, float32 LE, "ab" in 4, 2 skipped, "xy\0", 7. */
const SAMPLE = Uint8Array.of(4, 3, 2, 1, 0x12, 0x34, 0, 0, 0xc0, 0x3f, 0x61, 0x62, 0, 0, 0xee, 0xee, 0x78, 0x79, 0, 7);

function describeEvent(e: PersistenceEvent): string {
    let text =
        String(e.getSequence()) +
        " " +
        e.getOperation() +
        " " +
        e.getDataType() +
        " " +
        e.getByteOrder() +
        " " +
        String(e.getOffset()) +
        "+" +
        String(e.getLength());
    if (e.getOperation() === PersistenceOperation.SEEK) {
        text += "->" + String(e.getTargetOffset());
    }
    if (e.getValue() !== null) {
        text += " value=" + e.getValue()!;
    }
    text += " label=" + String(e.getLabelId()) + "/" + String(e.getParentLabelId());
    if (e.getLabelName() !== null) {
        text += " " + String(e.getLabelType()) + ":" + e.getLabelName()!;
    }
    if (e.getError() !== null) {
        text += e.getOperation() === PersistenceOperation.ERROR ? " error" : " error=" + e.getError()!;
    }
    return text;
}

describe("MonitoredPersistenceElementTest", () => {
    it("given_aReadSequenceWithLabels_when_monitored_then_reportsEachOperation", () => {
        // 1. Arrange
        const events: PersistenceEvent[] = [];
        const input = new MonitoredPersistenceElement(FilePersistenceElement.ofBytes(SAMPLE), (e) => events.push(e));

        // Action
        const header = input.startLabel("Header", "header");
        expect(input.readInt32LE()).toBe(0x01020304);
        input.startLabel("vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd", "position");
        expect(input.readUInt16BE()).toBe(0x1234);
        input.endLabel(header);
        input.endLabel(PersistenceLabel.NONE);
        expect(input.readFloat32LE()).toBe(1.5);
        expect(input.readFixedSizeAsciiString(4)).toBe("ab");
        input.skip(2);
        expect(input.readAsciiString()).toBe("xy");
        input.seek(0);
        input.seek(19);
        expect(input.readUInt8()).toBe(7);
        expect(() => input.readUInt8()).toThrow(EOFException);
        input.startLabel("Trailer", "trailer");
        input.close();

        // Assert
        expect(events.map(describeEvent)).toEqual([
            "0 LABEL_START NONE NOT_APPLICABLE 0+0 label=0/-1 Header:header",
            "1 READ INT32 LITTLE_ENDIAN 0+4 value=16909060 label=-1/0",
            "2 LABEL_START NONE NOT_APPLICABLE 4+0 label=1/0 vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd:position",
            "3 READ UINT16 BIG_ENDIAN 4+2 value=4660 label=-1/1",
            "4 LABEL_END NONE NOT_APPLICABLE 4+2 label=1/0 vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd:position " +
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
            "16 CLOSE NONE NOT_APPLICABLE 20+0 label=-1/-1",
        ]);
    });

    it("given_writes_when_monitored_then_reportsTheirWidths", () => {
        // 1. Arrange
        const events: PersistenceEvent[] = [];
        const bytes = new ByteArrayOutputStream();
        const out = new MonitoredPersistenceElement(new FilePersistenceElement(bytes), (e) => events.push(e));
        out.setValueCapture(false);

        // Action
        out.writeInt64BE(-1n);
        out.writeUtf8Line("ñandú");
        out.writeBytes(Uint8Array.of(1, 2, 3), 1, 2);
        out.close();

        // Assert
        expect(events.map(describeEvent)).toEqual([
            "0 WRITE INT64 BIG_ENDIAN 0+8 label=-1/-1",
            "1 WRITE UTF8_LINE NOT_APPLICABLE 8+8 label=-1/-1",
            "2 WRITE BYTES NOT_APPLICABLE 16+2 label=-1/-1",
            "3 CLOSE NONE NOT_APPLICABLE 18+0 label=-1/-1",
        ]);
        expect(bytes.size()).toBe(18);
    });

    it("given_stackedMonitors_when_queryingPositions_then_forwardLabelsAndReportTheQueries", () => {
        // 1. Arrange
        const innerEvents: PersistenceEvent[] = [];
        const outerEvents: PersistenceEvent[] = [];
        const inner = new MonitoredPersistenceElement(FilePersistenceElement.ofBytes(SAMPLE), (e) =>
            innerEvents.push(e),
        );
        const outer = new MonitoredPersistenceElement(inner, (e) => outerEvents.push(e));
        outer.setPositionQueryCapture(true);

        // Action
        const label = outer.startLabel("Header", "header");
        outer.readInt32LE();
        label.close();
        const position = outer.position();

        // Assert
        expect(position).toBe(4);
        expect(innerEvents.map((e) => e.getOperation())).toEqual([
            PersistenceOperation.LABEL_START,
            PersistenceOperation.READ,
            PersistenceOperation.LABEL_END,
        ]);
        expect(outerEvents.map((e) => e.getOperation())).toEqual([
            PersistenceOperation.LABEL_START,
            PersistenceOperation.READ,
            PersistenceOperation.LABEL_END,
            PersistenceOperation.SEEK,
        ]);
        expect(outerEvents[1]!.getCallSite()).toBeNull();
    });

    it("given_events_when_writtenAsJson_then_followTheWireFormat", () => {
        // 1. Arrange
        const read = new PersistenceEvent(
            3,
            PersistenceOperation.READ,
            PersistenceDataType.ASCII_STRING,
            PersistenceByteOrder.NOT_APPLICABLE,
            16,
            5,
            -1,
            'a"b\n',
            -1,
            2,
            null,
            null,
            { className: "p.Reader", method: "read", file: null, line: 7 },
            null,
        );
        const seek = new PersistenceEvent(
            4,
            PersistenceOperation.SEEK,
            PersistenceDataType.NONE,
            PersistenceByteOrder.NOT_APPLICABLE,
            21,
            0,
            100,
            null,
            -1,
            -1,
            null,
            null,
            null,
            null,
        );

        // Action / Assert
        expect(read.toJson()).toBe(
            '{"sequence":3,"operation":"READ","dataType":"ASCII_STRING","byteOrder":"NOT_APPLICABLE",' +
                '"offset":16,"length":5,"value":"a\\"b\\n","labelId":-1,"parentLabelId":2,' +
                '"callSite":{"className":"p.Reader","method":"read","file":null,"line":7}}',
        );
        expect(seek.toJson()).toBe(
            '{"sequence":4,"operation":"SEEK","dataType":"NONE","byteOrder":"NOT_APPLICABLE",' +
                '"offset":21,"length":0,"targetOffset":100,"labelId":-1,"parentLabelId":-1}',
        );
        expect(PersistenceEvent.fromJson(read.toJson())).toEqual(read);
        expect(PersistenceEvent.fromJson(seek.toJson())).toEqual(seek);
    });

    it("given_aQueue_when_iterated_then_givesEveryEventUntilClosed", async () => {
        // 1. Arrange
        const queue = new PersistenceEventQueue();
        const input = new MonitoredPersistenceElement(FilePersistenceElement.ofBytes(SAMPLE), queue.getSink());
        input.readInt8();
        const received: number[] = [];
        const consumer = (async () => {
            for await (const event of queue) {
                received.push(event.getOffset());
            }
        })();

        // Action
        await Promise.resolve();
        input.readInt8();
        input.readInt8();
        queue.close();
        await consumer;

        // Assert
        expect(received).toEqual([0, 1, 2]);
        expect(queue.drain()).toEqual([]);
    });

    it("given_aReporter_when_flushed_then_postsBatchesOfPlainEvents", () => {
        // 1. Arrange
        const messages: unknown[] = [];
        const reporter = new PostMessagePersistenceEventReporter({ postMessage: (m) => messages.push(m) }, 2);
        const input = new MonitoredPersistenceElement(FilePersistenceElement.ofBytes(SAMPLE), reporter.getSink());

        // Action
        input.readInt8();
        input.readInt8();
        input.readInt8();
        reporter.flush();
        const copies = messages.map((m) => structuredClone(m));

        // Assert
        expect(copies).toHaveLength(2);
        expect(copies.every((m) => PostMessagePersistenceEventReporter.isBatchMessage(m))).toBe(true);
        const events = copies.flatMap((m) =>
            PostMessagePersistenceEventReporter.isBatchMessage(m)
                ? PostMessagePersistenceEventReporter.eventsOf(m)
                : [],
        );
        expect(events.map((e) => e.getOffset())).toEqual([0, 1, 2]);
        expect(events[2]).toBeInstanceOf(PersistenceEvent);
        expect(events[2]!.getDataType()).toBe(PersistenceDataType.INT8);
    });
});
