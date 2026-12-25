//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "java/util/TreeMap.txx"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidStructuralCopy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

PolyhedralBoundedSolidStructuralCopy::PolyhedralBoundedSolidStructuralCopy()
{
}

PolyhedralBoundedSolid* PolyhedralBoundedSolidStructuralCopy::copy(
    PolyhedralBoundedSolid* source)
{
    PolyhedralBoundedSolid* target;
    TreeMap<_PolyhedralBoundedSolidVertex*,
        _PolyhedralBoundedSolidVertex*> vertices;
    TreeMap<_PolyhedralBoundedSolidEdge*,
        _PolyhedralBoundedSolidEdge*> edges;
    TreeMap<_PolyhedralBoundedSolidHalfEdge*,
        _PolyhedralBoundedSolidHalfEdge*> halfEdges;
    long i;
    long j;
    long k;

    if ( source == NULL ) {
        return NULL;
    }

    target = new PolyhedralBoundedSolid();

    for ( i = 0; i < source->getVerticesList().size(); i++ ) {
        _PolyhedralBoundedSolidVertex* v = source->getVerticesList().get(i);
        _PolyhedralBoundedSolidVertex* c = new _PolyhedralBoundedSolidVertex(
            v->getPosition(), v->getId());
        target->getVerticesList().add(c);
        c->setDebugColor(v->getDebugColor());
        vertices.put(v, c);
    }
    for ( i = 0; i < source->getEdgesList().size(); i++ ) {
        _PolyhedralBoundedSolidEdge* e = source->getEdgesList().get(i);
        _PolyhedralBoundedSolidEdge* c = new _PolyhedralBoundedSolidEdge();
        target->getEdgesList().add(c);
        c->setId(e->getId());
        c->setDebugColor(e->getDebugColor());
        edges.put(e, c);
    }
    for ( i = 0; i < source->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* f = source->getPolygonsList().get(i);
        _PolyhedralBoundedSolidFace* cf = new _PolyhedralBoundedSolidFace(
            target, f->getId());
        target->getPolygonsList().add(cf);
        for ( j = 0; j < f->getBoundariesList().size(); j++ ) {
            _PolyhedralBoundedSolidLoop* l = f->getBoundariesList().get(j);
            _PolyhedralBoundedSolidLoop* cl = new _PolyhedralBoundedSolidLoop(
                cf);
            for ( k = 0; k < l->getHalfEdgesList().size(); k++ ) {
                _PolyhedralBoundedSolidHalfEdge* he = l->getHalfEdgesList().get(k);
                _PolyhedralBoundedSolidHalfEdge* ch =
                    new _PolyhedralBoundedSolidHalfEdge(
                        mapVertex(vertices, target, he->getStartingVertex()), cl);
                ch->setId(he->getId());
                if ( he->getParentEdge() == NULL ) {
                    ch->setParentEdge(NULL);
                }
                else {
                    ch->setParentEdge(mapEdge(edges, target, he->getParentEdge()));
                }
                cl->getHalfEdgesList().add(ch);
                halfEdges.put(he, ch);
            }
            cl->setBoundaryStartHalfEdge(halfEdges.getOrDefault(
                l->getBoundaryStartHalfEdge(), (_PolyhedralBoundedSolidHalfEdge*)NULL));
        }
    }
    TreeSet<_PolyhedralBoundedSolidEdge*> edgeSet = edges.keySet();
    ArrayList<_PolyhedralBoundedSolidEdge*> edgeKeys(edgeSet.iterator());
    for ( i = 0; i < edgeKeys.size(); i++ ) {
        _PolyhedralBoundedSolidEdge* key = edgeKeys.get(i);
        _PolyhedralBoundedSolidEdge* value = *edges.get(key);
        value->setRightHalf(halfEdges.getOrDefault(
            key->getRightHalf(), (_PolyhedralBoundedSolidHalfEdge*)NULL));
        value->setLeftHalf(halfEdges.getOrDefault(
            key->getLeftHalf(), (_PolyhedralBoundedSolidHalfEdge*)NULL));
    }
    TreeSet<_PolyhedralBoundedSolidVertex*> vertexSet = vertices.keySet();
    ArrayList<_PolyhedralBoundedSolidVertex*> vertexKeys(
        vertexSet.iterator());
    for ( i = 0; i < vertexKeys.size(); i++ ) {
        _PolyhedralBoundedSolidVertex* vertexKey = vertexKeys.get(i);
        (*vertices.get(vertexKey))->setEmanatingHalfEdge(halfEdges.getOrDefault(vertexKey->getEmanatingHalfEdge(),
                (_PolyhedralBoundedSolidHalfEdge*)NULL));
    }
    target->setMaxVertexId(source->getMaxVertexId());
    target->setMaxFaceId(source->getMaxFaceId());
    target->setValidationState(source->isValid());
    return target;
}

/** A vertex referenced by a loop but missing from the vertex list. */
_PolyhedralBoundedSolidVertex* PolyhedralBoundedSolidStructuralCopy::mapVertex(
    TreeMap<_PolyhedralBoundedSolidVertex*,
        _PolyhedralBoundedSolidVertex*>& vertices,
    PolyhedralBoundedSolid* target,
    _PolyhedralBoundedSolidVertex* v)
{
    _PolyhedralBoundedSolidVertex* c = vertices.getOrDefault(v,
        (_PolyhedralBoundedSolidVertex*)NULL);
    if ( c == NULL && v != NULL ) {
        c = new _PolyhedralBoundedSolidVertex(v->getPosition(), v->getId());
        target->getVerticesList().add(c);
        vertices.put(v, c);
    }
    return c;
}

/** An edge referenced by a half-edge but missing from the edge list. */
_PolyhedralBoundedSolidEdge* PolyhedralBoundedSolidStructuralCopy::mapEdge(
    TreeMap<_PolyhedralBoundedSolidEdge*,
        _PolyhedralBoundedSolidEdge*>& edges,
    PolyhedralBoundedSolid* target,
    _PolyhedralBoundedSolidEdge* e)
{
    _PolyhedralBoundedSolidEdge* c = edges.getOrDefault(e,
        (_PolyhedralBoundedSolidEdge*)NULL);
    if ( c == NULL ) {
        c = new _PolyhedralBoundedSolidEdge();
        target->getEdgesList().add(c);
        c->setId(e->getId());
        edges.put(e, c);
    }
    return c;
}
