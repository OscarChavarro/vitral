#include <string.h>

#include "java/io/File.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Vertex2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/TriangulationConstraints.h"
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
PolygonReader::readConstraints(FILE* input, const String& fileName,
    TriangulationConstraints& constraints)
{
    char section[16];
    int sectionResult = fscanf(input, "%15s", section);
    int i;
    if (sectionResult == 1 && strcmp(section, "segments") == 0) {
        int segmentCount = 0;
        if (fscanf(input, "%d", &segmentCount) != 1) {
            failReading(input, fileName, "Invalid or missing segment count in polygon file: ");
        }
        for (i = 0; i < segmentCount; ++i) {
            double x0 = 0.0;
            double y0 = 0.0;
            double x1 = 0.0;
            double y1 = 0.0;
            if (fscanf(input, "%lf %lf %lf %lf", &x0, &y0, &x1, &y1) != 4) {
                failReading(input, fileName, "Invalid or missing segment data in polygon file: ");
            }
            constraints.addSegment(x0, y0, x1, y1);
        }
        sectionResult = fscanf(input, "%15s", section);
    }
    if (sectionResult == 1 && strcmp(section, "points") == 0) {
        int pointCount = 0;
        if (fscanf(input, "%d", &pointCount) != 1) {
            failReading(input, fileName, "Invalid or missing point count in polygon file: ");
        }
        for (i = 0; i < pointCount; ++i) {
            double x = 0.0;
            double y = 0.0;
            if (fscanf(input, "%lf %lf", &x, &y) != 2) {
                failReading(input, fileName, "Invalid or missing point data in polygon file: ");
            }
            constraints.addPoint(x, y);
        }
        sectionResult = fscanf(input, "%15s", section);
    }
    if (sectionResult == 1) {
        failReading(input, fileName, "Unknown section in polygon file: ");
    }
}

void
PolygonReader::read(const String& fileName, Polygon2D& polygon,
    TriangulationConstraints& constraints)
{
    const String platformName = File::toPlatformName(fileName);
    FILE* input = fopen(platformName.c_str(), "r");
    if (input == NULL) {
        ErrorReporter::fail("read", String("failed reading polygon file: ").concat(fileName));
    }
    readContours(input, fileName, polygon);
    readConstraints(input, fileName, constraints);
    fclose(input);

    if (polygon.getLoops().size() > 0 && polygon.getLoops().get(0)->getVertices().size() == 0) {
        delete polygon.getLoops().get(0);
        polygon.getLoops().remove(0L);
    }
}
