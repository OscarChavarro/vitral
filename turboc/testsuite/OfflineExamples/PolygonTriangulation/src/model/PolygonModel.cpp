#include "model/PolygonModel.h"

PolygonModel::PolygonModel(const Polygon2D& polygon, const TriangulationConstraints& polygonConstraints,
    const String& inputName, const String& outputName, int width, int height)
    : polygon2D(&polygon)
    , constraints(&polygonConstraints)
    , inputFileName(inputName)
    , outputFileName(outputName)
    , zoneWidth(width)
    , zoneHeight(height)
{
}

const Polygon2D&
PolygonModel::getPolygon2D() const
{
    return *polygon2D;
}

const TriangulationConstraints&
PolygonModel::getConstraints() const
{
    return *constraints;
}

const String&
PolygonModel::getInputFileName() const
{
    return inputFileName;
}

const String&
PolygonModel::getOutputFileName() const
{
    return outputFileName;
}

int
PolygonModel::getZoneWidth() const
{
    return zoneWidth;
}

int
PolygonModel::getZoneHeight() const
{
    return zoneHeight;
}

int
PolygonModel::getImageWidth() const
{
    return zoneWidth * 2;
}

int
PolygonModel::getImageHeight() const
{
    return zoneHeight;
}
