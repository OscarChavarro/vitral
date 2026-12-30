package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.clustering;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.TriangleElement;

/** Refinement choice for a link with at least one cluster endpoint. Stateless. */
public final class ClusterRefinement {
    public enum Decision { KEEP, SPLIT_RECEIVER, SPLIT_SOURCE }

    private ClusterRefinement() {
    }

    private static double areaOf(ClusterEndpoint e) {
        return e.getCluster() != null ? e.getCluster().getArea() : e.getTriangle().getArea();
    }

    private static boolean canSplit(ClusterEndpoint e, double minimumArea) {
        return e.getCluster() != null ? e.getNumberOfChildren() > 0
            : (!e.getTriangle().isLeaf() || e.getTriangle().getArea() > minimumArea);
    }

    /**
    Whether the error of the link may be due to a shadow boundary that the
    discontinuity location has found on the receiver: the source holds a patch on
    a source polygon (or, for a triangle, is on one) and the receiver holds
    segments of it (or contact lines)
    */
    private static boolean relevantDiscontinuities(ClusterEndpoint receiver, ClusterEndpoint source) {
        if ( source.getCluster() != null ) {
            if ( !source.getCluster().containsSourcePolygon() ) {
                return false;
            }
            return receiver.getCluster() != null ? receiver.getCluster().hasDiscontinuities()
                : receiver.getTriangle().getNumberOfSegments() > 0;
        }
        final int sourcePolygon = source.getTriangle().getMesh().getSourcePolygonIndex();
        if ( sourcePolygon < 0 ) {
            return false;
        }
        return receiver.getCluster() != null ? receiver.getCluster().hasDiscontinuities()
            : receiver.getTriangle().hasRelevantSegments(sourcePolygon);
    }

    private static boolean boxesOverlap(ClusterEndpoint a, ClusterEndpoint b) {
        /// BORROW: the parameters; valid in this method.
        final ClusterEndpoint[] endpointsRef = {a, b};
        /// BORROW: local boxes; valid in this method.
        final Vector3Dd[] minsRef = new Vector3Dd[2];
        /// BORROW: local boxes; valid in this method.
        final Vector3Dd[] maxsRef = new Vector3Dd[2];
        for ( int e = 0; e < 2; e++ ) {
            if ( endpointsRef[e].getCluster() != null ) {
                /// BORROW: result of `ClusterEndpoint.getCluster`; valid in this method.
                final ClusterNode nodeRef = endpointsRef[e].getCluster();
                if ( !nodeRef.hasBoundingBox() ) {
                    return false;
                }
                minsRef[e] = nodeRef.getMinimum();
                maxsRef[e] = nodeRef.getMaximum();
            }
            else {
                /// BORROW: result of `ClusterEndpoint.getTriangle`; valid in this method.
                final TriangleElement tRef = endpointsRef[e].getTriangle();
                final double[] lo = new double[3];
                final double[] hi = new double[3];
                for ( int k = 0; k < 3; k++ ) {
                    lo[k] = tRef.getSpaceVertex(0).component(k);
                    hi[k] = lo[k];
                }
                for ( int v = 1; v < 3; v++ ) {
                    for ( int k = 0; k < 3; k++ ) {
                        final double x = tRef.getSpaceVertex(v).component(k);
                        if ( x < lo[k] ) {
                            lo[k] = x;
                        }
                        if ( x > hi[k] ) {
                            hi[k] = x;
                        }
                    }
                }
                minsRef[e] = new Vector3Dd(lo[0], lo[1], lo[2]);
                maxsRef[e] = new Vector3Dd(hi[0], hi[1], hi[2]);
            }
        }
        for ( int k = 0; k < 3; k++ ) {
            if ( maxsRef[0].component(k) < minsRef[1].component(k) || maxsRef[1].component(k) < minsRef[0].component(k) ) {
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
    public static Decision decide(ClusterPair pair, ClusterTransport transport,
        double minimumArea, double thresholdNumerator) {
        final ClusterEndpoint receiver = pair.getReceiver();
        final ClusterEndpoint source = pair.getSource();
        final double receiverArea = areaOf(receiver);
        if ( receiverArea <= 0.0 || areaOf(source) <= 0.0 ) {
            return Decision.KEEP;
        }
        final boolean receiverCluster = receiver.getCluster() != null && canSplit(receiver, minimumArea);
        final boolean sourceCluster = source.getCluster() != null && canSplit(source, minimumArea);
        if ( transport.hasCoincidentSamples() || boxesOverlap(receiver, source) ) {
            if ( receiverCluster ) {
                return Decision.SPLIT_RECEIVER;
            }
            if ( sourceCluster ) {
                return Decision.SPLIT_SOURCE;
            }
        }
        if ( transport.estimateError(pair).maximumComponent() <= thresholdNumerator / (Math.PI * receiverArea) ) {
            return Decision.KEEP;
        }
        if ( relevantDiscontinuities(receiver, source) ) {
            if ( sourceCluster ) {
                return Decision.SPLIT_SOURCE;
            }
            if ( receiverCluster ) {
                return Decision.SPLIT_RECEIVER;
            }
            if ( receiver.getTriangle() != null && canSplit(receiver, minimumArea) ) {
                return Decision.SPLIT_RECEIVER;
            }
        }
        final boolean splitReceiver = canSplit(receiver, minimumArea);
        final boolean splitSource = canSplit(source, minimumArea);
        if ( splitReceiver && (!splitSource || receiverArea >= areaOf(source)) ) {
            return Decision.SPLIT_RECEIVER;
        }
        if ( splitSource ) {
            return Decision.SPLIT_SOURCE;
        }
        return Decision.KEEP;
    }
}
