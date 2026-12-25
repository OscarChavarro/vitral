//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidStructuralCopy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

namespace {

/// ARENA: `keyRef`: node of the source solid; only compared.
/// ARENA (return): value of the map, null when it is not there; deleted with its solid.
template <class K, class V>
V* lookup(java::HashMap<K*, V*>& map, K* keyRef)
{
    /// BORROW: place inside the map; valid until the map changes.
    V** foundRef = map.get(keyRef);
    return foundRef == 0 ? 0 : *foundRef;
}

}

PolyhedralBoundedSolid* PolyhedralBoundedSolidStructuralCopy::copy(
    PolyhedralBoundedSolid* sourceRef)
{
    /// OWN: handed to `parentSolidRef`, returned to the caller.
    PolyhedralBoundedSolid* target;
    java::HashMap<_PolyhedralBoundedSolidVertex*,
        _PolyhedralBoundedSolidVertex*> vertices;
    java::ArrayList<_PolyhedralBoundedSolidVertex*> vertexKeys;
    java::HashMap<_PolyhedralBoundedSolidEdge*,
        _PolyhedralBoundedSolidEdge*> edges;
    java::ArrayList<_PolyhedralBoundedSolidEdge*> edgeKeys;
    java::HashMap<_PolyhedralBoundedSolidHalfEdge*,
        _PolyhedralBoundedSolidHalfEdge*> halfEdges;
    int i;
    int j;
    int k;

    if ( sourceRef == 0 ) {
        return 0;
    }

    target = new PolyhedralBoundedSolid();

    for ( i = 0; i < sourceRef->getVerticesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidVertex* vRef = sourceRef->getVerticesList().get(i);
        /// OWN: handed to list `getVerticesList`, handed to list `vertices`.
        _PolyhedralBoundedSolidVertex* c = new _PolyhedralBoundedSolidVertex(
            vRef->getPosition(), vRef->getId());
        target->getVerticesList().add(c);
        c->setDebugColor(vRef->getDebugColor());
        if ( !vertices.containsKey(vRef) ) {
            vertexKeys.add(vRef);
        }
        vertices.put(vRef, c);
    }
    for ( i = 0; i < sourceRef->getEdgesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidEdge* eRef = sourceRef->getEdgesList().get(i);
        /// OWN: handed to list `getEdgesList`, handed to list `edges`.
        _PolyhedralBoundedSolidEdge* c = new _PolyhedralBoundedSolidEdge();
        target->getEdgesList().add(c);
        c->setId(eRef->getId());
        c->setDebugColor(eRef->getDebugColor());
        if ( !edges.containsKey(eRef) ) {
            edgeKeys.add(eRef);
        }
        edges.put(eRef, c);
    }
    for ( i = 0; i < sourceRef->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* fRef = sourceRef->getPolygonsList().get(i);
        /// OWN: handed to list `getPolygonsList`, handed to `parentFaceRef`.
        _PolyhedralBoundedSolidFace* cf = new _PolyhedralBoundedSolidFace(
            target, fRef->getId());
        target->getPolygonsList().add(cf);
        for ( j = 0; j < fRef->getBoundariesList().size(); j++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidLoop* lRef = fRef->getBoundariesList().get(j);
            /// OWN: handed to `parentLoopRef`.
            _PolyhedralBoundedSolidLoop* cl = new _PolyhedralBoundedSolidLoop(
                cf);
            for ( k = 0; k < lRef->getHalfEdgesList().size(); k++ ) {
                /// BORROW: result of `CircularArrayList::get`; valid in this function; never
                /// deleted here.
                _PolyhedralBoundedSolidHalfEdge* heRef = lRef->getHalfEdgesList().get(k);
                /// OWN: handed to list `getHalfEdgesList`, handed to list `halfEdges`.
                _PolyhedralBoundedSolidHalfEdge* ch =
                    new _PolyhedralBoundedSolidHalfEdge(
                        mapVertex(vertices, vertexKeys, target,
                            heRef->getStartingVertex()),
                        cl);
                ch->setId(heRef->getId());
                ch->setParentEdge(heRef->getParentEdge() == 0 ? 0 :
                    mapEdge(edges, edgeKeys, target, heRef->getParentEdge()));
                cl->getHalfEdgesList().add(ch);
                halfEdges.put(heRef, ch);
            }
            cl->setBoundaryStartHalfEdge(lookup(halfEdges,
                lRef->getBoundaryStartHalfEdge()));
        }
    }
    for ( i = 0; i < edgeKeys.size(); i++ ) {
        /// BORROW: element of `edgeKeys`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidEdge* keyRef = edgeKeys.get(i);
        /// BORROW: result of `lookup`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidEdge* valueRef = lookup(edges, keyRef);
        valueRef->setRightHalf(lookup(halfEdges, keyRef->getRightHalf()));
        valueRef->setLeftHalf(lookup(halfEdges, keyRef->getLeftHalf()));
    }
    for ( i = 0; i < vertexKeys.size(); i++ ) {
        /// BORROW: element of `vertexKeys`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidVertex* keyRef = vertexKeys.get(i);
        lookup(vertices, keyRef)->setEmanatingHalfEdge(lookup(halfEdges,
            keyRef->getEmanatingHalfEdge()));
    }
    target->setMaxVertexId(sourceRef->getMaxVertexId());
    target->setMaxFaceId(sourceRef->getMaxFaceId());
    target->setValidationState(sourceRef->isValid());
    return target;
}

_PolyhedralBoundedSolidVertex* PolyhedralBoundedSolidStructuralCopy::mapVertex(
    java::HashMap<_PolyhedralBoundedSolidVertex*,
        _PolyhedralBoundedSolidVertex*>& vertices,
    java::ArrayList<_PolyhedralBoundedSolidVertex*>& vertexKeys,
    PolyhedralBoundedSolid* targetRef,
    _PolyhedralBoundedSolidVertex* vRef)
{
    /// OWN: handed to list `getVerticesList`, handed to list `vertices`, returned to the caller.
    _PolyhedralBoundedSolidVertex* c = lookup(vertices, vRef);
    if ( c == 0 && vRef != 0 ) {
        c = new _PolyhedralBoundedSolidVertex(vRef->getPosition(), vRef->getId());
        targetRef->getVerticesList().add(c);
        if ( !vertices.containsKey(vRef) ) {
            vertexKeys.add(vRef);
        }
        vertices.put(vRef, c);
    }
    return c;
}

_PolyhedralBoundedSolidEdge* PolyhedralBoundedSolidStructuralCopy::mapEdge(
    java::HashMap<_PolyhedralBoundedSolidEdge*,
        _PolyhedralBoundedSolidEdge*>& edges,
    java::ArrayList<_PolyhedralBoundedSolidEdge*>& edgeKeys,
    PolyhedralBoundedSolid* targetRef,
    _PolyhedralBoundedSolidEdge* eRef)
{
    /// OWN: handed to list `getEdgesList`, handed to list `edges`, returned to the caller.
    _PolyhedralBoundedSolidEdge* c = lookup(edges, eRef);
    if ( c == 0 ) {
        c = new _PolyhedralBoundedSolidEdge();
        targetRef->getEdgesList().add(c);
        c->setId(eRef->getId());
        if ( !edges.containsKey(eRef) ) {
            edgeKeys.add(eRef);
        }
        edges.put(eRef, c);
    }
    return c;
}
