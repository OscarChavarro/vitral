#include "java/lang/Math.h"
#include "java/lang/RuntimeException.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/_PolyhedralBoundedSolidFaceTriangulator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidMeshConstructions.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadModel.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidBuilder.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidConverter.h"

PolyhedralBoundedSolid *
SketchpadSolidConverter::toBoundedSolid(const java::ArrayList<Vector3Dd> &positions,
    const java::ArrayList<java::ArrayList<int> > &faces, java::String &outProblem)
{
    try {
        /// OWN: new solid; handed over to the caller.
        PolyhedralBoundedSolid *result =
            PolyhedralBoundedSolidMeshConstructions::createFromPolygonMesh(positions, faces);
        if ( result == nullptr ) {
            outProblem = "the solid has no faces";
        }
        return result;
    }
    catch ( const java::RuntimeException &problem ) {
        outProblem = problem.getMessage();
    }
    return nullptr;
}

static void
markExternal(SketchpadModel &model, int id)
{
    model.get(id)->setExternal(true);
}

/** Fills a drawing with a copy of a solid whose faces have one loop each */
static SketchpadResult
addSolid(SketchpadModel &model, int pictureId, PolyhedralBoundedSolid &solid,
    const java::HashMap<_PolyhedralBoundedSolidEdge *, bool> &trueEdges)
{
    java::HashMap<_PolyhedralBoundedSolidVertex *, int> pointIds;
    for ( long i = 0; i < solid.getVerticesList().size(); i++ ) {
        /// BORROW: vertex of `solid`; never deleted here.
        _PolyhedralBoundedSolidVertex *vertexRef = solid.getVerticesList().get(i);
        const Vector3Dd &p = vertexRef->getPosition();
        const int id = model.addPoint3(pictureId, p.x(), p.y(), p.z());
        markExternal(model, id);
        pointIds.put(vertexRef, id);
    }
    for ( long i = 0; i < solid.getEdgesList().size(); i++ ) {
        /// BORROW: edge of `solid`; never deleted here.
        _PolyhedralBoundedSolidEdge *edgeRef = solid.getEdgesList().get(i);
        if ( trueEdges.containsKey(edgeRef) ) {
            markExternal(model, model.addLine3(pictureId,
                pointIds.getOrDefault(edgeRef->getLeftHalf()->getStartingVertex(), 0),
                pointIds.getOrDefault(edgeRef->getRightHalf()->getStartingVertex(), 0)));
        }
    }
    java::ArrayList<int> faceIds;
    for ( long i = 0; i < solid.getPolygonsList().size(); i++ ) {
        /// BORROW: loop of a face of `solid`; never deleted here.
        _PolyhedralBoundedSolidLoop *loopRef = solid.getPolygonsList().get(i)->getBoundariesList().get(0);
        /// BORROW: half-edges of `loopRef`; never deleted here.
        _PolyhedralBoundedSolidHalfEdge *startRef = loopRef->getBoundaryStartHalfEdge();
        _PolyhedralBoundedSolidHalfEdge *halfEdgeRef = startRef;
        java::ArrayList<int> loop;
        do {
            loop.add(pointIds.getOrDefault(halfEdgeRef->getStartingVertex(), 0));
            halfEdgeRef = halfEdgeRef->next();
        } while ( halfEdgeRef != startRef );
        const int id = model.addFace3(pictureId, loop);
        markExternal(model, id);
        faceIds.add(id);
    }
    const int solidId = model.addSolid3(pictureId, faceIds);
    markExternal(model, solidId);
    return SketchpadResult::success(solidId);
}

SketchpadResult
SketchpadSolidConverter::importBoundedSolid(SketchpadModel &model, int pictureId, PolyhedralBoundedSolid *solidRef)
{
    if ( model.getPicture(pictureId) == nullptr || !model.getPicture(pictureId)->isThreeDimensional() ) {
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE, "a solid needs a three-dimensional picture");
    }
    if ( solidRef == nullptr || solidRef->getPolygonsList().size() == 0 ) {
        return SketchpadResult::failure(SketchpadResult::NOT_A_SOLID, "the solid is empty");
    }
    SketchpadResult result;
    /// OWN: deleted in this function.
    PolyhedralBoundedSolid *copy = nullptr;
    try {
        copy = solidRef->exportToPolyhedralBoundedSolid();
        java::HashMap<_PolyhedralBoundedSolidEdge *, bool> trueEdges;
        for ( long i = 0; i < copy->getEdgesList().size(); i++ ) {
            trueEdges.put(copy->getEdgesList().get(i), true);
        }
        /// BORROW: elements: faces of `copy`; never deleted here.
        java::ArrayList<_PolyhedralBoundedSolidFace *> withHoles;
        for ( long i = 0; i < copy->getPolygonsList().size(); i++ ) {
            if ( copy->getPolygonsList().get(i)->getBoundariesList().size() > 1 ) {
                withHoles.add(copy->getPolygonsList().get(i));
            }
        }
        for ( long i = 0; i < withHoles.size(); i++ ) {
            _PolyhedralBoundedSolidFaceTriangulator::triangulate(copy, withHoles.get(i));
        }
        for ( long i = 0; i < copy->getPolygonsList().size() && result.isOk(); i++ ) {
            if ( copy->getPolygonsList().get(i)->getBoundariesList().size() != 1 ) {
                result = SketchpadResult::failure(SketchpadResult::NOT_A_SOLID,
                    "a face with holes could not be divided");
            }
        }
        if ( result.isOk() ) {
            result = addSolid(model, pictureId, *copy, trueEdges);
        }
    }
    catch ( const java::RuntimeException &problem ) {
        result = SketchpadResult::failure(SketchpadResult::NOT_A_SOLID, problem.getMessage());
    }
    delete copy;
    if ( result.isOk() ) {
        const SketchpadSolidCheck check = SketchpadSolidBuilder::check(model, result.getId(), false);
        if ( !check.isOk() ) {
            return check.toResult();
        }
    }
    return result;
}
