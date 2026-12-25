import { IOException } from "../../../../java/io/IOException.js";
import type { PersistenceElement } from "../PersistenceElement.js";

/**
    The reading of the bytes of one MTrk chunk
    */
export class _MidiPersistenceChunk {
    private readonly source: PersistenceElement;

    /// Bytes up to the length of the chunk, or up to the end of the file if it is shorter
    private remaining: number;

    /// Bytes of the file after the length of the chunk
    private beyond: number;

    /// An event took bytes from after the length: the length is wrong, and the events say where the track ends
    private crossed: boolean;
    private tick: number;

    /// The status of the last message of a channel, or 0
    private runningStatus: number;

    public constructor(inElement: PersistenceElement, size: number, available: number) {
        this.source = inElement;
        this.remaining = Math.min(size, available);
        this.beyond = size < available ? available - size : 0;
        this.crossed = false;
        this.tick = 0;
        this.runningStatus = 0;
    }

    public getSource(): PersistenceElement {
        return this.source;
    }

    public getRemaining(): number {
        return this.remaining;
    }

    public setRemaining(value: number): void {
        this.remaining = value;
    }

    public getBeyond(): number {
        return this.beyond;
    }

    public getTick(): number {
        return this.tick;
    }

    public setTick(value: number): void {
        this.tick = value;
    }

    public getRunningStatus(): number {
        return this.runningStatus;
    }

    public setRunningStatus(value: number): void {
        this.runningStatus = value;
    }

    public hasMore(): boolean {
        return this.remaining > 0 || (this.crossed && this.beyond > 0);
    }

    /**
    Counts the bytes read, from after the length when it is passed
    */
    public consume(count: number): void {
        if (count > this.remaining) {
            this.crossed = true;
            this.beyond -= count - this.remaining;
            this.remaining = 0;
        } else {
            this.remaining -= count;
        }
    }

    public readByte(): number {
        if (this.remaining + this.beyond <= 0) {
            throw new IOException("MidiPersistence: a track ends inside an event");
        }
        this.consume(1);
        return this.source.readUInt8();
    }
}
