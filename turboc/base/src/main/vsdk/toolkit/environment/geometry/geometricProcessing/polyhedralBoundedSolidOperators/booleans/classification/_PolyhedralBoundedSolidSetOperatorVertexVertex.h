//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#ifndef ___PBS_ST_OPRTR_VRTX_VRTX__
#define ___PBS_ST_OPRTR_VRTX_VRTX__

#include <stddef.h>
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
    _PolyhedralBoundedSolidVertex* va;
    _PolyhedralBoundedSolidVertex* vb;

public:
    _PolyhedralBoundedSolidSetOperatorVertexVertex() : va(NULL), vb(NULL) {}

    String toString() const;

    _PolyhedralBoundedSolidVertex *getVa() const { return va; }
    void setVa(_PolyhedralBoundedSolidVertex *value) { va = value; }
    _PolyhedralBoundedSolidVertex *getVb() const { return vb; }
    void setVb(_PolyhedralBoundedSolidVertex *value) { vb = value; }
};

#endif
