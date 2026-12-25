import type { PersistenceByteOrder } from "./PersistenceByteOrder.js";
import type { PersistenceCallSite } from "./PersistenceCallSite.js";
import type { PersistenceDataType } from "./PersistenceDataType.js";
import { PersistenceOperation } from "./PersistenceOperation.js";

/**
The fields of a `PersistenceEvent`, as plain data: what `toJsonObject`
gives, `fromJsonObject` takes, and a structured clone (`postMessage`) keeps.
*/
export interface PersistenceEventData {
    readonly sequence: number;
    readonly operation: PersistenceOperation;
    readonly dataType: PersistenceDataType;
    readonly byteOrder: PersistenceByteOrder;
    readonly offset: number;
    readonly length: number;
    readonly targetOffset?: number;
    readonly value?: string;
    readonly labelId: number;
    readonly parentLabelId: number;
    readonly labelType?: string;
    readonly labelName?: string;
    readonly callSite?: PersistenceCallSite;
    readonly error?: string;
}

/**
Port of `vsdk.toolkit.io.PersistenceEvent` (a Java record): one operation of
a `MonitoredPersistenceElement`. `toJson` gives the event as one line of the
NDJSON format shared by every Vitral port (`doc/persistenceEventFormat.md`).
*/
export class PersistenceEvent {
    /** The longest text kept in `value`. */
    public static readonly MAXIMUM_VALUE_LENGTH = 64;

    /**
    @param sequence 0, 1, 2... per monitor
    @param offset the first byte touched; for `SEEK`, the position before it
    @param length the number of bytes touched; 0 for `SEEK` and labels
    @param targetOffset for `SEEK`, the new position; -1 otherwise
    @param value the decoded value as text, empty for `BYTES`; null when
    values are not captured
    @param labelId for `LABEL_START` and `LABEL_END`, the label; -1 otherwise
    @param parentLabelId the innermost label open around the event, or -1
    @param labelType for `LABEL_START` and `LABEL_END`, the type of the label
    @param labelName for `LABEL_START` and `LABEL_END`, the name of the label
    @param callSiteRef the code that asked for the operation (Java only)
    @param error for `ERROR`, and for labels closed implicitly, the message
    */
    /// BORROW: `callSiteRef`: call site of the caller, may be null; valid during the notification
    public constructor(
        private readonly sequence: number,
        private readonly operation: PersistenceOperation,
        private readonly dataType: PersistenceDataType,
        private readonly byteOrder: PersistenceByteOrder,
        private readonly offset: number,
        private readonly length: number,
        private readonly targetOffset: number,
        private readonly value: string | null,
        private readonly labelId: number,
        private readonly parentLabelId: number,
        private readonly labelType: string | null,
        private readonly labelName: string | null,
        private readonly callSiteRef: PersistenceCallSite | null,
        private readonly error: string | null,
    ) {}

    /** The fields of the wire format, in its order, without the absent ones. */
    /// OWN (return): new object; the caller owns it
    public toJsonObject(): PersistenceEventData {
        return {
            sequence: this.sequence,
            operation: this.operation,
            dataType: this.dataType,
            byteOrder: this.byteOrder,
            offset: this.offset,
            length: this.length,
            ...(this.operation === PersistenceOperation.SEEK ? { targetOffset: this.targetOffset } : {}),
            ...(this.value === null ? {} : { value: this.value }),
            labelId: this.labelId,
            parentLabelId: this.parentLabelId,
            ...(this.labelType === null ? {} : { labelType: this.labelType, labelName: this.labelName ?? "" }),
            ...(this.callSiteRef === null ? {} : { callSite: this.callSiteRef }),
            ...(this.error === null ? {} : { error: this.error }),
        };
    }

    /** The event as a JSON object in one line, without its line end. */
    public toJson(): string {
        return JSON.stringify(this.toJsonObject());
    }

    /// BORROW: `dataRef`: valid during the call
    public static fromJsonObject(dataRef: PersistenceEventData): PersistenceEvent {
        return new PersistenceEvent(
            dataRef.sequence,
            dataRef.operation,
            dataRef.dataType,
            dataRef.byteOrder,
            dataRef.offset,
            dataRef.length,
            dataRef.targetOffset ?? -1,
            dataRef.value ?? null,
            dataRef.labelId,
            dataRef.parentLabelId,
            dataRef.labelType ?? null,
            dataRef.labelName ?? null,
            dataRef.callSite ?? null,
            dataRef.error ?? null,
        );
    }

    /** An event from one line of NDJSON. */
    public static fromJson(line: string): PersistenceEvent {
        return PersistenceEvent.fromJsonObject(JSON.parse(line) as PersistenceEventData);
    }

    public getSequence(): number {
        return this.sequence;
    }

    public getOperation(): PersistenceOperation {
        return this.operation;
    }

    public getDataType(): PersistenceDataType {
        return this.dataType;
    }

    public getByteOrder(): PersistenceByteOrder {
        return this.byteOrder;
    }

    public getOffset(): number {
        return this.offset;
    }

    public getLength(): number {
        return this.length;
    }

    public getTargetOffset(): number {
        return this.targetOffset;
    }

    public getValue(): string | null {
        return this.value;
    }

    public getLabelId(): number {
        return this.labelId;
    }

    public getParentLabelId(): number {
        return this.parentLabelId;
    }

    public getLabelType(): string | null {
        return this.labelType;
    }

    public getLabelName(): string | null {
        return this.labelName;
    }

    /// BORROW (return): attribute `callSiteRef`
    public getCallSite(): PersistenceCallSite | null {
        return this.callSiteRef;
    }

    public getError(): string | null {
        return this.error;
    }
}
