#ifndef __RENDER_TRANSFORM__
#define __RENDER_TRANSFORM__

class Polygon2D;
class PolygonModel;

/**
Immutable transformation from the coordinates of the polygon to the pixels of
the image.
*/
class RenderTransform {
  private:
    static const double EPSILON;
    static const int DEFAULT_IMAGE_MARGIN = 10;

    const double minX;
    const double minY;
    const double scale;
    const double offsetX;
    const double offsetY;

  public:
    RenderTransform(double minX, double minY, double scale, double offsetX, double offsetY);

    /// Centers the polygon and its constraints in the left zone of the image.
    static RenderTransform compute(const Polygon2D& polygon, const PolygonModel& model);

    /// The same transformation, followed by a displacement to the right.
    RenderTransform movedRight(int pixels) const;

    double projectX(double x) const;
    double projectY(double y) const;

    double getMinX() const;
    double getMinY() const;
    double getScale() const;
    double getOffsetX() const;
    double getOffsetY() const;
};

#endif
