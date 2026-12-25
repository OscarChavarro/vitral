#include "java/lang/String.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetOperatorVertexFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

String _PolyhedralBoundedSolidSetOperatorVertexFace::toString() const
{
    String msg = "{" + String(vRef->toString().c_str()) + " / " +
        fRef->toString().c_str() + "}";
    return String(msg.c_str());
}
