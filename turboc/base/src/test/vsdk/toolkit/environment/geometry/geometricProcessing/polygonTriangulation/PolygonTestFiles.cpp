#include <stdio.h>
#include <string.h>

#include "java/io/File.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/TriangulationConstraints.h"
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

// Each line of the file is the name of an example, the methods separated by commas, and
// the reason.
ArrayList<String> PolygonTestFiles::constraintExclusions(const String& method)
{
    ArrayList<String> excludedNames;
    FILE* input = openFile(String("constraintExclusions.txt"));
    if (input == NULL) {
        return excludedNames;
    }
    // C++ port note: one String temporary per statement, for gcc 2.7.2
    String wanted(",");
    wanted = wanted.concat(method);
    wanted = wanted.concat(",");
    char name[32];
    char methods[128];
    while (fscanf(input, "%31s %127s%*[^\n]", name, methods) == 2) {
        String list(",");
        list = list.concat(methods);
        list = list.concat(",");
        if (list.indexOf(wanted) >= 0) {
            excludedNames.add(String(name));
        }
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

// Optional sections after the contours: `segments N` with N lines `x0 y0 x1 y1`, and
// `points M` with M lines `x y`.
static BOOLEAN readConstraints(FILE* input, TriangulationConstraints& constraints)
{
    char section[16];
    int sectionResult = fscanf(input, "%15s", section);
    int i;
    if (sectionResult == 1 && strcmp(section, "segments") == 0) {
        int count = 0;
        if (fscanf(input, "%d", &count) != 1) {
            return FALSE;
        }
        for (i = 0; i < count; ++i) {
            double x0 = 0.0;
            double y0 = 0.0;
            double x1 = 0.0;
            double y1 = 0.0;
            if (fscanf(input, "%lf %lf %lf %lf", &x0, &y0, &x1, &y1) != 4) {
                return FALSE;
            }
            constraints.addSegment(x0, y0, x1, y1);
        }
        sectionResult = fscanf(input, "%15s", section);
    }
    if (sectionResult == 1 && strcmp(section, "points") == 0) {
        int count = 0;
        if (fscanf(input, "%d", &count) != 1) {
            return FALSE;
        }
        for (i = 0; i < count; ++i) {
            double x = 0.0;
            double y = 0.0;
            if (fscanf(input, "%lf %lf", &x, &y) != 2) {
                return FALSE;
            }
            constraints.addPoint(x, y);
        }
        sectionResult = fscanf(input, "%15s", section);
    }
    return sectionResult != 1;
}

BOOLEAN PolygonTestFiles::read(const String& name, Polygon2D& polygon,
    TriangulationConstraints& constraints)
{
    FILE* input = openFile(String(name).concat(".polygon"));
    if (input == NULL) {
        return FALSE;
    }
    const BOOLEAN isRead = readContours(input, polygon) && readConstraints(input, constraints);
    fclose(input);
    return isRead;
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
