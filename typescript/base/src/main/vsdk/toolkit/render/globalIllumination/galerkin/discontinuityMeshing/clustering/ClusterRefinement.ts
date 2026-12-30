import { Vector3Dd } from "../../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { ClusterEndpoint } from "./ClusterEndpoint.js";
import type { ClusterPair } from "./ClusterPair.js";
import type { ClusterTransport } from "./ClusterTransport.js";

/** Refinement choice for a link with at least one cluster endpoint. */
export class ClusterRefinement {
    private constructor() {}

    private static areaOf(e: ClusterEndpoint): number {
        /// ARENA: result of `ClusterEndpoint.getCluster`; valid in this function
        const clusterRef = e.getCluster();
        return clusterRef !== null ? clusterRef.getArea() : e.getTriangle()!.getArea();
    }

    private static canSplit(e: ClusterEndpoint, minimumArea: number): boolean {
        if (e.getCluster() !== null) {
            return e.getNumberOfChildren() > 0;
        }
        /// ARENA: result of `ClusterEndpoint.getTriangle`; valid in this function
        const triangleRef = e.getTriangle()!;
        return !triangleRef.isLeaf() || triangleRef.getArea() > minimumArea;
    }

    /**
    Whether the error of the link may be due to a shadow boundary that the
    discontinuity location has found on the receiver: the source holds a patch on
    a source polygon (or, for a triangle, is on one) and the receiver holds
    segments of it (or contact lines)
    */
    private static relevantDiscontinuities(receiver: ClusterEndpoint, source: ClusterEndpoint): boolean {
        /// ARENA: result of `ClusterEndpoint.getCluster`; valid in this function
        const receiverClusterRef = receiver.getCluster();
        /// ARENA: result of `ClusterEndpoint.getCluster`; valid in this function
        const sourceClusterRef = source.getCluster();
        if (sourceClusterRef !== null) {
            if (!sourceClusterRef.containsSourcePolygon()) {
                return false;
            }
            return receiverClusterRef !== null
                ? receiverClusterRef.hasDiscontinuities()
                : receiver.getTriangle()!.getNumberOfSegments() > 0;
        }
        const sourcePolygon = source.getTriangle()!.getMesh().getSourcePolygonIndex();
        if (sourcePolygon < 0) {
            return false;
        }
        return receiverClusterRef !== null
            ? receiverClusterRef.hasDiscontinuities()
            : receiver.getTriangle()!.hasRelevantSegments(sourcePolygon);
    }

    private static boxesOverlap(a: ClusterEndpoint, b: ClusterEndpoint): boolean {
        /// BORROW: references to the parameters; valid in this function
        const endpointsRef = [a, b];
        const mins: Vector3Dd[] = [new Vector3Dd(), new Vector3Dd()];
        const maxs: Vector3Dd[] = [new Vector3Dd(), new Vector3Dd()];
        for (let e = 0; e < 2; e++) {
            /// BORROW: result of `ClusterEndpoint.getCluster`; valid in this function
            const nodeRef = endpointsRef[e]!.getCluster();
            if (nodeRef !== null) {
                if (!nodeRef.hasBoundingBox()) {
                    return false;
                }
                mins[e] = nodeRef.getMinimum();
                maxs[e] = nodeRef.getMaximum();
            } else {
                /// BORROW: result of `ClusterEndpoint.getTriangle`; valid in this function
                const tRef = endpointsRef[e]!.getTriangle()!;
                const lo = [0.0, 0.0, 0.0];
                const hi = [0.0, 0.0, 0.0];
                for (let k = 0; k < 3; k++) {
                    lo[k] = hi[k] = tRef.getSpaceVertex(0).component(k);
                }
                for (let v = 1; v < 3; v++) {
                    for (let k = 0; k < 3; k++) {
                        const x = tRef.getSpaceVertex(v).component(k);
                        if (x < lo[k]!) {
                            lo[k] = x;
                        }
                        if (x > hi[k]!) {
                            hi[k] = x;
                        }
                    }
                }
                mins[e] = new Vector3Dd(lo[0]!, lo[1]!, lo[2]!);
                maxs[e] = new Vector3Dd(hi[0]!, hi[1]!, hi[2]!);
            }
        }
        const amin = mins[0]!;
        const amax = maxs[0]!;
        const bmin = mins[1]!;
        const bmax = maxs[1]!;
        for (let k = 0; k < 3; k++) {
            if (amax.component(k) < bmin.component(k) || bmax.component(k) < amin.component(k)) {
                return false;
            }
        }
        return true;
    }

    /**
    Refinement of a link with a cluster endpoint, as hierarchical radiosity with
    clustering ([SILL1995a]): structural splits first (overlapping endpoints),
    then the error estimate decides. A sampled transport of zero gives a zero
    estimate, and the link is kept: the sampled extrema are an estimate, not a
    mathematical bound (doc/discontinuityMeshing.md, decision 14). When the
    estimate is too large and the receiver holds discontinuities relevant to the
    source, the endpoints are split towards triangles, so that the triangle
    links can use the shadow regions and the discontinuity split
    */
    public static decide(
        pair: ClusterPair,
        transport: ClusterTransport,
        minimumArea: number,
        thresholdNumerator: number,
    ): ClusterRefinement.Decision {
        const receiver = pair.getReceiver();
        const source = pair.getSource();
        const receiverArea = ClusterRefinement.areaOf(receiver);
        if (receiverArea <= 0.0 || ClusterRefinement.areaOf(source) <= 0.0) {
            return ClusterRefinement.Decision.KEEP;
        }
        const receiverCluster = receiver.getCluster() !== null && ClusterRefinement.canSplit(receiver, minimumArea);
        const sourceCluster = source.getCluster() !== null && ClusterRefinement.canSplit(source, minimumArea);
        if (transport.hasCoincidentSamples() || ClusterRefinement.boxesOverlap(receiver, source)) {
            if (receiverCluster) {
                return ClusterRefinement.Decision.SPLIT_RECEIVER;
            }
            if (sourceCluster) {
                return ClusterRefinement.Decision.SPLIT_SOURCE;
            }
        }
        if (transport.estimateError(pair).maximumComponent() <= thresholdNumerator / (Math.PI * receiverArea)) {
            return ClusterRefinement.Decision.KEEP;
        }
        if (ClusterRefinement.relevantDiscontinuities(receiver, source)) {
            if (sourceCluster) {
                return ClusterRefinement.Decision.SPLIT_SOURCE;
            }
            if (receiverCluster) {
                return ClusterRefinement.Decision.SPLIT_RECEIVER;
            }
            if (receiver.getTriangle() !== null && ClusterRefinement.canSplit(receiver, minimumArea)) {
                return ClusterRefinement.Decision.SPLIT_RECEIVER;
            }
        }
        const splitReceiver = ClusterRefinement.canSplit(receiver, minimumArea);
        const splitSource = ClusterRefinement.canSplit(source, minimumArea);
        if (splitReceiver && (!splitSource || receiverArea >= ClusterRefinement.areaOf(source))) {
            return ClusterRefinement.Decision.SPLIT_RECEIVER;
        }
        if (splitSource) {
            return ClusterRefinement.Decision.SPLIT_SOURCE;
        }
        return ClusterRefinement.Decision.KEEP;
    }
}

export namespace ClusterRefinement {
    export enum Decision {
        KEEP,
        SPLIT_RECEIVER,
        SPLIT_SOURCE,
    }
}
