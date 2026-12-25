#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/stepCad/reader/_StepSolidBuilder.h"

#include "java/lang/IllegalStateException.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/io/geometry/stepCad/reader/_StepTokenizer.h"

_StepSolidBuilder::_StepSolidBuilder(const _StepEntityMap& inEntities)
    : entities(inEntities)
{
    this->unitToMetre = detectLengthUnitScale();
}

PolyhedralBoundedSolid* _StepSolidBuilder::build(const _StepEntityMap& entities)
{
    _StepSolidBuilder builder(entities);
    return builder.buildInternal();
}

//=================================================================

PolyhedralBoundedSolid* _StepSolidBuilder::buildInternal()
{
    /// BORROW: result of `_StepSolidBuilder::require`; valid in this function; never deleted here.
    _StepEntity* shellRef = require(findClosedShellId(), "CLOSED_SHELL");
    java::ArrayList<_StepEntity*> faces =
        referenced(shellRef->getParams().get(1), "ADVANCED_FACE");

    collectEdgeCurveEndpoints(faces);

    /// OWN: deleted in this function, handed to `parentSolidRef`, returned to the caller.
    PolyhedralBoundedSolid* solid = new PolyhedralBoundedSolid();

    // C++ port: Java leaves a half-built solid to the garbage collector
    // when a pass throws
    try {
        pass1CreateVertices(solid);
        pass2CreateFacesAndHalfEdges(solid, faces);
        pass3WireEdges(solid);
        pass4SetEmanatingHalfEdges();
    }
    catch ( ... ) {
        delete solid;
        throw;
    }

    solid->setMaxVertexId((int)solid->getVerticesList().size());
    solid->setMaxFaceId((int)faces.size());
    return solid;
}

//=================================================================
//= TRAVERSAL =====================================================

int _StepSolidBuilder::findClosedShellId()
{
    java::ArrayList<int> ids = entities.keysInJavaOrder();
    long int i;
    for ( i = 0; i < ids.size(); i++ ) {
        /// BORROW: result of `_StepEntityMap::get`; valid in this function; never deleted here.
        _StepEntity* eRef = entities.get(ids.get(i));
        if ( eRef->getName().equals("MANIFOLD_SOLID_BREP") ) {
            return _StepTokenizer::parseRef(eRef->getParams().get(1));
        }
    }
    throw java::IllegalStateException(
        "STEP file contains no MANIFOLD_SOLID_BREP entity.");
}

/** The entities of an aggregate of references, of the expected type. */
java::ArrayList<_StepEntity*> _StepSolidBuilder::referenced(
    const java::String& aggregate, const java::String& expectedName)
{
    java::ArrayList<java::String> tokens =
        _StepTokenizer::parseAggregate(aggregate);
    java::ArrayList<_StepEntity*> result;
    long int i;
    for ( i = 0; i < tokens.size(); i++ ) {
        result.add(require(_StepTokenizer::parseRef(tokens.get(i)),
            expectedName));
    }
    return result;
}

/**
The EDGE_LOOPs of the FACE_OUTER_BOUNDs and FACE_BOUNDs of the face;
bounds that are not in the file are skipped.
*/
java::ArrayList<_StepEntity*> _StepSolidBuilder::loopsOf(_StepEntity* faceRef)
{
    java::ArrayList<java::String> boundTokens =
        _StepTokenizer::parseAggregate(faceRef->getParams().get(1));
    java::ArrayList<_StepEntity*> loops;
    long int i;
    for ( i = 0; i < boundTokens.size(); i++ ) {
        /// BORROW: result of `_StepEntityMap::get`; valid in this function; never deleted here.
        _StepEntity* boundRef =
            entities.get(_StepTokenizer::parseRef(boundTokens.get(i)));
        if ( boundRef != nullptr ) {
            loops.add(require(_StepTokenizer::parseRef(boundRef->getParams().get(1)),
                "EDGE_LOOP"));
        }
    }
    return loops;
}

java::ArrayList<_StepEntity*> _StepSolidBuilder::orientedEdgesOf(
    _StepEntity* loopRef)
{
    return referenced(loopRef->getParams().get(1), "ORIENTED_EDGE");
}

int _StepSolidBuilder::edgeCurveId(_StepEntity* orientedEdgeRef)
{
    return _StepTokenizer::parseRef(orientedEdgeRef->getParams().get(3));
}

/**
Collects the start and end VERTEX_POINT of every EDGE_CURVE of the faces,
so that Pass 2 can resolve vertex references without re-traversal.
Vertex positions come only from EDGE_CURVE params[1] and params[2]; the
geometry entity in params[3] does not affect the topology.
*/
void _StepSolidBuilder::collectEdgeCurveEndpoints(
    const java::ArrayList<_StepEntity*>& faces)
{
    long int i;
    long int j;
    long int k;
    for ( i = 0; i < faces.size(); i++ ) {
        java::ArrayList<_StepEntity*> loops = loopsOf(faces.get(i));
        for ( j = 0; j < loops.size(); j++ ) {
            java::ArrayList<_StepEntity*> orientedEdges =
                orientedEdgesOf(loops.get(j));
            for ( k = 0; k < orientedEdges.size(); k++ ) {
                int ecId = edgeCurveId(orientedEdges.get(k));
                if ( ecStartVpId.containsKey(ecId) ) {
                    continue;
                }
                /// BORROW: result of `_StepSolidBuilder::require`; valid in this function; never
                /// deleted here.
                _StepEntity* ecRef = require(ecId, "EDGE_CURVE");
                ecStartVpId.put(ecId, _StepTokenizer::parseRef(ecRef->getParams().get(1)));
                ecEndVpId.put(ecId, _StepTokenizer::parseRef(ecRef->getParams().get(2)));
                edgeCurveIds.add(ecId);
            }
        }
    }
}

//=================================================================
//= PASS 1: VERTICES ==============================================

void _StepSolidBuilder::pass1CreateVertices(PolyhedralBoundedSolid* solidRef)
{
    // The start vertices, then the end vertices, each once
    long int i;
    for ( i = 0; i < edgeCurveIds.size(); i++ ) {
        createVertex(solidRef, *ecStartVpId.get(edgeCurveIds.get(i)));
    }
    for ( i = 0; i < edgeCurveIds.size(); i++ ) {
        createVertex(solidRef, *ecEndVpId.get(edgeCurveIds.get(i)));
    }
}

/** Creates the vertex of the VERTEX_POINT, numbered next, if it is new. */
void _StepSolidBuilder::createVertex(PolyhedralBoundedSolid* solidRef, int vpId)
{
    if ( vertexByVpId.containsKey(vpId) ) {
        return;
    }
    // C++ port: the vertex does not list itself in its solid
    /// OWN: handed to list `getVerticesList`, handed to list `vertexByVpId`.
    _PolyhedralBoundedSolidVertex* v = new _PolyhedralBoundedSolidVertex(
        resolveVertexPosition(vpId), (int)vertexByVpId.size() + 1);
    solidRef->getVerticesList().add(v);
    vertexByVpId.put(vpId, v);
}

Vector3Dd _StepSolidBuilder::resolveVertexPosition(int vpId)
{
    /// BORROW: result of `_StepSolidBuilder::require`; valid in this function; never deleted here.
    _StepEntity* vpRef = require(vpId, "VERTEX_POINT");
    int cpId = _StepTokenizer::parseRef(vpRef->getParams().get(1));
    /// BORROW: result of `_StepSolidBuilder::require`; valid in this function; never deleted here.
    _StepEntity* cpRef = require(cpId, "CARTESIAN_POINT");
    java::ArrayList<java::String> coords =
        _StepTokenizer::parseAggregate(cpRef->getParams().get(1));
    double x = _StepTokenizer::parseDouble(coords.get(0)) * unitToMetre;
    double y = _StepTokenizer::parseDouble(coords.get(1)) * unitToMetre;
    double z = _StepTokenizer::parseDouble(coords.get(2)) * unitToMetre;
    return Vector3Dd(x, y, z);
}

/**
Scans the entity map for a compound entity that declares both
LENGTH_UNIT and SI_UNIT, and returns the scale factor of its SI prefix
to convert to metres: 1.0 (metres) when there is no such entity or the
prefix is `$` or unrecognised.
*/
double _StepSolidBuilder::detectLengthUnitScale()
{
    java::ArrayList<int> ids = entities.keysInJavaOrder();
    long int i;
    for ( i = 0; i < ids.size(); i++ ) {
        /// BORROW: result of `_StepEntityMap::get`; valid in this function; never deleted here.
        _StepEntity* eRef = entities.get(ids.get(i));
        if ( !eRef->getName().equals(_StepEntity::COMPLEX_NAME) ) {
            continue;
        }
        java::String body = eRef->getParams().get(0);
        int siPos = body.indexOf(java::String("SI_UNIT("));
        if ( !body.contains("LENGTH_UNIT") || siPos < 0 ) {
            continue;
        }
        // SI_UNIT(prefix,name), where prefix is $ or an enum like .MILLI.
        int open = siPos + java::String("SI_UNIT(").length();
        int close = body.indexOf(')', open);
        if ( close < 0 ) {
            continue;
        }
        java::String siParams = body.substring(open, close);
        int comma = siParams.indexOf(',');
        java::String prefix = comma >= 0 ? siParams.substring(0, comma) : siParams;
        return siPrefixToScale(prefix.trim());
    }
    return 1.0;
}

double _StepSolidBuilder::siPrefixToScale(const java::String& prefix)
{
    if ( prefix.equals(".ATTO.") ) return 1e-18;
    if ( prefix.equals(".FEMTO.") ) return 1e-15;
    if ( prefix.equals(".PICO.") ) return 1e-12;
    if ( prefix.equals(".NANO.") ) return 1e-9;
    if ( prefix.equals(".MICRO.") ) return 1e-6;
    if ( prefix.equals(".MILLI.") ) return 1e-3;
    if ( prefix.equals(".CENTI.") ) return 1e-2;
    if ( prefix.equals(".DECI.") ) return 1e-1;
    if ( prefix.equals(".DECA.") ) return 1e1;
    if ( prefix.equals(".HECTO.") ) return 1e2;
    if ( prefix.equals(".KILO.") ) return 1e3;
    if ( prefix.equals(".MEGA.") ) return 1e6;
    if ( prefix.equals(".GIGA.") ) return 1e9;
    if ( prefix.equals(".TERA.") ) return 1e12;
    return 1.0;   // $ or unrecognised = metres
}

//=================================================================
//= PASS 2: FACES, LOOPS, HALF-EDGES ==============================

void _StepSolidBuilder::pass2CreateFacesAndHalfEdges(
    PolyhedralBoundedSolid* solidRef,
    const java::ArrayList<_StepEntity*>& faces)
{
    int faceSeqId = 1;
    long int i;
    long int j;
    for ( i = 0; i < faces.size(); i++ ) {
        /// BORROW: element of `faces`; valid in this function; never deleted here.
        _StepEntity* faceEntityRef = faces.get(i);
        // C++ port: the face does not list itself in its solid
        /// OWN: handed to list `getPolygonsList`, handed to `parentFaceRef`.
        _PolyhedralBoundedSolidFace* face =
            new _PolyhedralBoundedSolidFace(solidRef, faceSeqId);
        solidRef->getPolygonsList().add(face);
        faceSeqId++;
        bool faceSameSense = parseFaceSameSense(faceEntityRef);
        java::ArrayList<_StepEntity*> loops = loopsOf(faceEntityRef);
        for ( j = 0; j < loops.size(); j++ ) {
            buildLoop(face, loops.get(j), faceSameSense);
        }
    }
}

/**
Reads ADVANCED_FACE param[3] (same_sense flag).
Returns true when the face normal agrees with the underlying surface
normal (.T.), false when it is reversed (.F.).  Any parse failure
defaults to true (no flip).
*/
bool _StepSolidBuilder::parseFaceSameSense(_StepEntity* faceEntityRef)
{
    if ( faceEntityRef->getParams().size() < 4 ) {
        return true;
    }
    return !(faceEntityRef->getParams().get(3).trim().equals(".F."));
}

void _StepSolidBuilder::buildLoop(_PolyhedralBoundedSolidFace* faceRef,
                                  _StepEntity* loopEntityRef,
                                  bool faceSameSense)
{
    /// OWN: handed to `parentLoopRef`.
    _PolyhedralBoundedSolidLoop* loop =
        new _PolyhedralBoundedSolidLoop(faceRef);

    java::ArrayList<_StepEntity*> orientedEdges = orientedEdgesOf(loopEntityRef);
    long int i;
    for ( i = 0; i < orientedEdges.size(); i++ ) {
        /// BORROW: element of `orientedEdges`; valid in this function; never deleted here.
        _StepEntity* oeRef = orientedEdges.get(i);
        int ecId = edgeCurveId(oeRef);
        // When same_sense = .F. the face normal is flipped, which means
        // the loop traversal direction is also reversed.  XOR-flipping
        // isForward restores the canonical half-edge direction so that
        // pass3 always sees exactly one .T. (rightHalf) and one .F.
        // (leftHalf) per EDGE_CURVE.
        bool isForward =
            oeRef->getParams().get(4).trim().equals(".T.") == faceSameSense;

        int vpId = isForward
            ? *ecStartVpId.get(ecId)
            : *ecEndVpId.get(ecId);
        /// BORROW: element of a list; valid in this function; never deleted here.
        _PolyhedralBoundedSolidVertex* vRef = *vertexByVpId.get(vpId);

        /// OWN: handed to list `getHalfEdgesList`, handed to list `halfEdges`, handed to list ``.
        _PolyhedralBoundedSolidHalfEdge* he =
            new _PolyhedralBoundedSolidHalfEdge(vRef, loop);
        loop->getHalfEdgesList().add(he);
        (isForward ? forwardHalfEdge : reverseHalfEdge).put(ecId, he);
        halfEdges.add(he);
    }

    if ( loop->getHalfEdgesList().size() == 0 ) {
        return;
    }

    // When same_sense = .F., the STEP loop is wound in the opposite
    // direction (CW from outside).  The isForward flip above corrects
    // the rightHalf/leftHalf assignment for pass3, but the list order
    // still reflects the CW traversal.  Reversing the list here restores
    // CCW winding for rendering without affecting the per-edge
    // orientations already recorded.
    if ( !faceSameSense ) {
        loop->getHalfEdgesList().reverse();
    }

    loop->setBoundaryStartHalfEdge(loop->getHalfEdgesList().get(0));
}

//=================================================================
//= PASS 3: EDGE WIRING ===========================================

void _StepSolidBuilder::pass3WireEdges(PolyhedralBoundedSolid* solidRef)
{
    long int i;
    for ( i = 0; i < edgeCurveIds.size(); i++ ) {
        int ecId = edgeCurveIds.get(i);
        /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* const* rightSlotRef =
            forwardHalfEdge.get(ecId);
        /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* const* leftSlotRef =
            reverseHalfEdge.get(ecId);
        if ( rightSlotRef == nullptr || leftSlotRef == nullptr ) {
            throw java::IllegalStateException(
                java::String("EDGE_CURVE #") + java::String::valueOf(ecId) +
                " is not referenced by exactly two ORIENTED_EDGEs " +
                "with opposite orientations.");
        }
        // C++ port: the edge does not list itself in its solid
        /// OWN: handed to list `getEdgesList`, handed to `parentEdgeRef`.
        _PolyhedralBoundedSolidEdge* edge = new _PolyhedralBoundedSolidEdge();
        solidRef->getEdgesList().add(edge);
        edge->setRightHalf(*rightSlotRef);
        edge->setLeftHalf(*leftSlotRef);
        edge->getRightHalf()->setParentEdge(edge);
        edge->getLeftHalf()->setParentEdge(edge);
    }
}

//=================================================================
//= PASS 4: EMANATING HALF-EDGE ===================================

void _StepSolidBuilder::pass4SetEmanatingHalfEdges()
{
    long int i;
    for ( i = 0; i < halfEdges.size(); i++ ) {
        /// BORROW: element of `halfEdges`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef = halfEdges.get(i);
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidVertex* vRef = heRef->getStartingVertex();
        if ( vRef->getEmanatingHalfEdge() == nullptr ) {
            vRef->setEmanatingHalfEdge(heRef);
        }
    }
}

//=================================================================
//= UTILITIES =====================================================

_StepEntity* _StepSolidBuilder::require(int id, const java::String& expectedName)
{
    /// BORROW: result of `_StepEntityMap::get`; valid in this function; never deleted here.
    _StepEntity* eRef = entities.get(id);
    if ( eRef == nullptr ) {
        throw java::IllegalStateException(
            java::String("Expected entity #") + java::String::valueOf(id) +
            " (" + expectedName + ") but it was not found.");
    }
    if ( !expectedName.equals(eRef->getName()) ) {
        throw java::IllegalStateException(
            java::String("Entity #") + java::String::valueOf(id) +
            " expected to be " + expectedName +
            " but is " + eRef->getName() + ".");
    }
    return eRef;
}
