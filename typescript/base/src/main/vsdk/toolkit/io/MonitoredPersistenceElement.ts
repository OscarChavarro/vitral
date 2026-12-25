import { PersistenceByteOrder } from "./PersistenceByteOrder.js";
import { PersistenceDataType } from "./PersistenceDataType.js";
import type { PersistenceElement, PersistenceLabelType } from "./PersistenceElement.js";
import { PersistenceEvent } from "./PersistenceEvent.js";
import type { PersistenceEventSink } from "./PersistenceEventSink.js";
import { PersistenceLabel } from "./PersistenceLabel.js";
import { PersistenceOperation } from "./PersistenceOperation.js";

interface OpenLabel {
    readonly label: PersistenceLabel;
    readonly inner: PersistenceLabel;
    readonly start: number;
}

const LE = PersistenceByteOrder.LITTLE_ENDIAN;
const BE = PersistenceByteOrder.BIG_ENDIAN;
const NA = PersistenceByteOrder.NOT_APPLICABLE;

/**
Port of `vsdk.toolkit.io.MonitoredPersistenceElement`.

A `PersistenceElement` that wraps another one and reports each of its
operations as a `PersistenceEvent` to a `PersistenceEventSink`: which data
type was read or written, at which offset, with which byte order and value,
which bytes were skipped, and which labels were open.

Every operation is delegated to the wrapped element. The monitor keeps its
own count of the position; it only asks the wrapped element for it after the
reads and writes of texts, whose length depends on the data.

Labels are numbered by the monitor and forwarded to the wrapped element, so
monitors can be stacked. Ending a label ends the labels started after it,
each with a `LABEL_END` event whose error is "implicitly closed"; closing
the element does the same with the labels still open.

Unlike the Java port, events never give a call site: JavaScript has no
portable way to walk the stack.
*/
export class MonitoredPersistenceElement implements PersistenceElement {
    /** The error of the `LABEL_END` of a label closed by another one. */
    public static readonly IMPLICITLY_CLOSED = "implicitly closed";

    /// OWN: top of the stack of open labels; its entries and their labels held until `endLabel` or `close`
    private readonly openLabels: OpenLabel[] = [];
    private currentPosition: number;
    private nextSequence = 0;
    private nextLabelId = 0;
    private valueCapture = true;
    private positionQueryCapture = false;
    private static readonly textEncoder = new TextEncoder();

    /**
    @param innerRef the element whose operations are reported; the count of
    positions starts at its position when it is seekable, and at 0 otherwise
    */
    /// BORROW: `innerRef`: wrapped element of the caller; must outlive this monitor, which closes it but does not own
    /// it
    /// BORROW: `sinkRef`: sink of the caller; must outlive this monitor
    public constructor(
        private readonly innerRef: PersistenceElement,
        private readonly sinkRef: PersistenceEventSink,
    ) {
        this.currentPosition = innerRef.isSeekable() ? innerRef.position() : 0;
    }

    /// BORROW (return): the wrapped element, of the caller of the constructor
    public getInner(): PersistenceElement {
        return this.innerRef;
    }

    /** Whether events give the values read and written. On by default. */
    public setValueCapture(valueCapture: boolean): void {
        this.valueCapture = valueCapture;
    }

    /**
    Whether `position()` is reported, as a `SEEK` to the current position.
    Off by default, because readers ask for the position often.
    */
    public setPositionQueryCapture(positionQueryCapture: boolean): void {
        this.positionQueryCapture = positionQueryCapture;
    }

    //= Reporting ==========================================================

    private parentLabelId(): number {
        /// BORROW: element of `openLabels`; valid in this function
        const topRef = this.openLabels[this.openLabels.length - 1];
        return topRef === undefined ? -1 : topRef.label.getId();
    }

    private text(value: unknown): string | null {
        if (!this.valueCapture) {
            return null;
        }
        const text = String(value);
        return text.length > PersistenceEvent.MAXIMUM_VALUE_LENGTH
            ? text.substring(0, PersistenceEvent.MAXIMUM_VALUE_LENGTH)
            : text;
    }

    private report(
        operation: PersistenceOperation,
        dataType: PersistenceDataType,
        byteOrder: PersistenceByteOrder,
        offset: number,
        length: number,
        targetOffset: number,
        value: string | null,
        error: string | null,
    ): void {
        this.sinkRef(
            new PersistenceEvent(
                this.nextSequence++,
                operation,
                dataType,
                byteOrder,
                offset,
                length,
                targetOffset,
                value,
                -1,
                this.parentLabelId(),
                null,
                null,
                null,
                error,
            ),
        );
    }

    private innerPosition(estimate: number): number {
        try {
            return this.innerRef.position();
        } catch {
            return estimate;
        }
    }

    private reportFailure(
        dataType: PersistenceDataType,
        byteOrder: PersistenceByteOrder,
        start: number,
        error: unknown,
    ): void {
        this.currentPosition = this.innerPosition(start);
        this.report(
            PersistenceOperation.ERROR,
            dataType,
            byteOrder,
            start,
            Math.max(0, this.currentPosition - start),
            -1,
            null,
            error instanceof Error ? error.message : String(error),
        );
    }

    /**
    @param width the bytes of the data, or -1 when they depend on the data
    and the wrapped element gives the new position
    */
    private monitor<T>(
        operation: PersistenceOperation,
        dataType: PersistenceDataType,
        byteOrder: PersistenceByteOrder,
        width: number,
        call: () => T,
        reported: unknown = undefined,
    ): T {
        const start = this.currentPosition;
        let value: T;
        try {
            value = call();
        } catch (e) {
            this.reportFailure(dataType, byteOrder, start, e);
            throw e;
        }
        this.currentPosition = width >= 0 ? start + width : this.innerPosition(start);
        const shown = dataType === PersistenceDataType.BYTES ? "" : reported === undefined ? value : reported;
        this.report(operation, dataType, byteOrder, start, this.currentPosition - start, -1, this.text(shown), null);
        return value;
    }

    private read<T>(dataType: PersistenceDataType, byteOrder: PersistenceByteOrder, width: number, call: () => T): T {
        return this.monitor(PersistenceOperation.READ, dataType, byteOrder, width, call);
    }

    private write(
        dataType: PersistenceDataType,
        byteOrder: PersistenceByteOrder,
        width: number,
        value: unknown,
        call: () => void,
    ): void {
        this.monitor(PersistenceOperation.WRITE, dataType, byteOrder, width, call, value);
    }

    //= Position ===========================================================

    public isSeekable(): boolean {
        return this.innerRef.isSeekable();
    }

    public position(): number {
        if (this.positionQueryCapture) {
            this.report(
                PersistenceOperation.SEEK,
                PersistenceDataType.NONE,
                NA,
                this.currentPosition,
                0,
                this.currentPosition,
                null,
                null,
            );
        }
        return this.currentPosition;
    }

    public seek(position: number): void {
        const start = this.currentPosition;
        try {
            this.innerRef.seek(position);
        } catch (e) {
            this.reportFailure(PersistenceDataType.NONE, NA, start, e);
            throw e;
        }
        this.currentPosition = position;
        this.report(PersistenceOperation.SEEK, PersistenceDataType.NONE, NA, start, 0, position, null, null);
    }

    public skip(count: number): void {
        const start = this.currentPosition;
        try {
            this.innerRef.skip(count);
        } catch (e) {
            this.reportFailure(PersistenceDataType.NONE, NA, start, e);
            throw e;
        }
        this.currentPosition = start + count;
        this.report(PersistenceOperation.SKIP, PersistenceDataType.NONE, NA, start, count, -1, null, null);
    }

    public length(): number {
        return this.innerRef.length();
    }

    //= Reads ==============================================================

    public readInt8(): number {
        return this.read(PersistenceDataType.INT8, NA, 1, () => this.innerRef.readInt8());
    }

    public readUInt8(): number {
        return this.read(PersistenceDataType.UINT8, NA, 1, () => this.innerRef.readUInt8());
    }

    public readInt16LE(): number {
        return this.read(PersistenceDataType.INT16, LE, 2, () => this.innerRef.readInt16LE());
    }

    public readInt16BE(): number {
        return this.read(PersistenceDataType.INT16, BE, 2, () => this.innerRef.readInt16BE());
    }

    public readUInt16LE(): number {
        return this.read(PersistenceDataType.UINT16, LE, 2, () => this.innerRef.readUInt16LE());
    }

    public readUInt16BE(): number {
        return this.read(PersistenceDataType.UINT16, BE, 2, () => this.innerRef.readUInt16BE());
    }

    public readInt32LE(): number {
        return this.read(PersistenceDataType.INT32, LE, 4, () => this.innerRef.readInt32LE());
    }

    public readInt32BE(): number {
        return this.read(PersistenceDataType.INT32, BE, 4, () => this.innerRef.readInt32BE());
    }

    public readUInt32LE(): number {
        return this.read(PersistenceDataType.UINT32, LE, 4, () => this.innerRef.readUInt32LE());
    }

    public readUInt32BE(): number {
        return this.read(PersistenceDataType.UINT32, BE, 4, () => this.innerRef.readUInt32BE());
    }

    public readInt64LE(): bigint {
        return this.read(PersistenceDataType.INT64, LE, 8, () => this.innerRef.readInt64LE());
    }

    public readInt64BE(): bigint {
        return this.read(PersistenceDataType.INT64, BE, 8, () => this.innerRef.readInt64BE());
    }

    public readFloat32LE(): number {
        return this.read(PersistenceDataType.FLOAT32, LE, 4, () => this.innerRef.readFloat32LE());
    }

    public readFloat32BE(): number {
        return this.read(PersistenceDataType.FLOAT32, BE, 4, () => this.innerRef.readFloat32BE());
    }

    public readFloat64LE(): number {
        return this.read(PersistenceDataType.FLOAT64, LE, 8, () => this.innerRef.readFloat64LE());
    }

    public readFloat64BE(): number {
        return this.read(PersistenceDataType.FLOAT64, BE, 8, () => this.innerRef.readFloat64BE());
    }

    public readBoolean(): boolean {
        return this.read(PersistenceDataType.BOOLEAN, NA, 1, () => this.innerRef.readBoolean());
    }

    /// BORROW: `bufferRef`: valid during the call
    public readBytes(bufferRef: Uint8Array, offset: number, length: number): void {
        this.read(PersistenceDataType.BYTES, NA, length, () => this.innerRef.readBytes(bufferRef, offset, length));
    }

    public readFixedSizeAsciiString(size: number): string {
        return this.read(PersistenceDataType.FIXED_ASCII_STRING, NA, Math.max(size, 0), () =>
            this.innerRef.readFixedSizeAsciiString(size),
        );
    }

    public readAsciiString(): string {
        return this.read(PersistenceDataType.ASCII_STRING, NA, -1, () => this.innerRef.readAsciiString());
    }

    public readUtf8String(): string {
        return this.read(PersistenceDataType.UTF8_STRING, NA, -1, () => this.innerRef.readUtf8String());
    }

    public readAsciiLine(): string {
        return this.read(PersistenceDataType.ASCII_LINE, NA, -1, () => this.innerRef.readAsciiLine());
    }

    public readUtf8Line(): string {
        return this.read(PersistenceDataType.UTF8_LINE, NA, -1, () => this.innerRef.readUtf8Line());
    }

    /// BORROW: `separatorsRef`: valid during the call
    public readAsciiToken(separatorsRef: Uint8Array): string {
        return this.read(PersistenceDataType.ASCII_TOKEN, NA, -1, () => this.innerRef.readAsciiToken(separatorsRef));
    }

    //= Writes =============================================================

    public writeInt8(value: number): void {
        this.write(PersistenceDataType.INT8, NA, 1, value, () => this.innerRef.writeInt8(value));
    }

    public writeInt16LE(value: number): void {
        this.write(PersistenceDataType.INT16, LE, 2, value, () => this.innerRef.writeInt16LE(value));
    }

    public writeInt16BE(value: number): void {
        this.write(PersistenceDataType.INT16, BE, 2, value, () => this.innerRef.writeInt16BE(value));
    }

    public writeInt32LE(value: number): void {
        this.write(PersistenceDataType.INT32, LE, 4, value, () => this.innerRef.writeInt32LE(value));
    }

    public writeInt32BE(value: number): void {
        this.write(PersistenceDataType.INT32, BE, 4, value, () => this.innerRef.writeInt32BE(value));
    }

    public writeInt64LE(value: bigint): void {
        this.write(PersistenceDataType.INT64, LE, 8, value, () => this.innerRef.writeInt64LE(value));
    }

    public writeInt64BE(value: bigint): void {
        this.write(PersistenceDataType.INT64, BE, 8, value, () => this.innerRef.writeInt64BE(value));
    }

    public writeFloat32LE(value: number): void {
        this.write(PersistenceDataType.FLOAT32, LE, 4, value, () => this.innerRef.writeFloat32LE(value));
    }

    public writeFloat32BE(value: number): void {
        this.write(PersistenceDataType.FLOAT32, BE, 4, value, () => this.innerRef.writeFloat32BE(value));
    }

    public writeFloat64LE(value: number): void {
        this.write(PersistenceDataType.FLOAT64, LE, 8, value, () => this.innerRef.writeFloat64LE(value));
    }

    public writeFloat64BE(value: number): void {
        this.write(PersistenceDataType.FLOAT64, BE, 8, value, () => this.innerRef.writeFloat64BE(value));
    }

    public writeBoolean(value: boolean): void {
        this.write(PersistenceDataType.BOOLEAN, NA, 1, value, () => this.innerRef.writeBoolean(value));
    }

    /// BORROW: `bufferRef`: valid during the call
    public writeBytes(bufferRef: Uint8Array, offset: number, length: number): void {
        this.write(PersistenceDataType.BYTES, NA, length, "", () =>
            this.innerRef.writeBytes(bufferRef, offset, length),
        );
    }

    /** The bytes of a text and its end mark. */
    private static encodedWidth(text: string | null): number {
        return (text === null ? 0 : MonitoredPersistenceElement.textEncoder.encode(text).length) + 1;
    }

    public writeAsciiString(text: string | null): void {
        this.write(PersistenceDataType.ASCII_STRING, NA, MonitoredPersistenceElement.encodedWidth(text), text, () =>
            this.innerRef.writeAsciiString(text),
        );
    }

    public writeUtf8String(text: string | null): void {
        this.write(PersistenceDataType.UTF8_STRING, NA, MonitoredPersistenceElement.encodedWidth(text), text, () =>
            this.innerRef.writeUtf8String(text),
        );
    }

    public writeAsciiLine(text: string | null): void {
        this.write(PersistenceDataType.ASCII_LINE, NA, MonitoredPersistenceElement.encodedWidth(text), text, () =>
            this.innerRef.writeAsciiLine(text),
        );
    }

    public writeUtf8Line(text: string | null): void {
        this.write(PersistenceDataType.UTF8_LINE, NA, MonitoredPersistenceElement.encodedWidth(text), text, () =>
            this.innerRef.writeUtf8Line(text),
        );
    }

    public flush(): void {
        this.innerRef.flush();
    }

    //= Labels =============================================================

    /// BORROW: `typeRef`: valid during the call
    /// BORROW (return): label owned by this element, or the shared empty label; valid until `endLabel`
    public startLabel(typeRef: PersistenceLabelType, name: string): PersistenceLabel {
        const typeName = PersistenceLabel.typeNameOf(typeRef);
        /// OWN: handed to a new record, returned to the caller
        const label = new PersistenceLabel(this, this.nextLabelId++, typeName, name);
        this.sinkRef(
            new PersistenceEvent(
                this.nextSequence++,
                PersistenceOperation.LABEL_START,
                PersistenceDataType.NONE,
                NA,
                this.currentPosition,
                0,
                -1,
                null,
                label.getId(),
                this.parentLabelId(),
                typeName,
                name,
                null,
                null,
            ),
        );
        this.openLabels.push({ label, inner: this.innerRef.startLabel(typeName, name), start: this.currentPosition });
        return label;
    }

    /// BORROW: `openRef`: valid during the call
    private reportLabelEnd(openRef: OpenLabel, error: string | null): void {
        this.sinkRef(
            new PersistenceEvent(
                this.nextSequence++,
                PersistenceOperation.LABEL_END,
                PersistenceDataType.NONE,
                NA,
                openRef.start,
                this.currentPosition - openRef.start,
                -1,
                openRef.label.getText(),
                openRef.label.getId(),
                this.parentLabelId(),
                openRef.label.getTypeName(),
                openRef.label.getName(),
                null,
                error,
            ),
        );
    }

    /**
    Ends the label and the ones started after it. Labels that are not open
    in this element, such as `PersistenceLabel.NONE`, are ignored. The
    `LABEL_END` event gives the range of the whole label.
    */
    /// BORROW: `labelRef`: valid during the call
    public endLabel(labelRef: PersistenceLabel): void {
        if (!this.openLabels.some((open) => open.label === labelRef)) {
            return;
        }
        for (;;) {
            /// OWN: entry taken out of the stack `openLabels`; released in this loop with its label
            const top = this.openLabels.pop()!;
            if (top.label === labelRef) {
                this.reportLabelEnd(top, null);
                this.innerRef.endLabel(top.inner);
                return;
            }
            this.reportLabelEnd(top, MonitoredPersistenceElement.IMPLICITLY_CLOSED);
        }
    }

    public close(): void {
        const start = this.currentPosition;
        /// OWN: entry taken out of the stack `openLabels`; released in this loop with its label
        for (let top = this.openLabels.pop(); top !== undefined; top = this.openLabels.pop()) {
            this.reportLabelEnd(top, MonitoredPersistenceElement.IMPLICITLY_CLOSED);
            this.innerRef.endLabel(top.inner);
        }
        try {
            this.innerRef.close();
        } catch (e) {
            this.reportFailure(PersistenceDataType.NONE, NA, start, e);
            throw e;
        }
        this.report(PersistenceOperation.CLOSE, PersistenceDataType.NONE, NA, start, 0, -1, null, null);
    }
}
