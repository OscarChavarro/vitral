#ifndef __TRANSLATE_GIZMO_2D_PAINTER__
#define __TRANSLATE_GIZMO_2D_PAINTER__

class Camera;
class Gizmo2DDrawList;
class Gizmo2DProjector;
class TranslateGizmo;
class ViewportElementScaler;

/**
Presents a `TranslateGizmo` as 2D primitives (see `Gizmo2DDrawList`): the
primitives of `TranslateGizmo3DPainter`, the same the OpenGL renderers
draw, projected to the pixels of the viewport (see `Gizmo2DProjector`), plus
the labels of the axes next to their tips, which the OpenGL presentations
draw too (see `paintLabels`).
*/
class TranslateGizmo2DPainter {
private:
    TranslateGizmo2DPainter();
    /// BORROW: `gizmoRef`, `scalerRef`: valid during the call; never deleted here.
    static void paintLabels(Gizmo2DProjector& projector, TranslateGizmo* gizmoRef,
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
    static void paint(Gizmo2DDrawList* outRef, TranslateGizmo* gizmoRef,
                      const Camera* cameraRef,
                      const ViewportElementScaler* scalerRef);

    /**
    Adds only the labels of the axes, a little beyond the tip of each one
    (yellow when the axis is highlighted), for the presentations that draw
    the gizmo in 3D (see `TranslateGizmo3DPainter`).
    @param outRef list receiving the labels
    @param gizmoRef gizmo, with its camera and transformation matrix set
    @param cameraRef camera of the viewport, with its viewport size updated
    @param scalerRef sizes of the elements for the resolution of the screen
    */
    /// BORROW: `outRef`: kept in attribute `gizmo2DDrawListRef` (see its owner); never deleted
    /// here.
    /// BORROW: `gizmoRef`, `cameraRef`, `scalerRef`: valid during the call; never deleted here.
    static void paintLabels(Gizmo2DDrawList* outRef, TranslateGizmo* gizmoRef,
                            const Camera* cameraRef,
                            const ViewportElementScaler* scalerRef);
};

#endif
