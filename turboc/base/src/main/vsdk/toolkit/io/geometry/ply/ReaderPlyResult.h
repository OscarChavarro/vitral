#ifndef __READER_PLY_RESULT__
#define __READER_PLY_RESULT__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"

class ReaderPlyResult {
  private:
    TriangleMesh* triangleMesh;
    ArrayList<Vector3Dd> pointCloud;

  public:
    ReaderPlyResult();
    ~ReaderPlyResult();

    TriangleMesh* detachTriangleMesh();

    TriangleMesh *getTriangleMesh() const { return triangleMesh; }
    void setTriangleMesh(TriangleMesh *value) { triangleMesh = value; }
    const ArrayList<Vector3Dd> &getPointCloud() const { return pointCloud; }
    ArrayList<Vector3Dd> &getPointCloud() { return pointCloud; }
    void setPointCloud(const ArrayList<Vector3Dd> &value) { pointCloud = value; }
};

#endif
