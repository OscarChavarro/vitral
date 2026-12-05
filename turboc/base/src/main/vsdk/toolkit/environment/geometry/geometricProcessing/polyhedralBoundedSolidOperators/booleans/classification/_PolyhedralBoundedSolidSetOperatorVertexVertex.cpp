#include "java/lang/String.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetOperatorVertexVertex.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

String _PolyhedralBoundedSolidSetOperatorVertexVertex::toString() const
{
    String msg = "(" + String(va->toString().c_str()) + ") / (" +
        vb->toString().c_str() + "}";
    return String(msg.c_str());
}
