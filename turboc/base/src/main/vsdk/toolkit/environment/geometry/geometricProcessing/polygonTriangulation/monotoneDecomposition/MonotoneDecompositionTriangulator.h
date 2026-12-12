#ifndef __MNTN_DCMPSTN_TRNGLTR__
#define __MNTN_DCMPSTN_TRNGLTR__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/contourHierarchy/_FilledRegion.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_Construct.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_Monotone.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_SegmentTableBuilder.h"

/**
Seidel's algorithm [SEID1991]: divides the polygon in trapezoids, joins them in
monotone polygons, and triangulates each one of them. It does not add vertices.
The contours of the polygon must not cross, overlap or touch each other, or
themselves: a VSDKFatalException is thrown if that does not allow to finish, but
not all the invalid polygons are detected.

With n vertices and k contours the expected time is O(n log* n + k log n), the one of
the theorem 3 of [SEID1991].3. The order of the vertices and the decisions on points
and segments are exact.
*/
class MonotoneDecompositionTriangulator : public PolygonTriangulator {
  public:
    typedef ArrayList<int> Triangle;

    virtual PolygonTriangulation triangulate(const Polygon2D &input) const;

    /**
    The interior is divided in faces along the segments, and each face is
    triangulated. Parts of segments that do not separate two faces, and points
    inside of a face, are ignored.
    */
    virtual PolygonTriangulation triangulate(const Polygon2D &input,
                                             const TriangulationConstraints &constraints) const;

    void triangulate(const Polygon2D &input,
                     ArrayList<Triangle> &triangles,
                     int &triangleCount) const;

  private:
    int stage1PrepareAndOrder(const _FilledRegion &region,
                              ArrayList<int> &originalIndices) const;
    void stage2BootStrap(int numVertices) const;
    void stage3IncrementalBatchedInsertion(int numVertices) const;
    void buildTrapezoids(int numVertices) const;
    void stage4FinalizeAndExtractTriangles(
        int numVertices, const ArrayList<int> &originalIndices,
        ArrayList<Triangle> &out) const;
};

#endif
