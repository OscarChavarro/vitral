package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.transport;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.ShadowRegions;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.PatchMesh;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.TriangleElement;

/**
The visibility class of a link from the shadow regions of its source
polygon on the receiver patch (doc/discontinuityMeshing.md, "Global pass"):
a receiver element without segments of that source lies in one region, the
one of its centroid: OCCLUDED in the umbra (the link carries nothing),
VISIBLE outside the penumbra (no shadow ray), PARTIAL otherwise. A receiver
still crossed by a segment of the source, a source that is not on a source
polygon of level 1, an unclassified pair, or a solve without the event
discontinuities give PARTIAL (visibility by shadow rays). The regions of a whole source
polygon hold for a source element that is a part of it. Immutable.
*/
public final class VisibilityClassifier {
    private static final double RELATIVE_TOLERANCE = 1.0e-7;
    // Source level whose shadow regions are trusted (decision 15): the
    // primary sources. The higher levels are large reflectors, often
    // touched by their occluders, and use shadow rays
    private static final int TRUSTED_LEVEL = 1;

    private final boolean withRegions;

    /** @param inWithRegions whether the discontinuity location computed shadow regions */
    public VisibilityClassifier(boolean inWithRegions) {
        withRegions = inWithRegions;
    }

    /// BORROW: `receiverRef`, `sourceRef`: valid during the call.
    public ShadowRegions.Visibility classify(TriangleElement receiverRef, TriangleElement sourceRef) {
        if ( !withRegions ) {
            return ShadowRegions.Visibility.PARTIAL;
        }
        final int sourcePolygon = sourceRef.getMesh().getSourcePolygonIndex();
        if ( sourcePolygon < 0 || sourceRef.getMesh().getSourceLevel() != TRUSTED_LEVEL ) {
            return ShadowRegions.Visibility.PARTIAL;
        }
        /// BORROW: result of `DiscontinuityTable.getRegions`; valid in this method.
        final ShadowRegions regionsRef = receiverRef.getMesh().getDiscontinuities().getRegions(sourcePolygon);
        if ( regionsRef == null ) {
            // No occluder casts a shadow of the source on the patch
            return ShadowRegions.Visibility.VISIBLE;
        }
        if ( receiverRef.hasSegmentsOf(sourcePolygon) ) {
            return ShadowRegions.Visibility.PARTIAL;
        }
        return regionsRef.classify(receiverRef.getPlaneCentroid(), RELATIVE_TOLERANCE * receiverRef.getMesh().getSize());
    }

    /**
    The visibility of the source polygon of the source patch from a point of
    the receiver patch, in the frame of the receiver, from its shadow
    regions: VISIBLE when no occluder casts a shadow of the source on the
    patch, PARTIAL on a region boundary, for an unclassified pair and for a
    source that is not a trusted primary source
    */
    /// BORROW: `receiverRef`, `sourceRef`: valid during the call.
    public static ShadowRegions.Visibility classifyPoint(PatchMesh receiverRef, PatchMesh sourceRef, Vector2Dd point) {
        final int sourcePolygon = sourceRef.getSourcePolygonIndex();
        if ( sourcePolygon < 0 || sourceRef.getSourceLevel() != TRUSTED_LEVEL ) {
            return ShadowRegions.Visibility.PARTIAL;
        }
        /// BORROW: result of `DiscontinuityTable.getRegions`; valid in this method.
        final ShadowRegions regionsRef = receiverRef.getDiscontinuities().getRegions(sourcePolygon);
        if ( regionsRef == null ) {
            return ShadowRegions.Visibility.VISIBLE;
        }
        return regionsRef.classify(point, RELATIVE_TOLERANCE * receiverRef.getSize());
    }
}
