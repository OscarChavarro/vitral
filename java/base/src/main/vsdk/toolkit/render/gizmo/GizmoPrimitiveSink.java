package vsdk.toolkit.render.gizmo;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
Receiver of the world space primitives that the 3D painters of the gizmos
(`TranslateGizmo3DPainter`, `RotateGizmo3DPainter`...) build. The same
painter feeds every presentation of a gizmo:

- `Gizmo3DDrawList` keeps them for the OpenGL and WebGL renderers, which
  draw them with the depth test (the opaque ones first, then the translucent
  ones).
- `Gizmo2DProjector` projects them to the pixels of a viewport, as the flat
  polygons and lines of a `Gizmo2DDrawList`, for the 2D presentations (AWT,
  Xlib, HTML canvas, frame buffers).

A primitive is translucent when its opacity is less than 1.
*/
public interface GizmoPrimitiveSink
{
    /**
    Adds a planar polygon, given by its vertices in order. The 3D
    presentations need it convex; the 2D ones accept any simple polygon.
    */
    void addPolygon(Vector3Dd[] vertices, ColorRgb color, double opacity);

    /**
    Adds a triangle strip.
    */
    void addStrip(Vector3Dd[] strip, ColorRgb color, double opacity);

    /**
    Adds a triangle fan (the first vertex is the center or apex of the fan),
    not necessarily planar.
    */
    void addFanTriangles(Vector3Dd[] fan, ColorRgb color, double opacity);

    /**
    Adds a planar triangle fan, that the 2D presentations fill as one
    polygon (its center followed by its perimeter), so a translucent fan is
    not darker along its inner edges. Fans of less than 3 vertices are
    ignored.
    */
    void addFanAsPolygon(Vector3Dd[] fan, ColorRgb color, double opacity);

    /**
    Adds a list of independent triangles (3 vertices each).
    */
    void addTriangles(Vector3Dd[] triangles, ColorRgb color, double opacity);

    /**
    Adds a segment.
    @param lineWidth width, in pixels
    @param depthBias added to its depth, in normalized device coordinates
    (negative is towards the viewer)
    */
    void addSegment(Vector3Dd p0, Vector3Dd p1, ColorRgb color,
                    double lineWidth, double depthBias);
}
