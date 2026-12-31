import { IllegalStateException } from "../../lang/IllegalStateException.js";
import { IntConsumer } from "../function/IntConsumer.js";

/**
Emulation of `java.util.stream.IntStream`: the part that makes the loops, i.e.
`IntStream.range(0, n).parallel().forEach((i) => ...)`.

A parallel loop runs in the calling thread, in order, as the ones of the other
ports without threads: a function can not be sent to a worker of JavaScript,
which has a memory of its own. For parallel work use `BrowserWorkerExecutor` or
`NodeWorkerExecutor`. As in Java, the callers must not depend on the order of
the calls of a parallel loop, and a stream is used once.
*/
export class IntStream {
    private parallelMode = false;
    private linked = false;

    private constructor(
        private readonly start: number,
        private readonly end: number,
    ) {}

    /** @return the numbers from `startInclusive` to `endExclusive` - 1, none when it is not greater */
    /// OWN (return): new object; the caller owns it
    public static range(startInclusive: number, endExclusive: number): IntStream {
        return new IntStream(startInclusive, endExclusive);
    }

    /// BORROW (return): this object
    public parallel(): IntStream {
        this.parallelMode = true;
        return this;
    }

    /// BORROW (return): this object
    public sequential(): IntStream {
        this.parallelMode = false;
        return this;
    }

    public isParallel(): boolean {
        return this.parallelMode;
    }

    /**
    Calls the action with each number.
    @param action a function, or an object with the method `accept`
    @throws NullPointerException when the action is null
    @throws IllegalStateException if the stream was already used
    */
    /// BORROW: `action`: valid during the call
    public forEach(action: ((value: number) => void) | { accept(value: number): void }): void {
        const consumer = IntConsumer.of(action);
        if (this.linked) {
            throw new IllegalStateException("stream has already been operated upon or closed");
        }
        this.linked = true;
        for (let i = this.start; i < this.end; i++) {
            consumer.accept(i);
        }
    }
}
