#include <cmath>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadConstraintCatalog.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadDocument.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadCommands3.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadView3.h"
#include "vsdk/toolkit/environment/sketchpad/topology/SketchpadTopologyEditor.h"

typedef SketchpadConstraintType T;
typedef SketchpadEntityKind K;
typedef SketchpadTopologyEditor Editor;

static SketchpadResult
invalid(const char *message)
{
    return SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT, message);
}

static bool
isFinite(const Vector3Dd &v)
{
    return std::isfinite(v.x()) && std::isfinite(v.y()) && std::isfinite(v.z());
}

SketchpadResult
SketchpadCommands3::check() const
{
    if ( document.getMode() == SketchpadMode::HISTORICAL_1963 ) {
        return SketchpadResult::failure(SketchpadResult::NOT_IN_THIS_MODE,
            "the historical mode has no drawings in space");
    }
    if ( !document.isThreeDimensional() ) {
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE, "the current picture is flat");
    }
    return SketchpadResult::success();
}

SketchpadResult
SketchpadCommands3::checkEntity(int id) const
{
    const SketchpadResult result = check();
    if ( !result.isOk() ) {
        return result;
    }
    const SketchpadEntity *entityRef = document.getModel().get(id);
    if ( entityRef == nullptr ) {
        return SketchpadResult::failure(SketchpadResult::UNKNOWN_ENTITY,
            java::String::format("there is no entity %d", id));
    }
    if ( entityRef->getPictureId() != document.getCurrentPictureId() ) {
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE,
            java::String::format("entity %d is not in the current picture", id));
    }
    return SketchpadResult::success(id);
}

void
SketchpadCommands3::settle()
{
    if ( document.isSolving() ) {
        document.solve();
    }
    else {
        document.carryAttachers(document.getCurrentPictureId());
        document.touch();
    }
}

SketchpadResult
SketchpadCommands3::end(const SketchpadResult &result)
{
    if ( result.isOk() ) {
        settle();
    }
    document.endCommand(result.isOk());
    return result;
}

int
SketchpadCommands3::resolvePoint(const SketchpadPlace3 &place, SketchpadResult &outProblem)
{
    if ( place.getPointId() != 0 ) {
        outProblem = checkEntity(place.getPointId());
        if ( outProblem.isOk() && !document.getModel().isKind(place.getPointId(), K::POINT3) ) {
            outProblem = SketchpadResult::failure(SketchpadResult::INCOMPATIBLE,
                java::String::format("entity %d is not a 3D point", place.getPointId()));
        }
        return outProblem.isOk() ? place.getPointId() : 0;
    }
    if ( !isFinite(place.getPosition()) ) {
        outProblem = invalid("the coordinates must be finite");
        return 0;
    }
    return document.getModel().addPoint3(document.getCurrentPictureId(), place.getPosition().x(),
        place.getPosition().y(), place.getPosition().z());
}

SketchpadResult
SketchpadCommands3::createPoint(const SketchpadPlace3 &place)
{
    SketchpadResult result = check();
    if ( !result.isOk() ) {
        return result;
    }
    document.beginCommand();
    const int id = resolvePoint(place, result);
    return end(result.isOk() ? SketchpadResult::success(id) : result);
}

SketchpadResult
SketchpadCommands3::createLine(const SketchpadPlace3 &start, const SketchpadPlace3 &finish)
{
    SketchpadResult result = check();
    if ( !result.isOk() ) {
        return result;
    }
    document.beginCommand();
    const int startId = resolvePoint(start, result);
    const int endId = result.isOk() ? resolvePoint(finish, result) : 0;
    if ( result.isOk() ) {
        result = startId == endId ? invalid("a line needs two points") :
            SketchpadResult::success(document.getModel().addLine3(document.getCurrentPictureId(), startId, endId));
    }
    return end(result);
}

static void
setRotation(SketchpadEntity &instance, double scale, const Vector3Dd &rotation)
{
    instance.setValue(3, rotation.x());
    instance.setValue(4, rotation.y());
    instance.setValue(5, rotation.z());
    instance.setValue(6, std::log(scale));
}

SketchpadResult
SketchpadCommands3::createInstance(int masterPictureId, const Vector3Dd &position, double scale,
    const Vector3Dd &rotation)
{
    const SketchpadResult checked = check();
    if ( !checked.isOk() ) {
        return checked;
    }
    if ( !(scale > 0.0) || !std::isfinite(scale) || !isFinite(position) || !isFinite(rotation) ) {
        return invalid("the scale must be positive, and all the numbers finite");
    }
    document.beginCommand();
    const SketchpadResult result = Editor::createInstance3(document.getModel(), document.getCurrentPictureId(),
        masterPictureId, position.x(), position.y(), position.z(), scale);
    if ( result.isOk() ) {
        setRotation(*document.getModel().get(result.getId()), scale, rotation);
        document.carryAttachers(document.getCurrentPictureId());
    }
    return end(result);
}

SketchpadResult
SketchpadCommands3::createDistance(int startId, int endId)
{
    SketchpadResult result = checkEntity(startId);
    if ( result.isOk() ) {
        result = checkEntity(endId);
    }
    if ( !result.isOk() ) {
        return result;
    }
    document.beginCommand();
    SketchpadModel &model = document.getModel();
    const int scalarId = model.addScalar(document.getCurrentPictureId(), 0.0);
    java::ArrayList<int> references;
    references.add(scalarId);
    references.add(startId);
    references.add(endId);
    result = Editor::createConstraint(model, document.getCurrentPictureId(), T::SCALAR_DISTANCE3, references, 0,
        Editor::DEFAULT_REFERENCE_ONLY, false);
    if ( result.isOk() ) {
        // It begins with the present distance, so that nothing moves
        const SketchpadEntity &a = *model.get(startId);
        const SketchpadEntity &b = *model.get(endId);
        model.get(scalarId)->setValue(0, Vector3Dd::distance(
            Vector3Dd(a.getValue(0), a.getValue(1), a.getValue(2)),
            Vector3Dd(b.getValue(0), b.getValue(1), b.getValue(2))));
        result = SketchpadResult::success(scalarId);
    }
    return end(result);
}

SketchpadResult
SketchpadCommands3::moveEntity(int id, const Vector3Dd &position)
{
    const SketchpadResult checked = checkEntity(id);
    if ( !checked.isOk() ) {
        return checked;
    }
    SketchpadModel &model = document.getModel();
    const java::ArrayList<int> moved = document.getMovedVariables(id);
    if ( moved.isEmpty() || !isFinite(position) ) {
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE,
            java::String::format("a %s has no place of its own", K::getName(model.get(id)->getKind())));
    }
    document.beginCommand();
    const SketchpadEntity &first = *model.get(moved.get(0));
    const Vector3Dd change = position.subtract(Vector3Dd(first.getValue(0), first.getValue(1), first.getValue(2)));
    for ( long i = 0; i < moved.size(); i++ ) {
        SketchpadEntity &variable = *model.get(moved.get(i));
        if ( i == 0 ) {
            variable.setPosition3(position.x(), position.y(), position.z());
        }
        else {
            variable.setPosition3(variable.getValue(0) + change.x(), variable.getValue(1) + change.y(),
                variable.getValue(2) + change.z());
        }
    }
    // What the user moved stays, and gives way only if it must
    if ( document.isSolving() &&
        document.solve(moved).getStatus() == SketchpadSolveReport::SATISFIED ) {
        document.endCommand(true);
        return SketchpadResult::success(id);
    }
    return end(SketchpadResult::success(id));
}

SketchpadResult
SketchpadCommands3::setInstance(int id, double scale, const Vector3Dd &rotation)
{
    const SketchpadResult checked = checkEntity(id);
    if ( !checked.isOk() ) {
        return checked;
    }
    if ( !document.getModel().isKind(id, K::INSTANCE3) || !(scale > 0.0) || !std::isfinite(scale) ||
        !isFinite(rotation) ) {
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE,
            "only 3D instances have a scale, that must be positive, and a rotation");
    }
    document.beginCommand();
    setRotation(*document.getModel().get(id), scale, rotation);
    if ( document.isSolving() ) {
        // First the points of the instance follow it
        java::ArrayList<int> held;
        held.add(id);
        document.solve(held);
    }
    return end(SketchpadResult::success(id));
}

SketchpadResult
SketchpadCommands3::alignLine(int id, int view)
{
    const SketchpadResult checked = checkEntity(id);
    if ( !checked.isOk() ) {
        return checked;
    }
    const SketchpadModel &model = document.getModel();
    if ( !model.isKind(id, K::LINE3) ) {
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE, "point at a line");
    }
    const java::ArrayList<int> ends = model.get(id)->getReferences();
    // The coordinate that the view does not show is not one of the options
    const int unseen = view == SketchpadView3::TOP ? 2 : (view == SketchpadView3::FRONT ? 1 :
        (view == SketchpadView3::SIDE ? 0 : -1));
    int variation = -1;
    double best = 0.0;
    for ( int i = 0; i < 3; i++ ) {
        const double difference = java::Math::abs(model.get(ends.get(0))->getValue(i) -
            model.get(ends.get(1))->getValue(i));
        if ( i != unseen && (variation < 0 || difference < best) ) {
            variation = i;
            best = difference;
        }
    }
    return document.createConstraint(T::AXIS_ALIGNED3, ends, variation);
}

int
SketchpadCommands3::toSpaceType(int type)
{
    if ( type >= T::INSTANCE_POINT3 ) {
        return type;
    }
    // A corner of the instances is not asked for by hand
    for ( int i = T::INSTANCE_POINT3 + 1; i < T::COUNT; i++ ) {
        if ( SketchpadConstraintCatalog::get(i).glyph == SketchpadConstraintCatalog::get(type).glyph ) {
            return i;
        }
    }
    return -1;
}
