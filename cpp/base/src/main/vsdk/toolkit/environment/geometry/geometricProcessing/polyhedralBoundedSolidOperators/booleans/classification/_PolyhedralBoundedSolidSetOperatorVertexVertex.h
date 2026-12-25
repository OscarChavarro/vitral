//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#ifndef ___POLYHEDRAL_BOUNDED_SOLID_SET_OPERATOR_VERTEX_VERTEX__
#define ___POLYHEDRAL_BOUNDED_SOLID_SET_OPERATOR_VERTEX_VERTEX__

#include "java/lang/String.h"

class _PolyhedralBoundedSolidVertex;

/**
Stores one vertex/vertex coincidence from the `sonvv` set introduced by
program [MANT1988].15.1.

C++ counterpart of Java's `_PolyhedralBoundedSolidSetOperatorVertexVertex`
(a plain record here).
*/
class _PolyhedralBoundedSolidSetOperatorVertexVertex {
private:
    /// ARENA: vertex of the solid's `verticesList`; deleted with the solid.
    _PolyhedralBoundedSolidVertex* vaRef;
    /// ARENA: vertex of the solid's `verticesList`; deleted with the solid.
    _PolyhedralBoundedSolidVertex* vbRef;

public:

    _PolyhedralBoundedSolidSetOperatorVertexVertex() : vaRef(nullptr), vbRef(nullptr) {}

    java::String toString() const;

    /// ARENA (return): vertex of the solid's `verticesList`; deleted with the solid.
    _PolyhedralBoundedSolidVertex *getVa() const { return vaRef; }
    /// ARENA: `valueRef`: vertex of the solid's `verticesList`; deleted with the solid.
    void setVa(_PolyhedralBoundedSolidVertex *valueRef) { vaRef = valueRef; }
    /// ARENA (return): vertex of the solid's `verticesList`; deleted with the solid.
    _PolyhedralBoundedSolidVertex *getVb() const { return vbRef; }
    /// ARENA: `valueRef`: vertex of the solid's `verticesList`; deleted with the solid.
    void setVb(_PolyhedralBoundedSolidVertex *valueRef) { vbRef = valueRef; }
};

#endif
