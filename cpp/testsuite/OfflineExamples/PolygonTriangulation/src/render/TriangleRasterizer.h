#ifndef __TRIANGLE_RASTERIZER__
#define __TRIANGLE_RASTERIZER__

class Polygon2D;
class PolygonTriangulation;
class RenderTransform;
class RGBImageUncompressed;
class RGBPixel;

class TriangleRasterizer {
  private:
    static const int PALETTE_SIZE = 8;
    static const unsigned char TRIANGLE_FILL_PALETTE[PALETTE_SIZE][3];

    static RGBPixel fillColorOf(long int triangleIndex);
    static void fillTriangle(RGBImageUncompressed& image, int x0, int y0, int x1, int y1,
        int x2, int y2, RGBPixel& color);

  public:
    static void renderTriangulatedPolygon(RGBImageUncompressed& image, const Polygon2D& polygon,
        const PolygonTriangulation& triangulation, const RenderTransform& transform,
        const RGBPixel& borderColor);
};

#endif
