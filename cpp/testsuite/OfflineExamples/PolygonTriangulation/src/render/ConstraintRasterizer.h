#ifndef __CONSTRAINT_RASTERIZER__
#define __CONSTRAINT_RASTERIZER__

class PolygonTriangulation;
class RenderTransform;
class RGBImageUncompressed;
class RGBPixel;
class TriangulationConstraints;

/**
Draws the constraints of a triangulation: the segments as lines and the points
as small squares.
*/
class ConstraintRasterizer {
  private:
    static const int POINT_RADIUS = 2;

    static void drawPoint(RGBImageUncompressed& image, double x, double y, const RenderTransform& transform,
        const RGBPixel& color);
    static void drawThickLine(RGBImageUncompressed& image, int x0, int y0, int x1, int y1,
        const RGBPixel& color);

  public:
    /// The segments and the points as they were given.
    static void renderConstraints(RGBImageUncompressed& image, const TriangulationConstraints& constraints,
        const RenderTransform& transform, const RGBPixel& color);

    /// The triangle edges on a segment, and the vertices of the points.
    static void renderConstrainedEdges(RGBImageUncompressed& image, const TriangulationConstraints& constraints,
        const PolygonTriangulation& triangulation, const RenderTransform& transform, const RGBPixel& color);
};

#endif
