#include "java/io/File.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Vertex2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "ErrorReporter.h"
#include "io/PolygonReader.h"

void
PolygonReader::failReading(FILE* input, const String& fileName, const char* reason)
{
    fclose(input);
    ErrorReporter::fail("failReading", String(reason).concat(fileName));
}

void
PolygonReader::readContours(FILE* input, const String& fileName, Polygon2D& polygon)
{
    int contourCount = 0;
    if (fscanf(input, "%d", &contourCount) != 1) {
        failReading(input, fileName, "Invalid or missing contour count in polygon file: ");
    }

    for (int contourIndex = 0; contourIndex < contourCount; ++contourIndex) {
        // A new polygon already has its first loop
        if (contourIndex > 0) {
            polygon.nextLoop();
        }
        int pointCount = 0;
        if (fscanf(input, "%d", &pointCount) != 1) {
            failReading(input, fileName, "Invalid or missing point count in polygon file: ");
        }
        for (int pointIndex = 0; pointIndex < pointCount; ++pointIndex) {
            double x = 0.0;
            double y = 0.0;
            if (fscanf(input, "%lf %lf", &x, &y) != 2) {
                failReading(input, fileName, "Invalid or missing coordinate data in polygon file: ");
            }
            polygon.addVertex(x, y);
        }
    }
}

void
PolygonReader::read(const String& fileName, Polygon2D& polygon)
{
    const String platformName = File::toPlatformName(fileName);
    FILE* input = fopen(platformName.c_str(), "r");
    if (input == NULL) {
        ErrorReporter::fail("read", String("failed reading polygon file: ").concat(fileName));
    }
    readContours(input, fileName, polygon);
    fclose(input);

    if (polygon.loops.size() > 0 && polygon.loops.get(0)->vertices.size() == 0) {
        delete polygon.loops.get(0);
        polygon.loops.remove(0L);
    }
}
