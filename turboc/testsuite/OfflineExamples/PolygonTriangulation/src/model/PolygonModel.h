#ifndef __POLYGON_MODEL__
#define __POLYGON_MODEL__

#include "java/lang/String.h"

class Polygon2D;

/**
Immutable description of the work to do: the polygon to triangulate, and the
image with two zones of the same size where it is drawn. The polygon is
borrowed: it must outlive the model.
*/
class PolygonModel {
  private:
    const Polygon2D* const polygon2D;
    const String inputFileName;
    const String outputFileName;
    const int zoneWidth;
    const int zoneHeight;

  public:
    PolygonModel(const Polygon2D& polygon, const String& inputName,
        const String& outputName, int width, int height);

    const Polygon2D& getPolygon2D() const;
    const String& getInputFileName() const;
    const String& getOutputFileName() const;
    int getZoneWidth() const;
    int getZoneHeight() const;
    int getImageWidth() const;
    int getImageHeight() const;
};

#endif
