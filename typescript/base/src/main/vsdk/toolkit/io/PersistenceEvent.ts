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
    @param callSite the code that asked for the operation (Java only)
    @param error for `ERROR`, and for labels closed implicitly, the message
    */
    public constructor(
        public readonly sequence: number,
        public readonly operation: PersistenceOperation,
        public readonly dataType: PersistenceDataType,
        public readonly byteOrder: PersistenceByteOrder,
        public readonly offset: number,
        public readonly length: number,
        public readonly targetOffset: number,
        public readonly value: string | null,
        public readonly labelId: number,
        public readonly parentLabelId: number,
        public readonly labelType: string | null,
        public readonly labelName: string | null,
        public readonly callSite: PersistenceCallSite | null,
        public readonly error: string | null,
    ) {}

    /** The fields of the wire format, in its order, without the absent ones. */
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
            ...(this.callSite === null ? {} : { callSite: this.callSite }),
            ...(this.error === null ? {} : { error: this.error }),
        };
    }

    /** The event as a JSON object in one line, without its line end. */
    public toJson(): string {
        return JSON.stringify(this.toJsonObject());
    }

    public static fromJsonObject(data: PersistenceEventData): PersistenceEvent {
        return new PersistenceEvent(
            data.sequence,
            data.operation,
            data.dataType,
            data.byteOrder,
            data.offset,
            data.length,
            data.targetOffset ?? -1,
            data.value ?? null,
            data.labelId,
            data.parentLabelId,
            data.labelType ?? null,
            data.labelName ?? null,
            data.callSite ?? null,
            data.error ?? null,
        );
    }

    /** An event from one line of NDJSON. */
    public static fromJson(line: string): PersistenceEvent {
        return PersistenceEvent.fromJsonObject(JSON.parse(line) as PersistenceEventData);
    }
}
