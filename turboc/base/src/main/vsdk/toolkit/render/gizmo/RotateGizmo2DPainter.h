#ifndef __ROTATE_GIZMO_2D_PAINTER__
#define __ROTATE_GIZMO_2D_PAINTER__

class Camera;
class Gizmo2DDrawList;
class Gizmo2DProjector;
class RotateGizmo;
class ViewportElementScaler;

/**
Presents a `RotateGizmo` as 2D primitives (see `Gizmo2DDrawList`): the
primitives of `RotateGizmo3DPainter`, the same the OpenGL renderers draw,
projected to the pixels of the viewport (see `Gizmo2DProjector`), plus the
label with the angle of the swept arc, which the OpenGL presentations draw
too (see `paintArcLabel`).
*/
class RotateGizmo2DPainter {
private:
    RotateGizmo2DPainter();
    /// BORROW: `gizmoRef`, `scalerRef`: valid during the call; never deleted here.
    static void paintArcLabel(Gizmo2DProjector& projector,
                              const RotateGizmo* gizmoRef,
                              const ViewportElementScaler* scalerRef);

public:
    /**
    @param outRef list receiving the primitives
    @param gizmoRef gizmo, with its camera and transformation matrix set
    @param cameraRef camera of the viewport, with its viewport size updated
    @param scalerRef sizes of the elements for the resolution of the screen
    */
    /// BORROW: `outRef`: kept in attribute `gizmo2DDrawListRef` (see its owner); never deleted
    /// here.
    /// BORROW: `gizmoRef`, `cameraRef`, `scalerRef`: valid during the call; never deleted here.
    static void paint(Gizmo2DDrawList* outRef, const RotateGizmo* gizmoRef,
                      const Camera* cameraRef,
                      const ViewportElementScaler* scalerRef);

    /**
    Adds only the label with the angle of the swept arc (if the gizmo shows
    one), centered at the middle of the arc and with its color, for the
    presentations that draw the gizmo in 3D (see `RotateGizmo3DPainter`).
    @param outRef list receiving the label
    @param gizmoRef gizmo, with its camera and transformation matrix set
    @param cameraRef camera of the viewport, with its viewport size updated
    @param scalerRef sizes of the elements for the resolution of the screen
    */
    /// BORROW: `outRef`: kept in attribute `gizmo2DDrawListRef` (see its owner); never deleted
    /// here.
    /// BORROW: `gizmoRef`, `cameraRef`, `scalerRef`: valid during the call; never deleted here.
    static void paintArcLabel(Gizmo2DDrawList* outRef, const RotateGizmo* gizmoRef,
                              const Camera* cameraRef,
                              const ViewportElementScaler* scalerRef);
};

#endif
