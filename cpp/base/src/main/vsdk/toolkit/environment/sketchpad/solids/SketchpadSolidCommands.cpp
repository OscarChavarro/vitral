#include <cmath>

#include "java/util/ArrayList.txx"

#include "java/lang/RuntimeException.h"

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadDocument.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidBuilder.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidCommands.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidConverter.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidScene.h"
#include "vsdk/toolkit/environment/sketchpad/topology/SketchpadTopologyEditor.h"

typedef SketchpadSolidBuilder Builder;

/** Opens the command if it can be done here */
SketchpadResult
SketchpadSolidCommands::begin(SketchpadDocument &document)
{
    if ( document.getMode() == SketchpadMode::HISTORICAL_1963 ) {
        return SketchpadResult::failure(SketchpadResult::NOT_IN_THIS_MODE, "the historical mode has no solids");
    }
    if ( !document.getModel().getPicture(document.getCurrentPictureId())->isThreeDimensional() ) {
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE,
            "the current picture is not three-dimensional");
    }
    document.beginCommand();
    return SketchpadResult::success();
}

SketchpadResult
SketchpadSolidCommands::end(SketchpadDocument &document, const SketchpadResult &result)
{
    if ( result.isOk() && document.isSolving() ) {
        document.solve();
    }
    document.endCommand(result.isOk());
    return result;
}

static bool
isPlace(const Vector3Dd &p)
{
    return std::isfinite(p.x()) && std::isfinite(p.y()) && std::isfinite(p.z());
}

static SketchpadResult
badPlace()
{
    return SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT, "the place is not a number");
}

SketchpadResult
SketchpadSolidCommands::createBox(SketchpadDocument &document, const Vector3Dd &base, double width, double depth,
    double height)
{
    const SketchpadResult ready = isPlace(base) ? begin(document) : badPlace();
    return !ready.isOk() ? ready : end(document, Builder::createBox(document.getModel(),
        document.getCurrentPictureId(), base, width, depth, height));
}

SketchpadResult
SketchpadSolidCommands::createPrism(SketchpadDocument &document, const Vector3Dd &base, int sides, double radius,
    double height)
{
    const SketchpadResult ready = isPlace(base) ? begin(document) : badPlace();
    return !ready.isOk() ? ready : end(document, Builder::createPrism(document.getModel(),
        document.getCurrentPictureId(), base, sides, radius, height));
}

SketchpadResult
SketchpadSolidCommands::createPyramid(SketchpadDocument &document, const Vector3Dd &base, int sides, double radius,
    double height)
{
    const SketchpadResult ready = isPlace(base) ? begin(document) : badPlace();
    return !ready.isOk() ? ready : end(document, Builder::createPyramid(document.getModel(),
        document.getCurrentPictureId(), base, sides, radius, height));
}

SketchpadResult
SketchpadSolidCommands::createWedge(SketchpadDocument &document, const Vector3Dd &base, double width, double depth,
    double height)
{
    const SketchpadResult ready = isPlace(base) ? begin(document) : badPlace();
    return !ready.isOk() ? ready : end(document, Builder::createWedge(document.getModel(),
        document.getCurrentPictureId(), base, width, depth, height));
}

SketchpadResult
SketchpadSolidCommands::createChair(SketchpadDocument &document, const Vector3Dd &base, double width, double depth,
    double seatHeight, double height, java::ArrayList<int> &outSolidIds)
{
    const SketchpadResult ready = isPlace(base) ? begin(document) : badPlace();
    return !ready.isOk() ? ready : end(document, Builder::createChair(document.getModel(),
        document.getCurrentPictureId(), base, width, depth, seatHeight, height, outSolidIds));
}

SketchpadResult
SketchpadSolidCommands::createHouse(SketchpadDocument &document, const Vector3Dd &base, double width, double depth,
    double wallHeight, double height, java::ArrayList<int> &outSolidIds)
{
    const SketchpadResult ready = isPlace(base) ? begin(document) : badPlace();
    return !ready.isOk() ? ready : end(document, Builder::createHouse(document.getModel(),
        document.getCurrentPictureId(), base, width, depth, wallHeight, height, outSolidIds));
}

SketchpadResult
SketchpadSolidCommands::createFace(SketchpadDocument &document, const java::ArrayList<int> &pointIds,
    SketchpadSolidCheck &outCheck)
{
    const SketchpadResult ready = begin(document);
    return !ready.isOk() ? ready : end(document, Builder::createFace(document.getModel(),
        document.getCurrentPictureId(), pointIds, outCheck));
}

SketchpadResult
SketchpadSolidCommands::createSolid(SketchpadDocument &document, const java::ArrayList<int> &faceIds,
    bool correctOrientation, SketchpadSolidCheck &outCheck)
{
    const SketchpadResult ready = begin(document);
    return !ready.isOk() ? ready : end(document, Builder::createSolid(document.getModel(),
        document.getCurrentPictureId(), faceIds, correctOrientation, outCheck));
}

SketchpadResult
SketchpadSolidCommands::importSolid(SketchpadDocument &document, PolyhedralBoundedSolid *solidRef)
{
    if ( document.getMode() != SketchpadMode::VITRAL ) {
        return SketchpadResult::failure(SketchpadResult::NOT_IN_THIS_MODE,
            "only the vitral mode takes solids of other modelers");
    }
    const SketchpadResult ready = begin(document);
    return !ready.isOk() ? ready : end(document, SketchpadSolidConverter::importBoundedSolid(document.getModel(),
        document.getCurrentPictureId(), solidRef));
}

SketchpadResult
SketchpadSolidCommands::check(const SketchpadDocument &document, int solidId, bool convexNeeded,
    java::ArrayList<SketchpadSolidCheck> &outChecks)
{
    const SketchpadModel &model = document.getModel();
    outChecks.clear();
    if ( solidId != 0 ) {
        if ( !model.isKind(solidId, SketchpadEntityKind::SOLID3) ) {
            return SketchpadResult::failure(SketchpadResult::UNKNOWN_ENTITY,
                java::String("there is no solid with the id ") + java::String::valueOf(solidId));
        }
        outChecks.add(Builder::check(model, solidId, convexNeeded));
        return SketchpadResult::success(solidId);
    }
    const java::ArrayList<int> solidIds =
        model.getEntities(document.getCurrentPictureId(), SketchpadEntityKind::SOLID3);
    for ( long i = 0; i < solidIds.size(); i++ ) {
        outChecks.add(Builder::check(model, solidIds.get(i), convexNeeded));
    }
    return SketchpadResult::success();
}

// With its faces, lines and points, but not those that other things use
void
SketchpadSolidCommands::removeSolid(SketchpadModel &model, int solidId)
{
    const java::ArrayList<int> faceIds = model.get(solidId)->getReferences();
    java::ArrayList<int> pointIds;
    java::ArrayList<int> lineIds;
    SketchpadTopologyEditor::deleteEntity(model, solidId);
    for ( long i = 0; i < faceIds.size(); i++ ) {
        const java::ArrayList<int> loop = model.get(faceIds.get(i))->getReferences();
        for ( long j = 0; j < loop.size(); j++ ) {
            const int lineId = SketchpadSolidScene::findLine(model, loop.get(j), loop.get((j + 1) % loop.size()));
            if ( lineId != 0 && !lineIds.contains(lineId) ) {
                lineIds.add(lineId);
            }
            if ( !pointIds.contains(loop.get(j)) ) {
                pointIds.add(loop.get(j));
            }
        }
        if ( model.get(faceIds.get(i))->getDependents().isEmpty() ) {
            SketchpadTopologyEditor::deleteEntity(model, faceIds.get(i));
        }
    }
    for ( long i = 0; i < lineIds.size(); i++ ) {
        SketchpadTopologyEditor::deleteEntity(model, lineIds.get(i));
    }
    for ( long i = 0; i < pointIds.size(); i++ ) {
        if ( model.get(pointIds.get(i)) != nullptr && model.get(pointIds.get(i))->getDependents().isEmpty() ) {
            SketchpadTopologyEditor::deleteEntity(model, pointIds.get(i));
        }
    }
}

SketchpadResult
SketchpadSolidCommands::combine(SketchpadDocument &document, int solidId, int otherSolidId, int operation)
{
    if ( document.getMode() != SketchpadMode::VITRAL ) {
        return SketchpadResult::failure(SketchpadResult::NOT_IN_THIS_MODE,
            "only the vitral mode combines solids");
    }
    const int ids[2] = {solidId, otherSolidId};
    PolyhedralBoundedSolid *operands[2] = {nullptr, nullptr};
    SketchpadResult result = SketchpadResult::success();
    for ( int i = 0; i < 2 && result.isOk(); i++ ) {
        const SketchpadEntity *entityRef = document.getModel().get(ids[i]);
        if ( entityRef == nullptr || entityRef->getKind() != SketchpadEntityKind::SOLID3 ||
            entityRef->getPictureId() != document.getCurrentPictureId() || solidId == otherSolidId ) {
            result = SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT,
                "two solids of the current picture are needed");
            break;
        }
        java::ArrayList<int> one;
        one.add(ids[i]);
        SketchpadSolidScene scene;
        scene.addSolids(document.getModel(), one);
        if ( scene.getSolids().isEmpty() ) {
            result = scene.getProblems().get(0).toResult();
            break;
        }
        java::String problem;
        operands[i] = SketchpadSolidConverter::toBoundedSolid(scene.getSolids().get(0).getPositions(),
            scene.getSolids().get(0).getFaces(), problem);
        if ( operands[i] == nullptr ) {
            result = SketchpadResult::failure(SketchpadResult::NOT_A_SOLID, problem);
        }
    }
    if ( result.isOk() ) {
        result = begin(document);
    }
    if ( result.isOk() ) {
        PolyhedralBoundedSolid *combined = nullptr;
        java::String problem = "nothing remains of the solids";
        try {
            combined = PolyhedralBoundedSolidModeler::setOp(operands[0], operands[1], operation, false);
        }
        catch ( const java::RuntimeException &exception ) {
            problem = exception.getMessage();
        }
        if ( combined == nullptr || PolyhedralBoundedSolidModeler::isEmptyResult(combined) ) {
            result = SketchpadResult::failure(SketchpadResult::NOT_A_SOLID, problem);
        }
        else {
            result = SketchpadSolidConverter::importBoundedSolid(document.getModel(),
                document.getCurrentPictureId(), combined);
        }
        delete combined;
        if ( result.isOk() ) {
            removeSolid(document.getModel(), solidId);
            removeSolid(document.getModel(), otherSolidId);
        }
        end(document, result);
    }
    delete operands[0];
    delete operands[1];
    return result;
}
