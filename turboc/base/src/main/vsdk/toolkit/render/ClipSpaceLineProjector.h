#ifndef __CLIP_SPACE_LINE_PROJECTOR__
#define __CLIP_SPACE_LINE_PROJECTOR__

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

class Calligraphic2DBuffer;
class Camera;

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
`HomogeneousPolygonClipper`).
*/
class ClipSpaceLineProjector {
private:
    Matrix4x4d projection;

public:
    /**
    @param cameraRef camera whose view is projected; its viewport size must be
    already updated (it gives the aspect ratio)
    */
    /// BORROW: `cameraRef`: valid during the call; never deleted here.
    explicit ClipSpaceLineProjector(const Camera* cameraRef);

    /**
    Projects a segment given in world coordinates.
    @param outRef buffer receiving the projected segment, if any part of it is
    inside the view volume
    @return TRUE if a segment was added
    */
    /// BORROW: `outRef`: valid during the call; never deleted here.
    BOOLEAN addSegment(Calligraphic2DBuffer* outRef, const Vector3Dd& p0,
                    const Vector3Dd& p1) const;

    /**
    Projects a segment given in the coordinates of an object.
    @param transform transformation from object to world coordinates
    @return TRUE if a segment was added
    */
    /// BORROW: `outRef`: valid during the call; never deleted here.
    BOOLEAN addSegment(Calligraphic2DBuffer* outRef, const Matrix4x4d& transform,
                    const Vector3Dd& p0, const Vector3Dd& p1) const;

    /**
    Projects a point, given in world coordinates, as a degenerate segment.
    @return TRUE if the point was added
    */
    /// BORROW: `outRef`: valid during the call; never deleted here.
    BOOLEAN addPoint(Calligraphic2DBuffer* outRef, const Vector3Dd& p) const;
};

#endif
