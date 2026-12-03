#include <cstdio>

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulation.h"
#include "io/TriangulationPrinter.h"
#include "model/PolygonTriangulationQuality.h"

void
TriangulationPrinter::printAddedVertices(const PolygonTriangulation& triangulation)
{
    for (long int i = triangulation.getInputVertexCount(); i < triangulation.getVertexCount(); ++i) {
        const Vector2Dd& vertex = triangulation.getVertex(i);
        std::printf("added vertex #%ld: %.17g %.17g\n", i, vertex.x, vertex.y);
    }
}

void
TriangulationPrinter::printTriangles(const PolygonTriangulation& triangulation)
{
    for (long int triangleIndex = 0; triangleIndex < triangulation.getTriangleCount(); ++triangleIndex) {
        std::printf("triangle #%ld: %d %d %d\n",
            triangleIndex,
            triangulation.getTriangleVertexIndex(triangleIndex, 0),
            triangulation.getTriangleVertexIndex(triangleIndex, 1),
            triangulation.getTriangleVertexIndex(triangleIndex, 2));
    }
}

void
TriangulationPrinter::printQuality(const PolygonTriangulation& triangulation, const java::String& algorithmName)
{
    const PolygonTriangulationQuality quality = PolygonTriangulationQuality::measure(triangulation);
    std::printf("%s: %ld triangles, angles %.1f to %.1f degrees, "
        "regularity %.3f (worst %.3f), area variation %.3f\n",
        algorithmName.c_str(), triangulation.getTriangleCount(),
        quality.getMinimumAngle(), quality.getMaximumAngle(),
        quality.getMeanRegularity(), quality.getMinimumRegularity(), quality.getAreaVariation());
}
