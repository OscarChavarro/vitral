package vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling;

import java.util.ArrayList;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.element.PlanarFace;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinFaceTable;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinGeometryNodeKind;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinGeometryTable;

/**
Ray tests of a Galerkin solve against its own data: faces of the
GalerkinFaceTable, nodes of the GalerkinGeometryTable and candidate lists of
shaft culling. They give the answers that RenderPark's face and geometry ray
tests (of the scene the tables were filled from) give on the same geometry,
in the same order, for the shadow rays of the solve: the first face hit is
returned (any hit, not the nearest one) and maximumDistance[0] becomes its
distance.

Stateless: every method is static and reads only its arguments.
*/
public final class GalerkinOccluderTest {
    // Relative margin of the bounding box of a face set made by shaft culling
    private static final double FACE_SET_RELATIVE_MARGIN = 1e-4;

    private GalerkinOccluderTest() {
    }

    /** The test of a bounding box before the faces or children inside it */
    private static boolean boundsPreTest(
        AxisAlignedBoundingBox bounds,
        Ray ray,
        double minimumDistance,
        double[] maximumDistance,
        double epsilon)
    {
        final Vector3Dd start = ray.getOrigin().add(ray.getDirection().multiply((double)minimumDistance));
        if ( !bounds.containsPointWithTolerance(start, 0.0) ) {
            final double[] tMinimum = {minimumDistance};
            final double[] tMaximum = {maximumDistance[0]};
            if ( !bounds.clipRaySegment(ray, tMinimum, tMaximum, epsilon) ) {
                return false;
            }
        }
        return true;
    }

    /**
    Whether the ray hits the face within [minimumDistance, maximumDistance[0]]
    from the sides accepted; on a hit maximumDistance[0] becomes its distance.
    An excluded face is never hit.
    */
    public static boolean faceHit(
        GalerkinFaceTable faces,
        int face,
        Ray ray,
        boolean acceptFront,
        boolean acceptBack,
        double minimumDistance,
        double[] maximumDistance,
        GalerkinRayExclusions exclusions)
    {
        if ( exclusions.excludesFace(face) ) {
            return false;
        }
        final PlanarFace.RayHit hit = new PlanarFace.RayHit();
        if ( faces.getFace(face).rayHit(
                ray.getOrigin(), ray.getDirection(), acceptFront, acceptBack, minimumDistance, maximumDistance[0], hit) ) {
            maximumDistance[0] = hit.getDistance();
            return true;
        }
        return false;
    }

    /** The first face of the node faces (a primitive node) hit from the front, or -1 */
    public static int nodeFacesFirstHit(
        GalerkinFaceTable faces,
        GalerkinGeometryTable geometries,
        int node,
        Ray ray,
        double minimumDistance,
        double[] maximumDistance,
        GalerkinRayExclusions exclusions)
    {
        for ( int k = 0; k < geometries.getNumberOfItems(node); k++ ) {
            final int face = geometries.getItem(node, k);
            if ( faceHit(faces, face, ray, true, false, minimumDistance, maximumDistance, exclusions) ) {
                return face;
            }
        }
        return -1;
    }

    /**
    As the geometry ray test of RenderPark: an aggregate or a face set is
    skipped when excluded or when the ray misses its bounding box; a mesh tests
    its faces directly
    */
    private static int nodeFirstHit(
        GalerkinFaceTable faces,
        GalerkinGeometryTable geometries,
        int node,
        Ray ray,
        double minimumDistance,
        double[] maximumDistance,
        GalerkinRayExclusions exclusions,
        double epsilon)
    {
        final GalerkinGeometryNodeKind kind = geometries.getKind(node);
        if ( kind != GalerkinGeometryNodeKind.MESH ) {
            if ( exclusions.excludesNode(node) ) {
                return -1;
            }
            if ( geometries.isBounded(node)
              && !boundsPreTest(geometries.getBounds(node), ray, minimumDistance, maximumDistance, epsilon) ) {
                return -1;
            }
        }

        if ( kind == GalerkinGeometryNodeKind.AGGREGATE ) {
            for ( int k = 0; k < geometries.getNumberOfItems(node); k++ ) {
                final int hit = nodeFirstHit(
                    faces, geometries, geometries.getItem(node, k), ray, minimumDistance, maximumDistance, exclusions, epsilon);
                if ( hit >= 0 ) {
                    return hit;
                }
            }
            return -1;
        }
        return nodeFacesFirstHit(faces, geometries, node, ray, minimumDistance, maximumDistance, exclusions);
    }

    /** The first face of the candidate list hit from the front, or -1 */
    public static int candidatesFirstHit(
        GalerkinFaceTable faces,
        GalerkinGeometryTable geometries,
        GalerkinCandidateList candidates,
        Ray ray,
        double minimumDistance,
        double[] maximumDistance,
        GalerkinRayExclusions exclusions,
        double epsilon)
    {
        for ( int i = 0; candidates != null && i < candidates.size(); i++ ) {
            if ( !candidates.isFaceSet(i) ) {
                final int hit = nodeFirstHit(
                    faces, geometries, candidates.getNode(i), ray, minimumDistance, maximumDistance, exclusions, epsilon);
                if ( hit >= 0 ) {
                    return hit;
                }
                continue;
            }

            // A face set made by shaft culling is never excluded as a whole
            if ( !boundsPreTest(candidates.getBounds(i), ray, minimumDistance, maximumDistance, epsilon) ) {
                continue;
            }
            final int hit = faceSetFirstHit(faces, candidates, i, ray, minimumDistance, maximumDistance, exclusions);
            if ( hit >= 0 ) {
                return hit;
            }
        }
        return -1;
    }

    /** The first face of a face set of the candidate list hit from the front, or -1 */
    public static int faceSetFirstHit(
        GalerkinFaceTable faces,
        GalerkinCandidateList candidates,
        int entry,
        Ray ray,
        double minimumDistance,
        double[] maximumDistance,
        GalerkinRayExclusions exclusions)
    {
        for ( int k = 0; k < candidates.getNumberOfFaces(entry); k++ ) {
            final int face = candidates.getFace(entry, k);
            if ( faceHit(faces, face, ray, true, false, minimumDistance, maximumDistance, exclusions) ) {
                return face;
            }
        }
        return -1;
    }

    /**
    The bounding box of a face set made by shaft culling: the union of the
    bounds of its faces, then enlarged by FACE_SET_RELATIVE_MARGIN (with
    epsilon as absolute floor)
    */
    public static AxisAlignedBoundingBox faceSetBounds(
        GalerkinFaceTable faces,
        ArrayList<Integer> faceList,
        double epsilon)
    {
        AxisAlignedBoundingBox faceBounds = AxisAlignedBoundingBox.empty();
        for ( int i = 0; i < faceList.size(); i++ ) {
            faceBounds = faceBounds.enclosing(faces.getBounds(faceList.get(i)));
        }
        AxisAlignedBoundingBox bounds = AxisAlignedBoundingBox.empty();
        bounds = bounds.enclosing(faceBounds);
        return bounds.expandedByRelativeMargin(FACE_SET_RELATIVE_MARGIN, epsilon);
    }
}
