#include <stddef.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fallbacks/_PolyhedralBoundedSolidIdNamespace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

_PolyhedralBoundedSolidIdNamespace::_PolyhedralBoundedSolidIdNamespace()
    : nextVertexIdValue(0), nextFaceIdValue(0)
{
}

_PolyhedralBoundedSolidIdNamespace::_PolyhedralBoundedSolidIdNamespace(
    PolyhedralBoundedSolid* solidARef, PolyhedralBoundedSolid* solidBRef)
{
    int maxV;
    int maxF;

    maxV = solidARef->getMaxVertexId();
    if ( solidBRef->getMaxVertexId() > maxV ) {
        maxV = solidBRef->getMaxVertexId();
    }
    maxF = solidARef->getMaxFaceId();
    if ( solidBRef->getMaxFaceId() > maxF ) {
        maxF = solidBRef->getMaxFaceId();
    }

    nextVertexIdValue = maxV + 1;
    nextFaceIdValue = maxF + 1;
}

int _PolyhedralBoundedSolidIdNamespace::nextVertexId(
    PolyhedralBoundedSolid* solidARef, PolyhedralBoundedSolid* solidBRef)
{
    int id;

    id = nextVertexIdValue;
    nextVertexIdValue++;

    if ( id > solidARef->getMaxVertexId() ) {
        solidARef->setMaxVertexId(id);
    }
    if ( id > solidBRef->getMaxVertexId() ) {
        solidBRef->setMaxVertexId(id);
    }

    return id;
}

int _PolyhedralBoundedSolidIdNamespace::nextFaceId(
    PolyhedralBoundedSolid* solidARef, PolyhedralBoundedSolid* solidBRef)
{
    int id;

    id = nextFaceIdValue;
    nextFaceIdValue++;

    if ( id > solidARef->getMaxFaceId() ) {
        solidARef->setMaxFaceId(id);
    }
    if ( id > solidBRef->getMaxFaceId() ) {
        solidBRef->setMaxFaceId(id);
    }

    return id;
}

int _PolyhedralBoundedSolidIdNamespace::nextFaceId(PolyhedralBoundedSolid* solidRef)
{
    int id;

    id = nextFaceIdValue;
    nextFaceIdValue++;

    if ( id > solidRef->getMaxFaceId() ) {
        solidRef->setMaxFaceId(id);
    }

    return id;
}

int _PolyhedralBoundedSolidIdNamespace::peekNextVertexId() const
{
    return nextVertexIdValue;
}

int _PolyhedralBoundedSolidIdNamespace::peekNextFaceId() const
{
    return nextFaceIdValue;
}

void _PolyhedralBoundedSolidIdNamespace::updmaxnames(
    PolyhedralBoundedSolid* solidToUpdateRef, PolyhedralBoundedSolid* referenceSolidRef)
{
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidVertex* vRef;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidFace* fRef;
    long i;

    for ( i = 0; i < solidToUpdateRef->getVerticesList().size(); i++ ) {
        vRef = solidToUpdateRef->getVerticesList().get(i);
        vRef->setId(vRef->getId() + referenceSolidRef->getMaxVertexId());
        if ( vRef->getId() > solidToUpdateRef->getMaxVertexId() ) {
            solidToUpdateRef->setMaxVertexId(vRef->getId());
        }
    }

    for ( i = 0; i < solidToUpdateRef->getPolygonsList().size(); i++ ) {
        fRef = solidToUpdateRef->getPolygonsList().get(i);
        fRef->setId(fRef->getId() + referenceSolidRef->getMaxFaceId());
        if ( fRef->getId() > solidToUpdateRef->getMaxFaceId() ) {
            solidToUpdateRef->setMaxFaceId(fRef->getId());
        }
    }
}

int _PolyhedralBoundedSolidIdNamespace::nextVertexId(
    PolyhedralBoundedSolid* currentRef, PolyhedralBoundedSolid* otherRef,
    _PolyhedralBoundedSolidIdNamespace* nsRef)
{
    int a;
    int b;

    if ( nsRef != NULL ) {
        return nsRef->nextVertexId(currentRef, otherRef);
    }
    a = currentRef->getMaxVertexId();
    b = otherRef->getMaxVertexId();
    return (b > a ? b : a) + 1;
}
