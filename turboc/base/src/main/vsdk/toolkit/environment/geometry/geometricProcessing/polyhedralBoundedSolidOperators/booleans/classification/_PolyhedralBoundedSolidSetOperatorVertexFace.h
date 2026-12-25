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
    _PolyhedralBoundedSolidVertex* v;
    _PolyhedralBoundedSolidFace* f;

public:
    _PolyhedralBoundedSolidSetOperatorVertexFace() : v(NULL), f(NULL) {}

    String toString() const;

    _PolyhedralBoundedSolidVertex *getV() const { return v; }
    void setV(_PolyhedralBoundedSolidVertex *value) { v = value; }
    _PolyhedralBoundedSolidFace *getF() const { return f; }
    void setF(_PolyhedralBoundedSolidFace *value) { f = value; }
};

#endif
