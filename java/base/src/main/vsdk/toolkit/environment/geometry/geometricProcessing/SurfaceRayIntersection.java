package vsdk.toolkit.environment.geometry.geometricProcessing;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.RayQueryWorkspace;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.surface.FunctionalExplicitSurface;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMeshGroup;
import vsdk.toolkit.environment.geometry.volume.Box;

public class SurfaceRayIntersection {
    /// BORROW: `geometryRef`, `outHitRef`: valid during the call.
    public static boolean doIntersectionFirstHit(Geometry geometryRef, Ray inRay, RayHit outHitRef)
    {
        return doIntersectionFirstHit(geometryRef, inRay, outHitRef, null);
    }

    /**
    The query with the scratch of the calling thread (see
    `Geometry.doIntersectionFirstHit(Ray, RayHit, RayQueryWorkspace)`).
    @param workspaceRef scratch of the calling thread, or null
    */
    /// BORROW: `geometryRef`, `outHitRef`: valid during the call.
    /// BORROW: `workspaceRef`: kept in attribute `workspaceRef` (see its owner).
    public static boolean doIntersectionFirstHit(Geometry geometryRef, Ray inRay,
        RayHit outHitRef, RayQueryWorkspace workspaceRef)
    {
        return doIntersectionFirstHit(geometryRef, testsBounds(geometryRef), inRay, outHitRef, workspaceRef);
    }

    /** Whether the query of a geometry starts with a test of its box */
    /// BORROW: `geometryRef`: valid during the call.
    public static boolean testsBounds(Geometry geometryRef)
    {
        return geometryRef instanceof TriangleMesh ||
            geometryRef instanceof TriangleMeshGroup ||
            geometryRef instanceof FunctionalExplicitSurface;
    }

    /** The query with the answer of `testsBounds`, that the caller keeps */
    /// BORROW: `geometryRef`, `outHitRef`: valid during the call.
    /// BORROW: `workspaceRef`: kept in attribute `workspaceRef` (see its owner).
    public static boolean doIntersectionFirstHit(Geometry geometryRef, boolean withBoundsTest,
        Ray inRay, RayHit outHitRef, RayQueryWorkspace workspaceRef)
    {
        if ( geometryRef == null || (withBoundsTest && !rayIntersectsGeometryBounds(geometryRef, inRay)) ) {
            return false;
        }
        return geometryRef.doIntersectionFirstHit(inRay, outHitRef, workspaceRef);
    }

    /// BORROW: `geometryRef`: valid during the call.
    private static boolean rayIntersectsGeometryBounds(Geometry geometryRef, Ray inRay)
    {
        // Meshes with a prepared acceleration structure keep their bounds;
        // getMinMax() walks every vertex, on every ray.
        double[] prepared = new double[6];
        final boolean usePrepared =
            /// BORROW: `meshRef`: parameter `geometryRef`; valid in this method.
            (geometryRef instanceof TriangleMesh meshRef && meshRef.getPreparedMinMax(prepared)) ||
            /// BORROW: `groupRef`: parameter `geometryRef`; valid in this method.
            (geometryRef instanceof TriangleMeshGroup groupRef && groupRef.getPreparedMinMax(prepared));
        /// OWN: released here only when `usePrepared` is false; otherwise it is the local array
        /// `prepared`.
        double[] mm = usePrepared ? prepared : geometryRef.getMinMax();
        Vector3Dd size = new Vector3Dd(mm[3]-mm[0], mm[4]-mm[1], mm[5]-mm[2]);
        Vector3Dd center = new Vector3Dd(
            (mm[3]+mm[0])/2,
            (mm[4]+mm[1])/2,
            (mm[5]+mm[2])/2
        );
        Box boundingVolume = new Box(size);
        Ray localRay = new Ray(
            inRay.getOrigin().subtract(center),
            inRay.getDirection(),
            inRay.getT()
        );
        return boundingVolume.doIntersectionFirstHit(localRay, null);
    }
}
