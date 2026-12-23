import type { GalerkinVisibilityQuery } from "../../shaftCulling/GalerkinVisibilityQuery.js";
import type { WorkerScratch } from "../solver/WorkerScratch.js";
import type { ClusterPair } from "./ClusterPair.js";
import { ClusterTransport } from "./ClusterTransport.js";

/** A directed pair and its fixed geometry/visibility samples. Immutable once built. */
export class ClusterLink {
    private readonly pair: ClusterPair;
    private readonly transport: ClusterTransport;

    public constructor(
        inPair: ClusterPair,
        visibilityQuery: GalerkinVisibilityQuery,
        scratch: WorkerScratch,
        epsilon: number,
    ) {
        this.pair = inPair;
        this.transport = new ClusterTransport();
        this.transport.evaluate(this.pair, visibilityQuery, scratch, epsilon);
    }

    public getPair(): ClusterPair {
        return this.pair;
    }

    public getTransport(): ClusterTransport {
        return this.transport;
    }
}
