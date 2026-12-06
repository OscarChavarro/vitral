#ifndef __OPEN_GL_4_CAMERA_CONTROL_GIZMO_RENDERER__
#define __OPEN_GL_4_CAMERA_CONTROL_GIZMO_RENDERER__

class CameraControlGizmo;

/**
Renders a `CameraControlGizmo` (a ViewCube) as a HUD over its area of a
viewport, with the GL4 core pipeline.

The parts of the gizmo (26 boxes and the compass tube) are drawn with
`OpenGL4GeometryRenderer`, lit from the HUD camera and seen through it, in a
GL viewport restricted to the area of the gizmo, with its own depth buffer
(the depth of that area is cleared). Their edges are drawn as lines from
their boundary representations (see `CameraControlGizmo3DPainter`).
An inactive gizmo is translucent: the fragments are blended with a constant
alpha (the opacity of the gizmo), as the mesh shaders of the pipeline do not
handle the opacity of materials. The labels of the faces are drawn by the
viewport window (see `CameraControlGizmo2DPainter::paintLabels`).

All the OpenGL state changed is restored.

C++ counterpart of Java's `Jogl4CameraControlGizmoRenderer`.
*/
class OpenGL4CameraControlGizmoRenderer {
public:
    /**
    @param gizmo gizmo to draw, already placed in the viewport (see
    `CameraControlGizmo::placeInViewport`) and with its HUD camera updated
    @param viewportStartX horizontal position, in pixels of the surface, of
    the lower left corner of the viewport
    @param viewportStartY vertical position, in pixels of the surface (from
    the bottom), of the lower left corner of the viewport
    @param viewportSizeY height of the viewport, in pixels
    @param lineWidth width of the edges, in pixels
    */
    static void draw(CameraControlGizmo* gizmo, int viewportStartX,
                     int viewportStartY, int viewportSizeY, float lineWidth);

private:
    OpenGL4CameraControlGizmoRenderer();
};

#endif
