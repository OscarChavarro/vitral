import type { PersistenceEvent } from "./PersistenceEvent.js";

/** Port of `vsdk.toolkit.io.PersistenceEventSink`: receives the events of a `MonitoredPersistenceElement`. */
export type PersistenceEventSink = (event: PersistenceEvent) => void;
