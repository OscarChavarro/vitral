#include <stdio.h>

#include "java/io/File.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTestFiles.h"

// The test programs run from the folder of the tests (see the Makefile)
#ifndef VITRAL_REPOSITORY_ROOT
#define VITRAL_REPOSITORY_ROOT "../../../.."
#endif

static const char* const POLYGONS_DIRECTORY = VITRAL_REPOSITORY_ROOT "/etc/polygons/";

static FILE* openFile(const String& fileName)
{
    const String platformName = File::toPlatformName(String(POLYGONS_DIRECTORY).concat(fileName));
    return fopen(platformName.c_str(), "r");
}

ArrayList<String> PolygonTestFiles::names()
{
    ArrayList<String> exampleNames;
    for (;;) {
        char name[32];
        sprintf(name, "example%02ld", exampleNames.size() + 1);
        FILE* input = openFile(String(name).concat(".polygon"));
        if (input == NULL) {
            return exampleNames;
        }
        fclose(input);
        exampleNames.add(String(name));
    }
}

// Each line of the file is the name of an example, and the reason.
ArrayList<String> PolygonTestFiles::monotoneExclusions()
{
    ArrayList<String> excludedNames;
    FILE* input = openFile(String("monotoneExclusions.txt"));
    if (input == NULL) {
        return excludedNames;
    }
    char name[32];
    while (fscanf(input, "%31s%*[^\n]", name) == 1) {
        excludedNames.add(String(name));
    }
    fclose(input);
    return excludedNames;
}

static BOOLEAN readContours(FILE* input, Polygon2D& polygon)
{
    int contourCount = 0;
    if (fscanf(input, "%d", &contourCount) != 1) {
        return FALSE;
    }
    for (int i = 0; i < contourCount; ++i) {
        // A new polygon already has its first loop
        if (i > 0) {
            polygon.nextLoop();
        }
        int vertexCount = 0;
        if (fscanf(input, "%d", &vertexCount) != 1) {
            return FALSE;
        }
        for (int j = 0; j < vertexCount; ++j) {
            double x = 0.0;
            double y = 0.0;
            if (fscanf(input, "%lf %lf", &x, &y) != 2) {
                return FALSE;
            }
            polygon.addVertex(x, y);
        }
    }
    return TRUE;
}

BOOLEAN PolygonTestFiles::read(const String& name, Polygon2D& polygon)
{
    FILE* input = openFile(String(name).concat(".polygon"));
    if (input == NULL) {
        return FALSE;
    }
    const BOOLEAN isRead = readContours(input, polygon);
    fclose(input);
    return isRead;
}
