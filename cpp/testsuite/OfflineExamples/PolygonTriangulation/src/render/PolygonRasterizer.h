#ifndef __POLYGON_RASTERIZER__
#define __POLYGON_RASTERIZER__

class Polygon2D;
class RenderTransform;
class RGBImageUncompressed;
class RGBPixel;

class PolygonRasterizer {
  private:
    static void projectPolygon(const Polygon2D& sourcePolygon, const RenderTransform& transform,
        Polygon2D& projectedPolygon);

  public:
    static void renderSmoothFilledPolygon(RGBImageUncompressed& image, const Polygon2D& polygon,
        const RenderTransform& transform, const RGBPixel& borderColor);
    static void renderPolygonBorder(RGBImageUncompressed& image, const Polygon2D& polygon,
        const RenderTransform& transform, const RGBPixel& borderColor);
};

#endif
