package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.transport;

import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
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

    public ShadowRegions.Visibility classify(TriangleElement receiver, TriangleElement source) {
        if ( !withRegions ) {
            return ShadowRegions.Visibility.PARTIAL;
        }
        final int sourcePolygon = source.getMesh().getSourcePolygonIndex();
        if ( sourcePolygon < 0 || source.getMesh().getSourceLevel() != TRUSTED_LEVEL ) {
            return ShadowRegions.Visibility.PARTIAL;
        }
        final ShadowRegions regions = receiver.getMesh().getDiscontinuities().getRegions(sourcePolygon);
        if ( regions == null ) {
            // No occluder casts a shadow of the source on the patch
            return ShadowRegions.Visibility.VISIBLE;
        }
        if ( receiver.hasSegmentsOf(sourcePolygon) ) {
            return ShadowRegions.Visibility.PARTIAL;
        }
        return regions.classify(receiver.getPlaneCentroid(), RELATIVE_TOLERANCE * receiver.getMesh().getSize());
    }

    /**
    The visibility of the source polygon of the source patch from a point of
    the receiver patch, in the frame of the receiver, from its shadow
    regions: VISIBLE when no occluder casts a shadow of the source on the
    patch, PARTIAL on a region boundary, for an unclassified pair and for a
    source that is not a trusted primary source
    */
    public static ShadowRegions.Visibility classifyPoint(PatchMesh receiver, PatchMesh source, Vector2Dd point) {
        final int sourcePolygon = source.getSourcePolygonIndex();
        if ( sourcePolygon < 0 || source.getSourceLevel() != TRUSTED_LEVEL ) {
            return ShadowRegions.Visibility.PARTIAL;
        }
        final ShadowRegions regions = receiver.getDiscontinuities().getRegions(sourcePolygon);
        if ( regions == null ) {
            return ShadowRegions.Visibility.VISIBLE;
        }
        return regions.classify(point, RELATIVE_TOLERANCE * receiver.getSize());
    }
}
