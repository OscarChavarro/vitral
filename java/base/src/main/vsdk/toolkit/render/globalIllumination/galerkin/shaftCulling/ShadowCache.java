package vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling;

import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinFaceTable;

/**
The last faces (face indices of the GalerkinFaceTable) that blocked a shadow
ray of a form factor computation, tested first by the next shadow rays.
Mutable, owned by one form factor computation.
*/
public class ShadowCache {
    private static final int MAX_CACHE = 5;
    private final int[] faceCache = new int[MAX_CACHE];
    private int numberOfCachedFaces;

    /**
    Initialize/empty the shadow cache
    */
    public ShadowCache() {
        numberOfCachedFaces = 0;
        for ( int i = 0; i < MAX_CACHE; i++ ) {
            faceCache[i] = -1;
        }
    }

    /**
    The first cached face that the ray hits from the front within
    [epsilon * distance[0], distance[0]], or -1; on a hit distance[0] becomes
    its distance
    */
    /// BORROW: `rayRef`, `distanceRef`: valid during the call.
    public int cacheHit(GalerkinFaceTable faces, Ray rayRef, double[] distanceRef, GalerkinRayExclusions exclusions, double epsilon) {
        for ( int i = 0; i < numberOfCachedFaces; i++ ) {
            if ( GalerkinOccluderTest.faceHit(faces, faceCache[i], rayRef, true, false, epsilon * distanceRef[0], distanceRef, exclusions) ) {
                return faceCache[i];
            }
        }
        return -1;
    }

    /**
    Replace least recently added face
    */
    public void addToShadowCache(int face) {
        faceCache[numberOfCachedFaces % MAX_CACHE] = face;
        if ( numberOfCachedFaces < MAX_CACHE ) {
            numberOfCachedFaces++;
        }
    }
}
