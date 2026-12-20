import { IllegalArgumentException } from "../lang/IllegalArgumentException.js";
import { IllegalStateException } from "../lang/IllegalStateException.js";

/**
Emulation of `java.nio.Buffer`: a sequence of `capacity` elements, with the
index of the next one to be read or written (`position`) and the index of the
first one that should not be (`limit`), where
0 <= position <= limit <= capacity.
*/
export abstract class Buffer {
    private positionIndex: number;
    private limitIndex: number;
    private markIndex: number;

    protected constructor(
        mark: number,
        position: number,
        limit: number,
        private readonly capacityCount: number,
    ) {
        this.positionIndex = position;
        this.limitIndex = limit;
        this.markIndex = mark;
    }

    public capacity(): number {
        return this.capacityCount;
    }

    public position(): number;
    /** @throws IllegalArgumentException when it is negative or after the limit */
    public position(newPosition: number): this;
    public position(newPosition?: number): number | this {
        if (newPosition === undefined) {
            return this.positionIndex;
        }
        if (newPosition > this.limitIndex) {
            throw new IllegalArgumentException(`newPosition > limit: (${newPosition} > ${this.limitIndex})`);
        }
        if (!Number.isInteger(newPosition) || newPosition < 0) {
            throw new IllegalArgumentException(`newPosition < 0: (${newPosition} < 0)`);
        }
        this.positionIndex = newPosition;
        if (this.markIndex > newPosition) {
            this.markIndex = -1;
        }
        return this;
    }

    public limit(): number;
    /**
    Changes the limit; a position after it goes to it.
    @throws IllegalArgumentException when it is negative or after the capacity
    */
    public limit(newLimit: number): this;
    public limit(newLimit?: number): number | this {
        if (newLimit === undefined) {
            return this.limitIndex;
        }
        if (newLimit > this.capacityCount) {
            throw new IllegalArgumentException(`newLimit > capacity: (${newLimit} > ${this.capacityCount})`);
        }
        if (!Number.isInteger(newLimit) || newLimit < 0) {
            throw new IllegalArgumentException(`newLimit < 0: (${newLimit} < 0)`);
        }
        this.limitIndex = newLimit;
        if (this.positionIndex > newLimit) {
            this.positionIndex = newLimit;
        }
        if (this.markIndex > newLimit) {
            this.markIndex = -1;
        }
        return this;
    }

    /** Position 0 and limit at the capacity, to fill the buffer. */
    public clear(): this {
        this.positionIndex = 0;
        this.limitIndex = this.capacityCount;
        this.markIndex = -1;
        return this;
    }

    /** Limit at the position and position 0, to read what was written. */
    public flip(): this {
        this.limitIndex = this.positionIndex;
        this.positionIndex = 0;
        this.markIndex = -1;
        return this;
    }

    public rewind(): this {
        this.positionIndex = 0;
        this.markIndex = -1;
        return this;
    }

    public mark(): this {
        this.markIndex = this.positionIndex;
        return this;
    }

    public reset(): this {
        if (this.markIndex < 0) {
            throw new IllegalStateException("Mark has not been set");
        }
        this.positionIndex = this.markIndex;
        return this;
    }

    public remaining(): number {
        return this.limitIndex - this.positionIndex;
    }

    public hasRemaining(): boolean {
        return this.positionIndex < this.limitIndex;
    }

    /** Internal to the buffers (package-private in the JDK): the position of the mark, or -1. */
    protected markValue(): number {
        return this.markIndex;
    }
}
