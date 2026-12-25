import type { GalerkinVisibilityQuery } from "../../shaftCulling/GalerkinVisibilityQuery.js";
import type { WorkerScratch } from "../solver/WorkerScratch.js";
import type { ClusterPair } from "./ClusterPair.js";
import { ClusterTransport } from "./ClusterTransport.js";

/** A directed pair and its fixed geometry/visibility samples. Immutable once built. */
export class ClusterLink {
    private readonly pair: ClusterPair;
    private readonly transport: ClusterTransport;

    /// BORROW: `visibilityQueryRef`, `scratchRef`: valid during the call
    public constructor(
        inPair: ClusterPair,
        visibilityQueryRef: GalerkinVisibilityQuery,
        scratchRef: WorkerScratch,
        epsilon: number,
    ) {
        this.pair = inPair;
        this.transport = new ClusterTransport();
        this.transport.evaluate(this.pair, visibilityQueryRef, scratchRef, epsilon);
    }

    public getPair(): ClusterPair {
        return this.pair;
    }

    public getTransport(): ClusterTransport {
        return this.transport;
    }
}
