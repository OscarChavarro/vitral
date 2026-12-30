//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#ifndef ___POLYHEDRAL_BOUNDED_SOLID_SET_FINISHER__
#define ___POLYHEDRAL_BOUNDED_SOLID_SET_FINISHER__

#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/_PolyhedralBoundedSolidOperator.h"

class PolyhedralBoundedSolid;
class PolyhedralBoundedSolidFaceGeometry;
class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidHalfEdge;
class _SetOperationContext;

/**
Finish stage (big phase 4) for set operations, corresponding to the answer
integration step of program [MANT1988].15.15.

C++ counterpart of Java's `_PolyhedralBoundedSolidSetFinisher`.
*/
class _PolyhedralBoundedSolidSetFinisher
    : public _PolyhedralBoundedSolidOperator {
public:
    static int getLastTriangulatedFaceCount();

    /**
    Restores the planar-face invariant of [MANT1988].10.2.1. The vertices
    that the operation adds to a face are on its plane up to the tolerance
    only, and the faces that it joins can have different normals, so some
    faces of the result need to be divided in triangles.
    */
    /// BORROW: `solidRef`: solid of the caller, read or edited in place; never deleted here.
    static void triangulateNonPlanarFaces(PolyhedralBoundedSolid* solidRef);

    /**
    Answer of the operation when the surfaces of the solids do not cross
    ([MANT1988] Sec. 15.4): the shells of each one that the result takes.
    The solids must not have been edited.
    */
    /// BORROW: `solidARef`, `solidBRef`, `outResRef`: solid of the caller, read or edited in place;
    /// never deleted here.
    static void finishWithoutCurve(PolyhedralBoundedSolid* solidARef,
        PolyhedralBoundedSolid* solidBRef, PolyhedralBoundedSolid* outResRef,
        int op);

    /**
    Answer integrator for the set operations ([MANT1988] Program 15.15):
    separates the solids along the null faces left by connect, takes from
    each one the parts that belong to the result and glues them.
    @param originalARef solid A before the operation edited it
    @param originalBRef solid B before the operation edited it
    */
    /// BORROW: `inSolidARef`, `inSolidBRef`, `originalARef`, `originalBRef`, `outResRef`: solid of
    /// the caller, read or edited in place; never deleted here.
    static void finish(PolyhedralBoundedSolid* inSolidARef,
        PolyhedralBoundedSolid* inSolidBRef, PolyhedralBoundedSolid* originalARef,
        PolyhedralBoundedSolid* originalBRef, PolyhedralBoundedSolid* outResRef,
        int op, _SetOperationContext& ctx);

private:
    typedef java::ArrayList<_PolyhedralBoundedSolidFace*> FaceList;
    typedef java::HashMap<_PolyhedralBoundedSolidFace*, bool> FaceSet;
    typedef java::ArrayList<PolyhedralBoundedSolidFaceGeometry*>
        FaceGeometries;

    /** Section 9.2 instrumentation: faces triangulated in the last finish. */
    static thread_local int lastTriangulatedFaceCount;

    _PolyhedralBoundedSolidSetFinisher();

    /// ARENA: `seedRef`: face of the solid's `polygonsList`; deleted with the solid.
    /// BORROW: `componentRef`: valid during the call; never deleted here.
    static void flood(_PolyhedralBoundedSolidFace* seedRef, FaceSet& reached,
        FaceList* componentRef);
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    /// BORROW: `otherRef`: solid of the caller, read or edited in place; never deleted here.
    static FaceList shellsToKeep(
        int which, PolyhedralBoundedSolid* solidRef,
        FaceList& cutFaces,
        PolyhedralBoundedSolid* otherRef, int op);
    /// BORROW: `otherRef`: valid during the call; never deleted here.
    static bool shellCountsAsInside(int which,
        FaceList& shell,
        PolyhedralBoundedSolid* otherRef, const FaceGeometries& otherFaces, int op);
    /// BORROW: `faceRef`, `otherRef`: valid during the call; never deleted here.
    static int orientationOfSharedSurface(_PolyhedralBoundedSolidFace* faceRef,
        const Vector3Dd& point, PolyhedralBoundedSolid* otherRef,
        const FaceGeometries& otherFaces);
    /// BORROW: `solidRef`: solid of the caller, read or edited in place; never deleted here.
    /// ARENA: `nullFaceRef`: face of the solid's `polygonsList`; deleted with the solid.
    /// ARENA (return): face of the solid's `polygonsList`; deleted with the solid.
    static _PolyhedralBoundedSolidFace* openNullFace(int which,
        PolyhedralBoundedSolid* solidRef, _PolyhedralBoundedSolidFace* nullFaceRef,
        _SetOperationContext& ctx, int op,
        FaceList& cutFaces);
    /// BORROW: `solidRef`: solid of the caller, read or edited in place; never deleted here.
    /// ARENA: `faceARef`: face of the solid's `polygonsList`; deleted with the solid.
    /// ARENA: `faceBRef`: face of `solid`; retired here, it can be read until the solid is deleted.
    static void glue(PolyhedralBoundedSolid* solidRef,
        _PolyhedralBoundedSolidFace* faceARef,
        _PolyhedralBoundedSolidFace* faceBRef);
    /// BORROW: `heRef`, `backRef`: valid during the call; never deleted here.
    static bool isSegmentOf(_PolyhedralBoundedSolidHalfEdge* heRef,
        _PolyhedralBoundedSolidHalfEdge* backRef);
};

#endif
