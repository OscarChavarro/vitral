#include "model/PolygonModel.h"

PolygonModel::PolygonModel(const Polygon2D& polygon2D, const TriangulationConstraints& constraints,
    const java::String& inputFileName, const java::String& outputFileName, int zoneWidth,
    int zoneHeight)
    : polygon2D(&polygon2D)
    , constraints(&constraints)
    , inputFileName(inputFileName)
    , outputFileName(outputFileName)
    , zoneWidth(zoneWidth)
    , zoneHeight(zoneHeight)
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

const java::String&
PolygonModel::getInputFileName() const
{
    return inputFileName;
}

const java::String&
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
