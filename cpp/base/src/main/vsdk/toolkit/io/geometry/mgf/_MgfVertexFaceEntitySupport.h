#ifndef __MGF_VERTEX_FACE_ENTITY_SUPPORT__
#define __MGF_VERTEX_FACE_ENTITY_SUPPORT__

#include "vsdk/toolkit/mathCore/linealAlgebra/CoordinateAxis.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfReaderState.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTransformContext.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfVertexContext.h"

class _MgfVertexFaceEntitySupport {
  private:
    static constexpr int MAXIMUM_FACE_VERTICES = 100;
    /// BORROW: `xfRef`: valid during the call; never deleted here.
    static long transformXid(const _MgfTransformContext *xfRef);
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static int doDiscreteConic(const java::ArrayList<java::String> &argv, _MgfReaderState *stateRef);
    /// BORROW: `stateRef`, `pointRef`: valid during the call; never deleted here.
    static int getVertex(const java::String &name, _MgfReaderState *stateRef, Vector3Dd *pointRef, double epsilon);
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static void addFace(int vertex0, int vertex1, int vertex2, int vertex3, bool twoSided, const _MgfReaderState *stateRef);
    /// BORROW: `pointsRef`: valid during the call; never deleted here.
    /// BORROW: `normalRef`: vector of the caller for the result; also returned; never deleted here.
    /// BORROW (return): the vector given as result, or null for a degenerate face; owned by the
    /// caller.
    static Vector3Dd *faceNormal(int numberOfVertices, const Vector3Dd *pointsRef, Vector3Dd *normalRef, double epsilon);
    static void vectorProject(Vector2Dd &r, const Vector3Dd &p, CoordinateAxis i);
    /// BORROW: `pointsRef`, `normalRef`: valid during the call; never deleted here.
    static bool faceIsConvex(int numberOfVertices, const Vector3Dd *pointsRef, const Vector3Dd *normalRef);
    /// BORROW: `pRef`, `p1Ref`, `p2Ref`, `p3Ref`: valid during the call; never deleted here.
    static bool pointInsideTriangle2D(const Vector2Dd *pRef, const Vector2Dd *p1Ref, const Vector2Dd *p2Ref, const Vector2Dd *p3Ref, double epsilon);
    /// BORROW: `p1Ref`, `p2Ref`, `p3Ref`, `p4Ref`: valid during the call; never deleted here.
    static bool segmentsIntersect2D(const Vector2Dd *p1Ref, const Vector2Dd *p2Ref, const Vector2Dd *p3Ref, const Vector2Dd *p4Ref, double epsilon);
    /// BORROW: `vRef`, `pointsRef`, `normalRef`, `stateRef`: valid during the call; never deleted
    /// here.
    static void doComplexFace(int n, const int *vRef, const Vector3Dd *pointsRef, Vector3Dd *normalRef, bool twoSided, _MgfReaderState *stateRef, double epsilon);

  public:
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static int handleVertexEntity(const java::ArrayList<java::String> &av, _MgfReaderState *stateRef);
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static int handleFaceEntity(const java::ArrayList<java::String> &argv, _MgfReaderState *stateRef);
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static int handleSurfaceEntity(const java::ArrayList<java::String> &argv, _MgfReaderState *stateRef);
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static void initGeometryContextTables(_MgfReaderState *stateRef);
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    /// ARENA (return): vertex of the registry of the reader state, or null; never deleted by the
    /// caller.
    static _MgfVertexContext *getNamedVertex(const java::String &name, _MgfReaderState *stateRef);
};

#endif
