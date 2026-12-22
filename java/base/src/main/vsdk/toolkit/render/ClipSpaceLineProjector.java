package vsdk.toolkit.render;

import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.linealAlgebra.Vector4Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.media.calligraphic.Calligraphic2DBuffer;

/**
Projects 3D segments to the 2D normalized device coordinates of a camera, as
the geometric stage of a graphics pipeline does before rasterization
[FOLE1992].6: points are transformed by the projection matrix of the camera
(view and view volume), segments are clipped in homogeneous coordinates
against the six planes `-w <= x, y, z <= w` and the perspective division gives
the 2D coordinates.

Clipping in homogeneous space (instead of the canonical perspective volume of
`WireframeRenderer`) works the same for perspective and orthogonal cameras,
and is the same scheme used by `HiddenLineRenderer` to project its lines, so
wireframes and hidden line drawings of a view match (see
`HomogeneousClipper`).
*/
public class ClipSpaceLineProjector
{
    private final Matrix4x4d projection;

    /**
    @param camera camera whose view is projected; its viewport size must be
    already updated (it gives the aspect ratio)
    */
    public ClipSpaceLineProjector(Camera camera)
    {
        projection = camera.calculateProjectionMatrix();
    }

    /**
    Projects a segment given in world coordinates.
    @param out buffer receiving the projected segment, if any part of it is
    inside the view volume
    @param p0 first end point
    @param p1 second end point
    @return true if a segment was added
    */
    public boolean addSegment(Calligraphic2DBuffer out, Vector3Dd p0, Vector3Dd p1)
    {
        Vector4Dd[] clipped = HomogeneousClipper.clipSegment(
            projection.multiply(new Vector4Dd(p0)),
            projection.multiply(new Vector4Dd(p1)));
        if ( clipped == null ) {
            return false;
        }
        Vector4Dd ndc0 = clipped[0].dividedByW();
        Vector4Dd ndc1 = clipped[1].dividedByW();
        out.add2DLine(ndc0.x(), ndc0.y(), ndc1.x(), ndc1.y());
        return true;
    }

    /**
    Projects a segment given in the coordinates of an object.
    @param out buffer receiving the projected segment
    @param transform transformation from object to world coordinates
    @param p0 first end point
    @param p1 second end point
    @return true if a segment was added
    */
    public boolean addSegment(Calligraphic2DBuffer out, Matrix4x4d transform,
                              Vector3Dd p0, Vector3Dd p1)
    {
        return addSegment(out, transform.multiply(p0), transform.multiply(p1));
    }

    /**
    Projects a point, given in world coordinates, as a degenerate segment.
    @param out buffer receiving the projected point, if it is inside the view
    volume
    @param p the point
    @return true if the point was added
    */
    public boolean addPoint(Calligraphic2DBuffer out, Vector3Dd p)
    {
        Vector4Dd clip = projection.multiply(new Vector4Dd(p));

        if ( !HomogeneousClipper.contains(clip) ) {
            return false;
        }
        Vector4Dd ndc = clip.dividedByW();
        out.add2DLine(ndc.x(), ndc.y(), ndc.x(), ndc.y());
        return true;
    }
}
