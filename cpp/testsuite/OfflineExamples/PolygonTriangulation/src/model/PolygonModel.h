#ifndef __POLYGON_MODEL__
#define __POLYGON_MODEL__

#include "java/lang/String.h"

class Polygon2D;
class TriangulationConstraints;

/**
Immutable description of the work to do: the polygon to triangulate, its
constraints, and the image with two zones of the same size where it is drawn.
The polygon and the constraints are borrowed: they must outlive the model.
*/
class PolygonModel {
  private:
    const Polygon2D* const polygon2D;
    const TriangulationConstraints* const constraints;
    const java::String inputFileName;
    const java::String outputFileName;
    const int zoneWidth;
    const int zoneHeight;

  public:
    PolygonModel(const Polygon2D& polygon2D, const TriangulationConstraints& constraints,
        const java::String& inputFileName, const java::String& outputFileName, int zoneWidth,
        int zoneHeight);

    const Polygon2D& getPolygon2D() const;
    const TriangulationConstraints& getConstraints() const;
    const java::String& getInputFileName() const;
    const java::String& getOutputFileName() const;
    int getZoneWidth() const;
    int getZoneHeight() const;
    int getImageWidth() const;
    int getImageHeight() const;
};

#endif
