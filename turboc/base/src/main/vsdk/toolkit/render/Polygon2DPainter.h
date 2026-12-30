#ifndef __POLYGON_2D_PAINTER__
#define __POLYGON_2D_PAINTER__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

class Gizmo3DDrawList;
class Polygon2D;
class RendererConfiguration;

/**
Line and point presentations of a `Polygon2D`, shared by every adapter that
draws them. The polygon lies on the plane y = 0 of the space: its point
(x, y) is the point (x, 0, y) (see `toSpace`).

- `paintContours`: the closed outline of each contour of more than one
  vertex, `CONTOUR_LINE_WIDTH` pixels wide.
- `paintVertices`: the vertices of every contour, of `VERTEX_POINT_SIZE`
  pixels.

The filled polygon (a tessellation of its contours) is left to the
adapters.

C++ counterpart of Java's `vsdk.toolkit.render.Polygon2DPainter`.
*/
class Polygon2DPainter {
public:
    static const double CONTOUR_LINE_WIDTH;
    static const double VERTEX_POINT_SIZE;

    /**
    @param x first coordinate of a point of the polygon
    @param y second coordinate of a point of the polygon
    @return the point in space, on the plane y = 0
    */
    static Vector3Dd toSpace(double x, double y);

    /**
    Adds the contours, if the configuration asks for wires, and then the
    vertices, if it asks for points.
    @param outRef list receiving the primitives
    @param polygonRef the polygon
    @param qualityRef the configuration
    @param color color of the lines and points
    */
    /// BORROW: `outRef`, `polygonRef`, `qualityRef`: valid during the call; never deleted here.
    static void paint(Gizmo3DDrawList* outRef, const Polygon2D* polygonRef,
                      const RendererConfiguration* qualityRef,
                      const ColorRgb& color);

    /**
    Adds the segments of each contour of more than one vertex, from each
    vertex to the next one, and from the last one to the first one.
    */
    /// BORROW: `outRef`, `polygonRef`: valid during the call; never deleted here.
    static void paintContours(Gizmo3DDrawList* outRef, const Polygon2D* polygonRef,
                              const ColorRgb& color);

    /**
    Adds the vertices of every contour.
    */
    /// BORROW: `outRef`, `polygonRef`: valid during the call; never deleted here.
    static void paintVertices(Gizmo3DDrawList* outRef, const Polygon2D* polygonRef,
                              const ColorRgb& color);

private:
    Polygon2DPainter();
};

#endif
