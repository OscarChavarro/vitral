//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#ifndef ___PBS_ST_OPRTR_VRTX_FC__
#define ___PBS_ST_OPRTR_VRTX_FC__

#include <stddef.h>
#include "java/lang/String.h"

class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidVertex;

/**
Stores one vertex/face coincidence from the `sonva`/`sonvb` sets introduced by
program [MANT1988].15.1.

C++ counterpart of Java's `_PolyhedralBoundedSolidSetOperatorVertexFace`
(a plain record here: Java derives it from `_PolyhedralBoundedSolidOperator`
without using it).
*/
class _PolyhedralBoundedSolidSetOperatorVertexFace {
private:
    /// ARENA: vertex of the solid's `verticesList`; deleted with the solid.
    _PolyhedralBoundedSolidVertex* vRef;
    /// ARENA: face of the solid's `polygonsList`; deleted with the solid.
    _PolyhedralBoundedSolidFace* fRef;

public:
    _PolyhedralBoundedSolidSetOperatorVertexFace() : vRef(NULL), fRef(NULL) {}

    String toString() const;

    /// ARENA (return): vertex of the solid's `verticesList`; deleted with the solid.
    _PolyhedralBoundedSolidVertex *getV() const { return vRef; }
    /// ARENA: `valueRef`: vertex of the solid's `verticesList`; deleted with the solid.
    void setV(_PolyhedralBoundedSolidVertex *valueRef) { vRef = valueRef; }
    /// ARENA (return): face of the solid's `polygonsList`; deleted with the solid.
    _PolyhedralBoundedSolidFace *getF() const { return fRef; }
    /// ARENA: `valueRef`: face of the solid's `polygonsList`; deleted with the solid.
    void setF(_PolyhedralBoundedSolidFace *valueRef) { fRef = valueRef; }
};

#endif
