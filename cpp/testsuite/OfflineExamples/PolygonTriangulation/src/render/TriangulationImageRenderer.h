#ifndef __TRIANGULATION_IMAGE_RENDERER__
#define __TRIANGULATION_IMAGE_RENDERER__

class PolygonModel;
class PolygonTriangulation;
class RGBImageUncompressed;

class TriangulationImageRenderer {
  public:
    /// Draws the polygon in the left zone of the image and its triangles in the right one.
    static void render(const PolygonModel& model, const PolygonTriangulation& triangulation,
        RGBImageUncompressed& image);
};

#endif
