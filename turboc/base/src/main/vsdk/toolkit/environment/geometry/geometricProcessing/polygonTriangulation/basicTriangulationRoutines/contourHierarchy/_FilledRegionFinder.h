#ifndef __FILLED_REGION_FINDER__
#define __FILLED_REGION_FINDER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/contourHierarchy/_ContourData.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/contourHierarchy/_FilledRegion.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/contourHierarchy/_IndexedVertex.h"

/**
Finds the pieces of the interior of a polygon from the nesting of its contours.
*/
class _FilledRegionFinder {
  public:
    /**
    A contour inside of another one is a hole, and so on alternately. The
    contours without area are ignored.
    @param regions receives the result
    */
    static void find(const Polygon2D &polygon,
        ArrayList<_FilledRegion> &regions);

    static BOOLEAN containsPoint(const ArrayList<_IndexedVertex> &contour,
        double x, double y);
    static BOOLEAN pointOnSegment(double x, double y, const _IndexedVertex &a,
        const _IndexedVertex &b);
    static BOOLEAN samePoint(const _IndexedVertex &a, const _IndexedVertex &b);
    static double signedArea(const ArrayList<_IndexedVertex> &vertices);
    static ArrayList<_IndexedVertex> removeConsecutiveDuplicates(
        const ArrayList<_IndexedVertex> &polygon);
    static void reverse(ArrayList<_IndexedVertex> &vertices);

  private:
    static ArrayList<_IndexedVertex> prepareContour(
        const _ContourData &contour, BOOLEAN isCounterClockwise);
    static double computeScale(const Polygon2D &input);
    static void flattenContours(const Polygon2D &input,
        ArrayList<_ContourData> &contours);
    static void classifyContourHierarchy(ArrayList<_ContourData> &contours);
    static int computeDepth(ArrayList<_ContourData> &contours,
        int contourIndex);
    static void normalizeOrientation(ArrayList<_IndexedVertex> &vertices,
        BOOLEAN wantCounterClockwise);
};

#endif
