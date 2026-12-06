#ifndef __RFRNC_FRM_GZM_3D_PNTR__
#define __RFRNC_FRM_GZM_3D_PNTR__

class GizmoPrimitiveSink;
class Matrix4x4d;
class ReferenceFrameGizmo;

/**
Builds the primitives of a `ReferenceFrameGizmo` (see
`GizmoPrimitiveSink`): its three axes as strips facing the viewer, so they
have the width given by `ReferenceFrameGizmo::getLineWidth`, oriented as the
camera sees them.

The primitives are in the canonical space of the gizmo, where the square
`[-1, 1]` in X and Y covers the area of the gizmo (see
`ReferenceFrameGizmo2DPainter::calculateAreaProjection`), and they are drawn
without the depth test.
*/
class ReferenceFrameGizmo3DPainter {
private:
    ReferenceFrameGizmo3DPainter();

public:
    /**
    @param out receiver of the primitives
    @param gizmo gizmo to present
    @param cameraRotation rotation of the camera that views the gizmo, as
    given by `Camera::getRotation()`
    */
    static void paint(GizmoPrimitiveSink* out, const ReferenceFrameGizmo* gizmo,
                      const Matrix4x4d& cameraRotation);
};

#endif
