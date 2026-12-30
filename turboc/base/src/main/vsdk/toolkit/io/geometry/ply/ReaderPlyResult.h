#ifndef __READER_PLY_RESULT__
#define __READER_PLY_RESULT__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"

class ReaderPlyResult {
  private:
    /// OWN: deleted in `ReaderPlyResult::~ReaderPlyResult`.
    TriangleMesh* triangleMesh;
    ArrayList<Vector3Dd> pointCloud;

  public:
    ReaderPlyResult();
    ~ReaderPlyResult();

    /// OWN (return): ownership passes to the caller, which deletes it; may be null.
    TriangleMesh* detachTriangleMesh();

    /// BORROW (return): attribute of this object, or null; valid while it lives or until detached;
    /// never deleted by the caller.
    TriangleMesh *getTriangleMesh() const { return triangleMesh; }
    /** Replaces the mesh, and deletes the previous one unless it is the same */
    /// OWN: `value`: ownership passes to this object; deleted in the destructor unless detached;
    /// may be null.
    void setTriangleMesh(TriangleMesh *value);
    const ArrayList<Vector3Dd> &getPointCloud() const { return pointCloud; }
    ArrayList<Vector3Dd> &getPointCloud() { return pointCloud; }
    void setPointCloud(const ArrayList<Vector3Dd> &value) { pointCloud = value; }
private:
    // Not copyable: declared and not defined
    ReaderPlyResult(const ReaderPlyResult&);
    ReaderPlyResult& operator=(const ReaderPlyResult&);
};

#endif
