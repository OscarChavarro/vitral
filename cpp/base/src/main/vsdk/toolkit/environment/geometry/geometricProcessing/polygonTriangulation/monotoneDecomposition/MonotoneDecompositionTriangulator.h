#ifndef __MONOTONE_DECOMPOSITION_TRIANGULATOR__
#define __MONOTONE_DECOMPOSITION_TRIANGULATOR__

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
    using Triangle = java::ArrayList<int>;

    PolygonTriangulation triangulate(const Polygon2D &input) const override;

    void triangulate(const Polygon2D &input,
                     java::ArrayList<Triangle> &triangles,
                     int &triangleCount) const;

  private:
    void stage1PrepareAndOrder(const Polygon2D &input, int &numVertices) const;
    void stage2BootStrap(int numVertices) const;
    void stage3IncrementalBatchedInsertion(int numVertices) const;
    void buildTrapezoids(int numVertices) const;
    int stage4FinalizeAndExtractTriangles(int numVertices,
                                          java::ArrayList<Triangle> &out) const;
};

#endif
