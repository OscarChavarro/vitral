import { ClusterEndpoint } from "./ClusterEndpoint.js";
import type { ClusterNode } from "./ClusterNode.js";

/** A directed pair and the deterministic non-overlapping initial frontier. Immutable. */
export class ClusterPair {
    private readonly receiver: ClusterEndpoint;
    private readonly source: ClusterEndpoint;

    public constructor(
        inReceiver: ClusterEndpoint = new ClusterEndpoint(),
        inSource: ClusterEndpoint = new ClusterEndpoint(),
    ) {
        this.receiver = inReceiver;
        this.source = inSource;
    }

    public getReceiver(): ClusterEndpoint {
        return this.receiver;
    }

    public getSource(): ClusterEndpoint {
        return this.source;
    }

    /// BORROW: `outputRef`: valid during the call
    private static appendDisjoint(receiver: ClusterEndpoint, source: ClusterEndpoint, outputRef: ClusterPair[]): void {
        if (receiver.getLastFace() < source.getFirstFace() || source.getLastFace() < receiver.getFirstFace()) {
            outputRef.push(new ClusterPair(receiver, source));
            return;
        }
        // Both endpoints are triangles on the same patch: phase 1 excludes them.
        if (receiver.getTriangle() !== null && source.getTriangle() !== null) {
            return;
        }
        if (receiver.getCluster() !== null) {
            for (let i = 0; i < receiver.getNumberOfChildren(); i++) {
                ClusterPair.appendDisjoint(receiver.getChild(i), source, outputRef);
            }
        } else {
            for (let i = 0; i < source.getNumberOfChildren(); i++) {
                ClusterPair.appendDisjoint(receiver, source.getChild(i), outputRef);
            }
        }
    }

    /// ARENA: `rootRef`: node of the `ClusterHierarchy` of the solver; released with the hierarchy
    /// BORROW: `outputRef`: valid during the call
    public static buildInitial(rootRef: ClusterNode | null, outputRef: ClusterPair[]): void {
        outputRef.length = 0;
        if (rootRef !== null) {
            ClusterPair.appendDisjoint(new ClusterEndpoint(rootRef), new ClusterEndpoint(rootRef), outputRef);
        }
    }
}
