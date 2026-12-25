#ifndef __SCALE_GIZMO_2D_PAINTER__
#define __SCALE_GIZMO_2D_PAINTER__

class Camera;
class Gizmo2DDrawList;
class ScaleGizmo;

/**
Presents a `ScaleGizmo` as 2D primitives (see `Gizmo2DDrawList`): the
primitives of `ScaleGizmo3DPainter`, the same the OpenGL renderers draw,
projected to the pixels of the viewport (see `Gizmo2DProjector`).
*/
class ScaleGizmo2DPainter {
private:
    ScaleGizmo2DPainter();

public:
    /**
    @param outRef list receiving the primitives
    @param gizmoRef gizmo, with its camera, transformation matrix and scale set
    @param cameraRef camera of the viewport, with its viewport size updated
    */
    /// BORROW: `outRef`: kept in attribute `gizmo2DDrawListRef` (see its owner); never deleted
    /// here.
    /// BORROW: `gizmoRef`, `cameraRef`: valid during the call; never deleted here.
    static void paint(Gizmo2DDrawList* outRef, ScaleGizmo* gizmoRef,
                      const Camera* cameraRef);
};

#endif
