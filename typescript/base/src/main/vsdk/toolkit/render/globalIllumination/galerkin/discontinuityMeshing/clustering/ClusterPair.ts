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

    private static appendDisjoint(receiver: ClusterEndpoint, source: ClusterEndpoint, output: ClusterPair[]): void {
        if (receiver.getLastFace() < source.getFirstFace() || source.getLastFace() < receiver.getFirstFace()) {
            output.push(new ClusterPair(receiver, source));
            return;
        }
        // Both endpoints are triangles on the same patch: phase 1 excludes them.
        if (receiver.getTriangle() !== null && source.getTriangle() !== null) {
            return;
        }
        if (receiver.getCluster() !== null) {
            for (let i = 0; i < receiver.getNumberOfChildren(); i++) {
                ClusterPair.appendDisjoint(receiver.getChild(i), source, output);
            }
        } else {
            for (let i = 0; i < source.getNumberOfChildren(); i++) {
                ClusterPair.appendDisjoint(receiver, source.getChild(i), output);
            }
        }
    }

    public static buildInitial(root: ClusterNode | null, output: ClusterPair[]): void {
        output.length = 0;
        if (root !== null) {
            ClusterPair.appendDisjoint(new ClusterEndpoint(root), new ClusterEndpoint(root), output);
        }
    }
}
