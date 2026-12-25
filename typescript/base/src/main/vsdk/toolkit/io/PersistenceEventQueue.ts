import type { PersistenceEvent } from "./PersistenceEvent.js";
import type { PersistenceEventSink } from "./PersistenceEventSink.js";

/**
The TypeScript counterpart of Java's `QueuePersistenceEventSink`: a buffer
of `PersistenceEvent`s between the code that reads a file, through a
`MonitoredPersistenceElement`, and the code that uses its events.

`sink` is given to the monitor. Events are taken out either all at once,
with `drain()`, or one by one with `for await`, which waits for new events
until `close()`. JavaScript runs one thread per realm, so no locks are
needed; a reader in a Web Worker sends its events to the page with a
`PostMessagePersistenceEventReporter` instead.
*/
export class PersistenceEventQueue implements AsyncIterable<PersistenceEvent> {
    private events: PersistenceEvent[] = [];
    private closed = false;
    private wake: (() => void) | null = null;

    /** The sink to give to a `MonitoredPersistenceElement`. */
    private readonly sink: PersistenceEventSink = (event) => {
        this.events.push(event);
        this.notify();
    };

    private notify(): void {
        const wake = this.wake;
        this.wake = null;
        wake?.();
    }

    /** The events received since the last drain, in their order. */
    public drain(): PersistenceEvent[] {
        const events = this.events;
        this.events = [];
        return events;
    }

    public size(): number {
        return this.events.length;
    }

    /** Ends the iterations once they have given the events left. */
    public close(): void {
        this.closed = true;
        this.notify();
    }

    public async *[Symbol.asyncIterator](): AsyncIterator<PersistenceEvent> {
        for (;;) {
            if (this.events.length > 0) {
                yield* this.drain();
                continue;
            }
            if (this.closed) {
                return;
            }
            await new Promise<void>((resolve) => {
                this.wake = resolve;
            });
        }
    }

    public getSink(): PersistenceEventSink {
        return this.sink;
    }
}
