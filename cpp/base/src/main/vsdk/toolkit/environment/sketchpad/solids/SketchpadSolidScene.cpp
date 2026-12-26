#include "java/util/HashMap.h"

#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadTransform3D.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadModel.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidScene.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidValidator.h"

typedef SketchpadEntityKind K;

void
SketchpadSolidScene::clear()
{
    solids.clear();
    problems.clear();
}

int
SketchpadSolidScene::findLine(const SketchpadModel &model, int pointId, int otherPointId)
{
    const SketchpadEntity *pointRef = model.get(pointId);
    if ( pointRef == nullptr ) {
        return 0;
    }
    for ( long i = 0; i < pointRef->getDependents().size(); i++ ) {
        const int id = pointRef->getDependents().get(i);
        if ( model.isKind(id, K::LINE3) ) {
            const SketchpadEntity &line = *model.get(id);
            if ( line.getReference(0) == otherPointId || line.getReference(1) == otherPointId ) {
                return id;
            }
        }
    }
    return 0;
}

SketchpadSolidCheck
SketchpadSolidScene::readFaces(const SketchpadModel &model, const java::ArrayList<int> &faceIds,
    const SketchpadTransform3D &transform, SketchpadPolyhedron &outSolid)
{
    java::HashMap<int, int> places;
    for ( long i = 0; i < faceIds.size(); i++ ) {
        const int faceId = faceIds.get(i);
        if ( !model.isKind(faceId, K::FACE3) ) {
            return SketchpadSolidCheck(SketchpadSolidProblem::UNKNOWN_ENTITY,
                java::String("there is no face with the id ") + java::String::valueOf(faceId));
        }
        const java::ArrayList<int> &pointIds = model.get(faceId)->getReferences();
        java::ArrayList<int> loop;
        for ( long j = 0; j < pointIds.size(); j++ ) {
            const int pointId = pointIds.get(j);
            const int *placeRef = places.get(pointId);
            if ( placeRef != nullptr ) {
                loop.add(*placeRef);
                continue;
            }
            if ( !model.isKind(pointId, K::POINT3) ) {
                return SketchpadSolidCheck(SketchpadSolidProblem::UNKNOWN_ENTITY,
                    java::String("there is no point in space with the id ") + java::String::valueOf(pointId));
            }
            const SketchpadEntity &point = *model.get(pointId);
            const int place = outSolid.addPoint(pointId, transform.transform(point.getValue(0), point.getValue(1),
                point.getValue(2)));
            places.put(pointId, place);
            loop.add(place);
        }
        outSolid.addFace(faceId, loop);
    }
    outSolid.complete();
    for ( long i = 0; i < outSolid.getEdges().size(); i++ ) {
        SketchpadSolidEdge &edge = outSolid.getEdges().get(i);
        const int startId = outSolid.getPointIds().get(edge.getStart());
        const int endId = outSolid.getPointIds().get(edge.getEnd());
        edge.setLineId(findLine(model, startId, endId));
        // The same sense for all the solids that share the edge
        const bool reversed = edge.getLineId() != 0 ?
            model.get(edge.getLineId())->getReference(0) == endId : endId < startId;
        if ( reversed ) {
            edge.setEnds(edge.getEnd(), edge.getStart());
        }
    }
    return SketchpadSolidCheck();
}

SketchpadSolidCheck
SketchpadSolidScene::read(const SketchpadModel &model, int solidId, const SketchpadTransform3D &transform,
    SketchpadPolyhedron &outSolid)
{
    outSolid = SketchpadPolyhedron(solidId);
    if ( !model.isKind(solidId, K::SOLID3) ) {
        return SketchpadSolidCheck(SketchpadSolidProblem::UNKNOWN_ENTITY,
            java::String("there is no solid with the id ") + java::String::valueOf(solidId));
    }
    const SketchpadEntity &solid = *model.get(solidId);
    outSolid.setExternal(solid.isExternal());
    SketchpadSolidCheck result = readFaces(model, solid.getReferences(), transform, outSolid);
    result.setSolidId(solidId);
    if ( solid.isExternal() ) {
        // The importer gives a line to every edge that must be seen
        for ( long i = 0; i < outSolid.getEdges().size(); i++ ) {
            outSolid.getEdges().get(i).setSeam(outSolid.getEdges().get(i).getLineId() == 0);
        }
    }
    return result;
}

void
SketchpadSolidScene::addSolid(const SketchpadModel &model, int solidId, const SketchpadTransform3D &transform,
    int instanceId, int placement)
{
    SketchpadPolyhedron solid;
    SketchpadSolidCheck check = read(model, solidId, transform, solid);
    if ( check.isOk() ) {
        // The crossings between faces were searched when it was made, and
        // here they would take too long for a drawing that moves
        check = SketchpadSolidValidator::check(solid, false);
        java::ArrayList<int> reversed;
        if ( check.isCorrectable() && SketchpadSolidValidator::orient(solid, reversed) ) {
            check = SketchpadSolidCheck();
        }
    }
    if ( !check.isOk() ) {
        problems.add(check);
        return;
    }
    solid.setInstance(instanceId, placement);
    solids.add(solid);
}

void
SketchpadSolidScene::expand(const SketchpadModel &model, int pictureId, const SketchpadTransform3D &transform,
    int instanceId, java::ArrayList<int> &path, java::ArrayList<int> &instancePath, int &placementCount)
{
    if ( model.getPicture(pictureId) == nullptr || path.contains(pictureId) ) {
        return;
    }
    path.add(pictureId);
    const int placement = placementCount++;
    const java::ArrayList<int> solidIds = model.getEntities(pictureId, K::SOLID3);
    for ( long i = 0; i < solidIds.size(); i++ ) {
        if ( model.get(solidIds.get(i))->getVisibility() != SketchpadVisibility::HIDDEN ) {
            const long before = solids.size();
            addSolid(model, solidIds.get(i), transform, instanceId, placement);
            for ( long j = before; j < solids.size(); j++ ) {
                solids.get(j).setInstancePath(instancePath);
            }
        }
    }
    const java::ArrayList<int> instanceIds = model.getEntities(pictureId, K::INSTANCE3);
    for ( long i = 0; i < instanceIds.size(); i++ ) {
        const SketchpadEntity &instance = *model.get(instanceIds.get(i));
        if ( instance.getVisibility() != SketchpadVisibility::HIDDEN ) {
            instancePath.add(instance.getId());
            expand(model, instance.getMasterPictureId(), transform.compose(SketchpadTransform3D(instance)),
                instanceId == 0 ? instance.getId() : instanceId, path, instancePath, placementCount);
            instancePath.remove(instancePath.size() - 1);
        }
    }
    path.remove(path.size() - 1);
}

void
SketchpadSolidScene::addPicture(const SketchpadModel &model, int pictureId)
{
    java::ArrayList<int> path;
    java::ArrayList<int> instancePath;
    int placementCount = 0;
    expand(model, pictureId, SketchpadTransform3D(), 0, path, instancePath, placementCount);
}

void
SketchpadSolidScene::addSolids(const SketchpadModel &model, const java::ArrayList<int> &solidIds)
{
    for ( long i = 0; i < solidIds.size(); i++ ) {
        addSolid(model, solidIds.get(i), SketchpadTransform3D(), 0, 0);
    }
}
