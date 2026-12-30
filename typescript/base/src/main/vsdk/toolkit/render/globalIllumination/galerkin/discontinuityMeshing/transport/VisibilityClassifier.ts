import type { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import { ShadowRegions } from "../discontinuities/ShadowRegions.js";
import type { PatchMesh } from "../hierarchy/PatchMesh.js";
import type { TriangleElement } from "../hierarchy/TriangleElement.js";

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
export class VisibilityClassifier {
    private static readonly RELATIVE_TOLERANCE = 1.0e-7;
    // Source level whose shadow regions are trusted (decision 15): the
    // primary sources. The higher levels are large reflectors, often
    // touched by their occluders, and use shadow rays
    private static readonly TRUSTED_LEVEL = 1;

    private readonly withRegions: boolean;

    /** @param inWithRegions whether the discontinuity location computed shadow regions */
    public constructor(inWithRegions: boolean) {
        this.withRegions = inWithRegions;
    }

    /// BORROW: `receiverRef`, `sourceRef`: valid during the call
    public classify(receiverRef: TriangleElement, sourceRef: TriangleElement): ShadowRegions.Visibility {
        if (!this.withRegions) {
            return ShadowRegions.Visibility.PARTIAL;
        }
        const sourcePolygon = sourceRef.getMesh().getSourcePolygonIndex();
        if (sourcePolygon < 0 || sourceRef.getMesh().getSourceLevel() !== VisibilityClassifier.TRUSTED_LEVEL) {
            return ShadowRegions.Visibility.PARTIAL;
        }
        /// BORROW: result of `DiscontinuityTable.getRegions`; valid in this function
        const regionsRef = receiverRef.getMesh().getDiscontinuities().getRegions(sourcePolygon);
        if (regionsRef === null) {
            // No occluder casts a shadow of the source on the patch
            return ShadowRegions.Visibility.VISIBLE;
        }
        if (receiverRef.hasSegmentsOf(sourcePolygon)) {
            return ShadowRegions.Visibility.PARTIAL;
        }
        return regionsRef.classify(
            receiverRef.getPlaneCentroid(),
            VisibilityClassifier.RELATIVE_TOLERANCE * receiverRef.getMesh().getSize(),
        );
    }

    /**
    The visibility of the source polygon of the source patch from a point of
    the receiver patch, in the frame of the receiver, from its shadow
    regions: VISIBLE when no occluder casts a shadow of the source on the
    patch, PARTIAL on a region boundary, for an unclassified pair and for a
    source that is not a trusted primary source
    */
    /// BORROW: `receiverRef`, `sourceRef`: valid during the call
    public static classifyPoint(
        receiverRef: PatchMesh,
        sourceRef: PatchMesh,
        point: Vector2Dd,
    ): ShadowRegions.Visibility {
        const sourcePolygon = sourceRef.getSourcePolygonIndex();
        if (sourcePolygon < 0 || sourceRef.getSourceLevel() !== VisibilityClassifier.TRUSTED_LEVEL) {
            return ShadowRegions.Visibility.PARTIAL;
        }
        /// BORROW: result of `DiscontinuityTable.getRegions`; valid in this function
        const regionsRef = receiverRef.getDiscontinuities().getRegions(sourcePolygon);
        if (regionsRef === null) {
            return ShadowRegions.Visibility.VISIBLE;
        }
        return regionsRef.classify(point, VisibilityClassifier.RELATIVE_TOLERANCE * receiverRef.getSize());
    }
}
