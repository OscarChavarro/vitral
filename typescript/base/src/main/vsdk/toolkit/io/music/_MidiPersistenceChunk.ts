import { IOException } from "../../../../java/io/IOException.js";
import type { PersistenceElement } from "../PersistenceElement.js";

/**
    The reading of the bytes of one MTrk chunk
    */
export class _MidiPersistenceChunk {
    public readonly source: PersistenceElement;
    public remaining: number;
    public tick: number;

    /// The status of the last message of a channel, or 0
    public runningStatus: number;

    public constructor(inElement: PersistenceElement, size: number) {
        this.source = inElement;
        this.remaining = size;
        this.tick = 0;
        this.runningStatus = 0;
    }

    public readByte(): number {
        if (this.remaining <= 0) {
            throw new IOException("MidiPersistence: a track ends inside an event");
        }
        this.remaining--;
        return this.source.readUInt8();
    }
}
