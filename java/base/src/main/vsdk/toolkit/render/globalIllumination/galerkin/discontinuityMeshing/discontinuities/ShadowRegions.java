package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.geometry.PlanarClipping;

/**
The umbra and the penumbra of one source polygon on one patch, in the frame
of the patch and clipped to it (doc/discontinuityMeshing.md, step 3 of the
location). Outside both, the whole source is visible. An unclassified pair
(a Weiler-Atherton clip was abandoned) has no regions: its elements are
always partially visible. Owns its polygons. Immutable once built.
*/
public final class ShadowRegions {
    /** The visibility of the source from a point or a region of the patch */
    public enum Visibility {
        VISIBLE,
        PARTIAL,
        OCCLUDED
    }

    private final boolean classified;
    /// OWN: part of this object; released with it.
    private final Polygon2D umbra; // null when unclassified
    /// OWN: part of this object; released with it.
    private final Polygon2D penumbra; // null when unclassified

    /** Unclassified regions */
    public ShadowRegions() {
        classified = false;
        umbra = null;
        penumbra = null;
    }

    /** Takes the polygons */
    /// OWN: `inUmbra`, `inPenumbra`: ownership passes to this object; released with it.
    public ShadowRegions(Polygon2D inUmbra, Polygon2D inPenumbra) {
        classified = true;
        umbra = inUmbra;
        penumbra = inPenumbra;
    }

    public boolean isClassified() {
        return classified;
    }

    /// BORROW (return): attribute `umbra`.
    public Polygon2D getUmbra() {
        return umbra;
    }

    /// BORROW (return): attribute `penumbra`.
    public Polygon2D getPenumbra() {
        return penumbra;
    }

    /** The visibility at a point of the frame of the patch: PARTIAL also on a region boundary */
    public Visibility classify(Vector2Dd point, double tolerance) {
        if ( !classified ) {
            return Visibility.PARTIAL;
        }
        final int inUmbra = PlanarClipping.classifyPoint(umbra, point, tolerance);
        if ( inUmbra > 0 ) {
            return Visibility.OCCLUDED;
        }
        if ( inUmbra == 0 ) {
            return Visibility.PARTIAL;
        }
        return PlanarClipping.classifyPoint(penumbra, point, tolerance) < 0 ? Visibility.VISIBLE : Visibility.PARTIAL;
    }
}
