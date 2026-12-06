#ifndef __INFNT_PLN_GZM_3D_PNTR__
#define __INFNT_PLN_GZM_3D_PNTR__

class Camera;
class GizmoPrimitiveSink;
class InfinitePlaneGizmo;

/**
Builds the primitives of an `InfinitePlaneGizmo` (see
`GizmoPrimitiveSink`): the four sides of the square frame that the gizmo
sizes and orients for the camera (see
`InfinitePlaneGizmo::buildFrameCorners`), with its frame color.
*/
class InfinitePlaneGizmo3DPainter {
private:
    InfinitePlaneGizmo3DPainter();

public:
    /// Width of the sides of the frame, in pixels
    static const double LINE_WIDTH;

    /**
    @param out receiver of the primitives
    @param gizmo gizmo to present
    @param camera camera that views the gizmo
    */
    static void paint(GizmoPrimitiveSink* out, const InfinitePlaneGizmo* gizmo,
                      Camera* camera);
};

#endif
