#ifndef __INFINITE_PLANE_GIZMO_3D_PAINTER__
#define __INFINITE_PLANE_GIZMO_3D_PAINTER__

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
    static constexpr double LINE_WIDTH = 2.0;

    /**
    @param outRef receiver of the primitives
    @param gizmoRef gizmo to present
    @param cameraRef camera that views the gizmo
    */
    /// BORROW: `outRef`, `gizmoRef`, `cameraRef`: valid during the call; never deleted here.
    static void paint(GizmoPrimitiveSink* outRef, const InfinitePlaneGizmo* gizmoRef,
                      Camera* cameraRef);
};

#endif
