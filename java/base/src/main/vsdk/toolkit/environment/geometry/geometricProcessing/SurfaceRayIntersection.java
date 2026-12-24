package vsdk.toolkit.environment.geometry.geometricProcessing;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.RayQueryWorkspace;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.surface.FunctionalExplicitSurface;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMeshGroup;
import vsdk.toolkit.environment.geometry.volume.Box;

public class SurfaceRayIntersection {
    public static boolean doIntersectionFirstHit(Geometry geometry, Ray inRay, RayHit outHit)
    {
        return doIntersectionFirstHit(geometry, inRay, outHit, null);
    }

    /**
    The query with the scratch of the calling thread (see
    `Geometry.doIntersectionFirstHit(Ray, RayHit, RayQueryWorkspace)`).
    @param workspace scratch of the calling thread, or null
    */
    public static boolean doIntersectionFirstHit(Geometry geometry, Ray inRay,
        RayHit outHit, RayQueryWorkspace workspace)
    {
        return doIntersectionFirstHit(geometry, testsBounds(geometry), inRay, outHit, workspace);
    }

    /** Whether the query of a geometry starts with a test of its box */
    public static boolean testsBounds(Geometry geometry)
    {
        return geometry instanceof TriangleMesh ||
            geometry instanceof TriangleMeshGroup ||
            geometry instanceof FunctionalExplicitSurface;
    }

    /** The query with the answer of `testsBounds`, that the caller keeps */
    public static boolean doIntersectionFirstHit(Geometry geometry, boolean withBoundsTest,
        Ray inRay, RayHit outHit, RayQueryWorkspace workspace)
    {
        if ( geometry == null || (withBoundsTest && !rayIntersectsGeometryBounds(geometry, inRay)) ) {
            return false;
        }
        return geometry.doIntersectionFirstHit(inRay, outHit, workspace);
    }

    private static boolean rayIntersectsGeometryBounds(Geometry geometry, Ray inRay)
    {
        // Meshes with a prepared acceleration structure keep their bounds;
        // getMinMax() walks every vertex, on every ray.
        double[] prepared = new double[6];
        final boolean usePrepared =
            (geometry instanceof TriangleMesh mesh && mesh.getPreparedMinMax(prepared)) ||
            (geometry instanceof TriangleMeshGroup group && group.getPreparedMinMax(prepared));
        double[] mm = usePrepared ? prepared : geometry.getMinMax();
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
