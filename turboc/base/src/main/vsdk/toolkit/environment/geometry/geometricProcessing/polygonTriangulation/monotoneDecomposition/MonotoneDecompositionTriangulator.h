#ifndef __MNTN_DCMPSTN_TRNGLTR__
#define __MNTN_DCMPSTN_TRNGLTR__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_Construct.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_Monotone.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_SegmentTableBuilder.h"

/**
Seidel's monotone decomposition. It does not add vertices. The contours of the
polygon must not cross, overlap or touch each other, or themselves.
*/
class MonotoneDecompositionTriangulator : public PolygonTriangulator {
  public:
    typedef ArrayList<int> Triangle;

    virtual PolygonTriangulation triangulate(const Polygon2D &input) const;

    void triangulate(const Polygon2D &input,
                     ArrayList<Triangle> &triangles,
                     int &triangleCount) const;

  private:
    void stage1PrepareAndOrder(const Polygon2D &input, int &numVertices) const;
    void stage2BootStrap(int numVertices) const;
    void stage3IncrementalBatchedInsertion(int numVertices) const;
    void buildTrapezoids(int numVertices) const;
    int stage4FinalizeAndExtractTriangles(int numVertices,
                                          ArrayList<Triangle> &out) const;
};

#endif
