import { PersistenceEvent, type PersistenceEventData } from "./PersistenceEvent.js";
import type { PersistenceEventSink } from "./PersistenceEventSink.js";

/** Where `PostMessagePersistenceEventReporter` posts: a worker's scope, a `MessagePort`... */
export interface PersistenceEventMessageTarget {
    postMessage(message: unknown): void;
}

/** The message posted for each batch of events. */
export interface PersistenceEventBatchMessage {
    readonly type: "persistenceEvents";
    readonly events: readonly PersistenceEventData[];
}

/**
Sends the events of a `MonitoredPersistenceElement` that runs in a Web
Worker to the page, in batches of plain objects (the fields of the NDJSON
format), so that a structured clone keeps them. `sink` is given to the
monitor; `flush()` posts the events not posted yet, and must be called when
the reader ends. The page rebuilds the events with `eventsOf(message)`.
*/
export class PostMessagePersistenceEventReporter {
    /// OWN: events not sent yet; released once they are sent
    private pending: PersistenceEventData[] = [];

    /** The sink to give to a `MonitoredPersistenceElement`. */
    private readonly sink: PersistenceEventSink = (event) => {
        this.pending.push(event.toJsonObject());
        if (this.pending.length >= this.batchSize) {
            this.flush();
        }
    };

    /** @param batchSize the events of each message */
    /// BORROW: `targetRef`: port or worker of the caller; must outlive this reporter
    public constructor(
        private readonly targetRef: PersistenceEventMessageTarget,
        private readonly batchSize = 1024,
    ) {}

    public flush(): void {
        if (this.pending.length === 0) {
            return;
        }
        /// OWN: released at the end of this function
        const message: PersistenceEventBatchMessage = { type: "persistenceEvents", events: this.pending };
        this.pending = [];
        this.targetRef.postMessage(message);
    }

    /** True for the messages this class posts. */
    public static isBatchMessage(message: unknown): message is PersistenceEventBatchMessage {
        return (
            typeof message === "object" &&
            message !== null &&
            (message as { type?: unknown }).type === "persistenceEvents" &&
            Array.isArray((message as { events?: unknown }).events)
        );
    }

    /** The events of a posted message. */
    /// BORROW: `messageRef`: valid during the call
    public static eventsOf(messageRef: PersistenceEventBatchMessage): PersistenceEvent[] {
        return messageRef.events.map((data) => PersistenceEvent.fromJsonObject(data));
    }

    public getSink(): PersistenceEventSink {
        return this.sink;
    }
}
