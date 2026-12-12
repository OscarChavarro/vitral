#ifndef __TRIANGULATION_PRINTER__
#define __TRIANGULATION_PRINTER__

#include "java/lang/String.h"

class PolygonTriangulation;

class TriangulationPrinter {
  public:
    static void printConstraintVertices(const PolygonTriangulation& triangulation);
    static void printAddedVertices(const PolygonTriangulation& triangulation);
    static void printTriangles(const PolygonTriangulation& triangulation);
    static void printConstrainedEdges(const PolygonTriangulation& triangulation);
    static void printQuality(const PolygonTriangulation& triangulation, const java::String& algorithmName);
};

#endif
