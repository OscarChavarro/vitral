#include <cmath>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadConstraintCatalog.h"
#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadConstraintEvaluator.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadDocument.h"
#include "vsdk/toolkit/environment/sketchpad/topology/SketchpadTopologyEditor.h"

typedef SketchpadConstraintType T;
typedef SketchpadEntityKind K;
typedef SketchpadTopologyEditor Editor;

static const long MAXIMUM_UNDO = 64;

SketchpadDocument::SketchpadDocument()
    : mode(SketchpadMode::VITRAL), currentPictureId(0), solving(true), revision(0), savedRevision(0),
      beforeCommand(nullptr)
{
    currentPictureId = model.createPicture("1");
}

SketchpadDocument::~SketchpadDocument()
{
    clearUndo();
    delete beforeCommand;
}

void
SketchpadDocument::clearUndo()
{
    for ( long i = 0; i < undoModels.size(); i++ ) {
        delete undoModels.get(i);
    }
    for ( long i = 0; i < redoModels.size(); i++ ) {
        delete redoModels.get(i);
    }
    undoModels.clear();
    redoModels.clear();
}

void
SketchpadDocument::setMode(SketchpadMode::Value value)
{
    mode = value;
    if ( mode != SketchpadMode::VITRAL ) {
        clearUndo();
    }
    displayOptions.setShowingDecimals(mode == SketchpadMode::VITRAL);
    solver.getOptions().setAccelerated(mode != SketchpadMode::HISTORICAL_1963);
    revision++;
}

const SketchpadWindow &
SketchpadDocument::getWindow(int pictureId) const
{
    static const SketchpadWindow DEFAULT;
    const SketchpadWindow *windowRef = windows.get(pictureId);
    return windowRef == nullptr ? DEFAULT : *windowRef;
}

const SketchpadWindow &
SketchpadDocument::getWindow() const
{
    return getWindow(currentPictureId);
}

void
SketchpadDocument::setWindow(const SketchpadWindow &value)
{
    setWindow(currentPictureId, value);
}

void
SketchpadDocument::setWindow(int pictureId, const SketchpadWindow &value)
{
    windows.put(pictureId, value);
    revision++;
}

const SketchpadViewSet3 &
SketchpadDocument::getViewSet(int pictureId) const
{
    static const SketchpadViewSet3 DEFAULT;
    const SketchpadViewSet3 *viewSetRef = viewSets.get(pictureId);
    return viewSetRef == nullptr ? DEFAULT : *viewSetRef;
}

void
SketchpadDocument::setViewSet(int pictureId, const SketchpadViewSet3 &value)
{
    viewSets.put(pictureId, value);
    revision++;
}

void
SketchpadDocument::setDisplayOptions(const SketchpadDisplayOptions &value)
{
    displayOptions = value;
    revision++;
}

void
SketchpadDocument::setSolving(bool value)
{
    solving = value;
    if ( solving ) {
        solve();
    }
}

void
SketchpadDocument::replaceModel(const SketchpadModel &other, int pictureId)
{
    clearUndo();
    delete beforeCommand;
    beforeCommand = nullptr;
    model = other;
    windows.clear();
    viewSets.clear();
    currentPictureId = pictureId;
    if ( model.getPicture(currentPictureId) == nullptr ) {
        const java::ArrayList<int> ids = model.getPictureIds();
        currentPictureId = ids.isEmpty() ? model.createPicture("1") : ids.get(0);
    }
    report = SketchpadSolveReport();
    revision++;
}

void
SketchpadDocument::beginCommand()
{
    if ( beforeCommand == nullptr ) {
        beforeCommand = new SketchpadModel(model);
    }
}

void
SketchpadDocument::endCommand(bool keep)
{
    if ( beforeCommand == nullptr ) {
        return;
    }
    if ( !keep ) {
        model = *beforeCommand;
    }
    if ( keep && mode == SketchpadMode::VITRAL ) {
        for ( long i = 0; i < redoModels.size(); i++ ) {
            delete redoModels.get(i);
        }
        redoModels.clear();
        undoModels.add(beforeCommand);
        if ( undoModels.size() > MAXIMUM_UNDO ) {
            delete undoModels.get(0);
            undoModels.remove(0L);
        }
    }
    else {
        delete beforeCommand;
    }
    beforeCommand = nullptr;
    revision++;
}

// End of the commands of one step, inside or not of other of many
SketchpadResult
SketchpadDocument::endCommand(const SketchpadResult &result)
{
    if ( result.isOk() ) {
        if ( solving ) {
            solve();
        }
        else {
            model.updateArcs(currentPictureId);
        }
    }
    endCommand(result.isOk());
    return result;
}

SketchpadResult
SketchpadDocument::undo()
{
    if ( mode != SketchpadMode::VITRAL ) {
        return SketchpadResult::failure(SketchpadResult::NOT_IN_THIS_MODE, "undo exists only in the vitral mode");
    }
    if ( undoModels.isEmpty() || beforeCommand != nullptr ) {
        return SketchpadResult::failure(SketchpadResult::NOT_FOUND, "nothing to undo");
    }
    redoModels.add(new SketchpadModel(model));
    model = *undoModels.get(undoModels.size() - 1);
    delete undoModels.get(undoModels.size() - 1);
    undoModels.remove(undoModels.size() - 1);
    if ( model.getPicture(currentPictureId) == nullptr ) {
        currentPictureId = model.getPictureIds().get(0);
    }
    revision++;
    return SketchpadResult::success();
}

SketchpadResult
SketchpadDocument::redo()
{
    if ( redoModels.isEmpty() || beforeCommand != nullptr ) {
        return SketchpadResult::failure(SketchpadResult::NOT_FOUND, "nothing to do again");
    }
    undoModels.add(new SketchpadModel(model));
    model = *redoModels.get(redoModels.size() - 1);
    delete redoModels.get(redoModels.size() - 1);
    redoModels.remove(redoModels.size() - 1);
    if ( model.getPicture(currentPictureId) == nullptr ) {
        currentPictureId = model.getPictureIds().get(0);
    }
    revision++;
    return SketchpadResult::success();
}

SketchpadResult
SketchpadDocument::checkEntity(int id) const
{
    const SketchpadEntity *entityRef = model.get(id);
    if ( entityRef == nullptr ) {
        return SketchpadResult::failure(SketchpadResult::UNKNOWN_ENTITY,
            java::String::format("there is no entity %d", id));
    }
    if ( entityRef->getPictureId() != currentPictureId ) {
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE,
            java::String::format("entity %d is not in the current picture", id));
    }
    if ( mode == SketchpadMode::HISTORICAL_1963 && isThreeDimensional() ) {
        return SketchpadResult::failure(SketchpadResult::NOT_IN_THIS_MODE,
            "the historical mode has no drawings in space");
    }
    return SketchpadResult::success(id);
}

SketchpadResult
SketchpadDocument::checkFlat() const
{
    if ( model.getPicture(currentPictureId)->isThreeDimensional() ) {
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE,
            "the current picture is three-dimensional");
    }
    return SketchpadResult::success();
}

// Pictures

SketchpadResult
SketchpadDocument::createPicture(const java::String &name, bool threeDimensional)
{
    if ( threeDimensional && mode == SketchpadMode::HISTORICAL_1963 ) {
        return SketchpadResult::failure(SketchpadResult::NOT_IN_THIS_MODE,
            "the historical mode has no drawings in space");
    }
    if ( name.length() == 0 || model.findPicture(name) != 0 ) {
        return SketchpadResult::failure(SketchpadResult::ALREADY_EXISTS,
            java::String("the picture needs a new name: ") + name);
    }
    beginCommand();
    const int id = model.createPicture(name, threeDimensional);
    endCommand(true);
    return SketchpadResult::success(id);
}

SketchpadResult
SketchpadDocument::selectPicture(int pictureId)
{
    if ( model.getPicture(pictureId) == nullptr ) {
        return SketchpadResult::failure(SketchpadResult::UNKNOWN_PICTURE,
            java::String::format("there is no picture %d", pictureId));
    }
    if ( mode == SketchpadMode::HISTORICAL_1963 && model.getPicture(pictureId)->isThreeDimensional() ) {
        return SketchpadResult::failure(SketchpadResult::NOT_IN_THIS_MODE,
            "the historical mode has no drawings in space");
    }
    currentPictureId = pictureId;
    // A master may have changed since this picture was seen
    java::ArrayList<int> visited;
    solveMasters(pictureId, visited);
    revision++;
    return SketchpadResult::success(pictureId);
}

void
SketchpadDocument::solveMasters(int pictureId, java::ArrayList<int> &visited)
{
    if ( visited.contains(pictureId) || model.getPicture(pictureId) == nullptr ) {
        return;
    }
    visited.add(pictureId);
    const java::ArrayList<int> &own = model.getPicture(pictureId)->getEntities();
    for ( long i = 0; i < own.size(); i++ ) {
        const int masterId = model.get(own.get(i))->getMasterPictureId();
        if ( masterId != 0 ) {
            solveMasters(masterId, visited);
        }
    }
    if ( solving ) {
        const java::ArrayList<int> none;
        solver.solve(model, pictureId, none, report);
    }
    else {
        carryAttachers(pictureId);
    }
}

SketchpadResult
SketchpadDocument::renamePicture(int pictureId, const java::String &name)
{
    SketchpadPicture *pictureRef = model.getPicture(pictureId);
    if ( pictureRef == nullptr ) {
        return SketchpadResult::failure(SketchpadResult::UNKNOWN_PICTURE,
            java::String::format("there is no picture %d", pictureId));
    }
    if ( name.length() == 0 || (model.findPicture(name) != 0 && model.findPicture(name) != pictureId) ) {
        return SketchpadResult::failure(SketchpadResult::ALREADY_EXISTS,
            java::String("the picture needs a new name: ") + name);
    }
    beginCommand();
    pictureRef->setName(name);
    endCommand(true);
    return SketchpadResult::success(pictureId);
}

SketchpadResult
SketchpadDocument::deletePicture(int pictureId)
{
    if ( model.getPicture(pictureId) == nullptr ) {
        return SketchpadResult::failure(SketchpadResult::UNKNOWN_PICTURE,
            java::String::format("there is no picture %d", pictureId));
    }
    beginCommand();
    model.removePicture(pictureId);
    windows.remove(pictureId);
    viewSets.remove(pictureId);
    if ( pictureId == currentPictureId ) {
        const java::ArrayList<int> ids = model.getPictureIds();
        currentPictureId = ids.isEmpty() ? model.createPicture("1") : ids.get(0);
    }
    endCommand(true);
    return SketchpadResult::success();
}

// Drawing

bool
SketchpadDocument::hasConstraint(int type, int pointId, int a, int b) const
{
    const java::ArrayList<int> &dependents = model.get(pointId)->getDependents();
    for ( long i = 0; i < dependents.size(); i++ ) {
        const SketchpadEntity &constraint = *model.get(dependents.get(i));
        if ( constraint.getKind() == K::CONSTRAINT && constraint.getConstraintType() == type &&
            constraint.getReferences().contains(a) && constraint.getReferences().contains(b) ) {
            return true;
        }
    }
    return false;
}

void
SketchpadDocument::placeOnCrossed(int pointId, const java::ArrayList<int> &crossed)
{
    for ( long i = 0; i < crossed.size(); i++ ) {
        const SketchpadEntity *entityRef = model.get(crossed.get(i));
        if ( entityRef == nullptr || (entityRef->getKind() != K::LINE && entityRef->getKind() != K::ARC) ) {
            continue;
        }
        const java::ArrayList<int> ends = entityRef->getReferences();
        if ( ends.contains(pointId) ) {
            continue;
        }
        const bool isLine = entityRef->getKind() == K::LINE;
        const int type = isLine ? T::COLLINEAR : T::EQUAL_DISTANCE;
        java::ArrayList<int> references;
        if ( isLine ) {
            references.add(pointId);
            references.add(ends.get(0));
            references.add(ends.get(1));
        }
        else {
            references.add(ends.get(0));
            references.add(ends.get(1));
            references.add(pointId);
        }
        if ( !hasConstraint(type, pointId, ends.get(0), ends.get(1)) ) {
            Editor::createConstraint(model, currentPictureId, type, references, 0, Editor::DEFAULT_REFERENCE_ONLY,
                true);
        }
    }
}

int
SketchpadDocument::resolvePoint(const SketchpadPlace &place, SketchpadResult &outProblem)
{
    if ( place.getPointId() != 0 ) {
        const SketchpadResult check = checkEntity(place.getPointId());
        if ( !check.isOk() ) {
            outProblem = check;
            return 0;
        }
        if ( !model.isKind(place.getPointId(), K::POINT) ) {
            outProblem = SketchpadResult::failure(SketchpadResult::INCOMPATIBLE,
                java::String::format("entity %d is not a point", place.getPointId()));
            return 0;
        }
        return place.getPointId();
    }
    if ( !std::isfinite(place.getX()) || !std::isfinite(place.getY()) ) {
        outProblem = SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT, "the coordinates must be finite");
        return 0;
    }
    const int pointId = model.addPoint(currentPictureId, place.getX(), place.getY());
    placeOnCrossed(pointId, place.getCrossed());
    return pointId;
}

SketchpadResult
SketchpadDocument::createPoint(const SketchpadPlace &place)
{
    SketchpadResult result = checkFlat();
    if ( !result.isOk() ) {
        return result;
    }
    beginCommand();
    const int id = resolvePoint(place, result);
    return endCommand(result.isOk() ? SketchpadResult::success(id) : result);
}

SketchpadResult
SketchpadDocument::createLine(const SketchpadPlace &start, const SketchpadPlace &end)
{
    SketchpadResult result = checkFlat();
    if ( !result.isOk() ) {
        return result;
    }
    beginCommand();
    const int startId = resolvePoint(start, result);
    const int endId = result.isOk() ? resolvePoint(end, result) : 0;
    if ( result.isOk() ) {
        result = startId == endId ?
            SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT, "a line needs two points") :
            SketchpadResult::success(model.addLine(currentPictureId, startId, endId));
    }
    return endCommand(result);
}

SketchpadResult
SketchpadDocument::createArc(const SketchpadPlace &center, const SketchpadPlace &start, const SketchpadPlace &end,
    double sweep)
{
    SketchpadResult result = checkFlat();
    if ( !result.isOk() ) {
        return result;
    }
    beginCommand();
    const int centerId = resolvePoint(center, result);
    const int startId = result.isOk() ? resolvePoint(start, result) : 0;
    int endId = 0;
    if ( result.isOk() && end.getPointId() == 0 && end.getX() == start.getX() && end.getY() == start.getY() ) {
        endId = startId;
    }
    else if ( result.isOk() ) {
        endId = resolvePoint(end, result);
    }
    if ( result.isOk() ) {
        result = Editor::createArc(model, currentPictureId, centerId, startId, endId, sweep);
    }
    return endCommand(result);
}

static bool
isValidThing(double size, double angle, double x, double y)
{
    return size > 0.0 && std::isfinite(size) && std::isfinite(angle) && std::isfinite(x) && std::isfinite(y);
}

static SketchpadResult
invalidThing()
{
    return SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT,
        "size must be positive, and all the numbers finite");
}

SketchpadResult
SketchpadDocument::createText(const java::String &text, double size, double angle, double x, double y)
{
    const SketchpadResult flat = checkFlat();
    if ( !flat.isOk() ) {
        return flat;
    }
    if ( !isValidThing(size, angle, x, y) ) {
        return invalidThing();
    }
    if ( text.length() == 0 || (mode == SketchpadMode::HISTORICAL_1963 &&
        text.length() > SketchpadUnits::MAXIMUM_TEXT_LENGTH) ) {
        return SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT,
            java::String::format("the text must have 1 to %d characters", SketchpadUnits::MAXIMUM_TEXT_LENGTH));
    }
    beginCommand();
    return endCommand(SketchpadResult::success(model.addText(currentPictureId, text, size, angle, x, y)));
}

SketchpadResult
SketchpadDocument::createNumber(double value, double size, double angle, double x, double y)
{
    const SketchpadResult flat = checkFlat();
    if ( !flat.isOk() ) {
        return flat;
    }
    if ( !isValidThing(size, angle, x, y) || !std::isfinite(value) ) {
        return invalidThing();
    }
    beginCommand();
    const int scalarId = model.addScalar(currentPictureId, value);
    return endCommand(SketchpadResult::success(model.addDigits(currentPictureId, scalarId, size, angle, x, y)));
}

SketchpadResult
SketchpadDocument::createDigits(int scalarId, double size, double angle, double x, double y)
{
    const SketchpadResult check = checkEntity(scalarId);
    if ( !check.isOk() ) {
        return check;
    }
    if ( !model.isKind(scalarId, K::SCALAR) || !isValidThing(size, angle, x, y) ) {
        return SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT,
            "digits need a scalar and a positive size");
    }
    beginCommand();
    return endCommand(SketchpadResult::success(model.addDigits(currentPictureId, scalarId, size, angle, x, y)));
}

SketchpadResult
SketchpadDocument::createInstance(int masterPictureId, double size, double angle, double x, double y)
{
    if ( size < 0.0 || !isValidThing(size > 0.0 ? size : 1.0, angle, x, y) ) {
        return invalidThing();
    }
    beginCommand();
    return endCommand(Editor::createInstance(model, currentPictureId, masterPictureId, size, angle, x, y));
}

SketchpadResult
SketchpadDocument::createConstraint(int type, const java::ArrayList<int> &references, int variation)
{
    if ( type >= T::INSTANCE_POINT3 && mode == SketchpadMode::HISTORICAL_1963 ) {
        return SketchpadResult::failure(SketchpadResult::NOT_IN_THIS_MODE,
            "the historical mode has no constraints in space");
    }
    int mask = Editor::DEFAULT_REFERENCE_ONLY;
    if ( mode == SketchpadMode::HISTORICAL_1963 && (type == T::SCALAR_DISTANCE || type == T::SCALAR_SIZE) ) {
        // The number shows the measure, and does not impose it
        mask = 6;
    }
    beginCommand();
    return endCommand(Editor::createConstraint(model, currentPictureId, type, references, variation, mask, false));
}

java::ArrayList<int>
SketchpadDocument::getMovedVariables(int id) const
{
    java::ArrayList<int> moved;
    const SketchpadEntity *entityRef = model.get(id);
    if ( entityRef == nullptr ) {
        return moved;
    }
    switch ( entityRef->getKind() ) {
      case K::LINE:
      case K::LINE3:
      case K::ARC:
      case K::FACE3:
        for ( long i = 0; i < entityRef->getReferences().size(); i++ ) {
            if ( !moved.contains(entityRef->getReferences().get(i)) ) {
                moved.add(entityRef->getReferences().get(i));
            }
        }
        break;
      case K::SOLID3:
        for ( long i = 0; i < entityRef->getReferences().size(); i++ ) {
            const java::ArrayList<int> points = getMovedVariables(entityRef->getReferences().get(i));
            for ( long j = 0; j < points.size(); j++ ) {
                if ( !moved.contains(points.get(j)) ) {
                    moved.add(points.get(j));
                }
            }
        }
        break;
      case K::CONSTRAINT:
      case K::SCALAR:
        break;
      default:
        moved.add(id);
        break;
    }
    return moved;
}

SketchpadResult
SketchpadDocument::moveEntity(int id, double x, double y)
{
    const SketchpadResult check = checkEntity(id);
    if ( !check.isOk() ) {
        return check;
    }
    const java::ArrayList<int> moved = getMovedVariables(id);
    if ( moved.isEmpty() || K::is3D(model.get(id)->getKind()) || !std::isfinite(x) || !std::isfinite(y) ) {
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE,
            java::String::format("a %s has no place of its own", K::getName(model.get(id)->getKind())));
    }
    beginCommand();
    const double dx = x - model.get(moved.get(0))->getX();
    const double dy = y - model.get(moved.get(0))->getY();
    for ( long i = 0; i < moved.size(); i++ ) {
        SketchpadEntity &variable = *model.get(moved.get(i));
        variable.setPosition(i == 0 ? x : variable.getX() + dx, i == 0 ? y : variable.getY() + dy);
    }
    if ( solving ) {
        solve(moved);
        // What the user moved also gives way, if it must
        if ( report.getStatus() != SketchpadSolveReport::SATISFIED ) {
            solve();
        }
    }
    else {
        carryAttachers(currentPictureId);
        model.updateArcs(currentPictureId);
    }
    endCommand(true);
    return SketchpadResult::success(id);
}

SketchpadResult
SketchpadDocument::setSizeAndAngle(int id, double size, double angle)
{
    const SketchpadResult check = checkEntity(id);
    if ( !check.isOk() ) {
        return check;
    }
    if ( !K::isFourThing(model.get(id)->getKind()) || !isValidThing(size, angle, 0.0, 0.0) ) {
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE,
            "only instances, texts and digits have a size, that must be positive");
    }
    beginCommand();
    model.get(id)->setSizeAndAngle(size, angle);
    if ( !solving ) {
        carryAttachers(currentPictureId);
    }
    return endCommand(SketchpadResult::success(id));
}

SketchpadResult
SketchpadDocument::setScalar(int id, double value)
{
    const SketchpadResult check = checkEntity(id);
    if ( !check.isOk() ) {
        return check;
    }
    if ( !model.isKind(id, K::SCALAR) || !std::isfinite(value) ) {
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE, "only a scalar has a value");
    }
    beginCommand();
    model.get(id)->setValue(0, value);
    if ( solving ) {
        java::ArrayList<int> held;
        held.add(id);
        solve(held);
    }
    endCommand(true);
    return SketchpadResult::success(id);
}

SketchpadResult
SketchpadDocument::setText(int id, const java::String &text)
{
    const SketchpadResult check = checkEntity(id);
    if ( !check.isOk() ) {
        return check;
    }
    if ( !model.isKind(id, K::TEXT) || text.length() == 0 ) {
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE, "it must be a text, and not empty");
    }
    beginCommand();
    model.get(id)->setText(text);
    return endCommand(SketchpadResult::success(id));
}

SketchpadResult
SketchpadDocument::setConstraintVariation(int id, int variation)
{
    const SketchpadResult check = checkEntity(id);
    if ( !check.isOk() ) {
        return check;
    }
    if ( !model.isKind(id, K::CONSTRAINT) || variation < 0 ||
        variation >= SketchpadConstraintCatalog::get(model.get(id)->getConstraintType()).variationCount ) {
        return SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT, "there is no such variation");
    }
    beginCommand();
    model.get(id)->setVariation(variation);
    model.touchStructure();
    return endCommand(SketchpadResult::success(id));
}

SketchpadResult
SketchpadDocument::mergeEntities(int a, int b)
{
    const SketchpadResult checkA = checkEntity(a);
    const SketchpadResult checkB = checkEntity(b);
    if ( !checkA.isOk() || !checkB.isOk() ) {
        return checkA.isOk() ? checkB : checkA;
    }
    beginCommand();
    return endCommand(Editor::merge(model, a, b));
}

SketchpadResult
SketchpadDocument::deleteEntity(int id)
{
    const SketchpadResult check = checkEntity(id);
    if ( !check.isOk() ) {
        return check;
    }
    beginCommand();
    return endCommand(Editor::deleteEntity(model, id));
}

SketchpadResult
SketchpadDocument::setFixed(int id, bool fixed)
{
    const SketchpadResult check = checkEntity(id);
    if ( !check.isOk() ) {
        return check;
    }
    java::ArrayList<int> variables = getMovedVariables(id);
    if ( model.isKind(id, K::SCALAR) ) {
        variables.add(id);
    }
    if ( variables.isEmpty() ) {
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE, "a constraint can not be fixed");
    }
    beginCommand();
    for ( long i = 0; i < variables.size(); i++ ) {
        model.setFixed(variables.get(i), fixed);
    }
    return endCommand(SketchpadResult::success(id));
}

SketchpadResult
SketchpadDocument::setVisibility(int id, SketchpadVisibility::Value visibility)
{
    const SketchpadResult check = checkEntity(id);
    if ( !check.isOk() ) {
        return check;
    }
    beginCommand();
    model.get(id)->setVisibility(visibility);
    endCommand(true);
    return SketchpadResult::success(id);
}

SketchpadResult
SketchpadDocument::setAttacher(int id, bool attacher)
{
    const SketchpadResult check = checkEntity(id);
    if ( !check.isOk() ) {
        return check;
    }
    beginCommand();
    return endCommand(Editor::setAttacher(model, id, attacher));
}

SketchpadResult
SketchpadDocument::setDesignated(int id, bool designated)
{
    const SketchpadResult check = checkEntity(id);
    if ( check.isOk() ) {
        model.get(id)->setDesignated(designated);
        revision++;
    }
    return check;
}

void
SketchpadDocument::clearDesignations()
{
    const java::ArrayList<int> &own = model.getPicture(currentPictureId)->getEntities();
    for ( long i = 0; i < own.size(); i++ ) {
        model.get(own.get(i))->setDesignated(false);
    }
    revision++;
}

SketchpadResult
SketchpadDocument::changeInstance(int instanceId, int masterPictureId)
{
    const SketchpadResult check = checkEntity(instanceId);
    if ( !check.isOk() ) {
        return check;
    }
    beginCommand();
    return endCommand(Editor::changeInstance(model, instanceId, masterPictureId));
}

SketchpadResult
SketchpadDocument::dismember(int instanceId)
{
    const SketchpadResult check = checkEntity(instanceId);
    if ( !check.isOk() ) {
        return check;
    }
    beginCommand();
    return endCommand(Editor::dismember(model, instanceId));
}

SketchpadResult
SketchpadDocument::copyDefinition(int definitionId, const java::ArrayList<int> &targets, double x, double y,
    double scale, java::ArrayList<int> &outCopies)
{
    for ( long i = 0; i < targets.size(); i++ ) {
        const SketchpadResult check = targets.get(i) == 0 ? SketchpadResult::success() : checkEntity(targets.get(i));
        if ( !check.isOk() ) {
            return check;
        }
    }
    beginCommand();
    return endCommand(Editor::copyDefinition(model, definitionId, currentPictureId, targets, x, y, scale,
        outCopies));
}

SketchpadResult
SketchpadDocument::takeSnapshot()
{
    beginCommand();
    Editor::takeSnapshot(model, currentPictureId);
    return endCommand(SketchpadResult::success());
}

SketchpadResult
SketchpadDocument::makeHorizontalOrVertical(int id)
{
    const SketchpadResult check = checkEntity(id);
    if ( !check.isOk() ) {
        return check;
    }
    const SketchpadEntity &entity = *model.get(id);
    java::ArrayList<int> references;
    if ( entity.getKind() == K::LINE ) {
        references = entity.getReferences();
        return createConstraint(T::HORIZONTAL_OR_VERTICAL, references, Editor::NEAREST_VARIATION);
    }
    references.add(id);
    return createConstraint(T::ERECT, references, Editor::NEAREST_VARIATION);
}

SketchpadResult
SketchpadDocument::deleteAllConstraints()
{
    beginCommand();
    const java::ArrayList<int> ids = model.getEntities(currentPictureId, K::CONSTRAINT);
    for ( long i = 0; i < ids.size(); i++ ) {
        const SketchpadEntity *constraintRef = model.get(ids.get(i));
        // Those of the instances are part of them
        if ( constraintRef != nullptr && constraintRef->getConstraintType() != T::INSTANCE_POINT &&
            constraintRef->getConstraintType() != T::INSTANCE_POINT3 ) {
            Editor::deleteEntity(model, ids.get(i));
        }
    }
    return endCommand(SketchpadResult::success());
}

SketchpadResult
SketchpadDocument::deleteLoosePoints()
{
    beginCommand();
    java::ArrayList<int> ids = model.getEntities(currentPictureId, K::POINT);
    ids.addAll(model.getEntities(currentPictureId, K::DUMMY));
    ids.addAll(model.getEntities(currentPictureId, K::POINT3));
    for ( long i = 0; i < ids.size(); i++ ) {
        const java::ArrayList<int> &dependents = model.get(ids.get(i))->getDependents();
        bool used = model.isAttacher(ids.get(i));
        for ( long j = 0; j < dependents.size() && !used; j++ ) {
            const SketchpadEntity &dependent = *model.get(dependents.get(j));
            used = dependent.getKind() != K::CONSTRAINT || dependent.getConstraintType() == T::INSTANCE_POINT ||
                dependent.getConstraintType() == T::INSTANCE_POINT3;
        }
        if ( !used ) {
            Editor::deleteEntity(model, ids.get(i));
        }
    }
    return endCommand(SketchpadResult::success());
}

// For the pen

SketchpadResult
SketchpadDocument::dropPoint(int pointId, const SketchpadPlace &place)
{
    beginCommand();
    if ( place.getPointId() != 0 && place.getPointId() != pointId ) {
        return endCommand(Editor::merge(model, pointId, place.getPointId()));
    }
    if ( model.isKind(pointId, K::DUMMY) && !place.getCrossed().isEmpty() ) {
        // The variable is a new point of the line
        const int newId = model.addPoint(currentPictureId, place.getX(), place.getY());
        placeOnCrossed(newId, place.getCrossed());
        return endCommand(Editor::merge(model, newId, pointId));
    }
    if ( model.isKind(pointId, K::POINT) ) {
        placeOnCrossed(pointId, place.getCrossed());
    }
    return endCommand(SketchpadResult::success(pointId));
}

void
SketchpadDocument::carryAttachers(int pictureId)
{
    const java::ArrayList<int> ids = model.getEntities(pictureId, K::CONSTRAINT);
    for ( long i = 0; i < ids.size(); i++ ) {
        const SketchpadEntity &constraint = *model.get(ids.get(i));
        double residuals[SketchpadConstraintEvaluator::MAXIMUM_RESIDUALS];
        const bool flat = constraint.getConstraintType() == T::INSTANCE_POINT;
        if ( (!flat && constraint.getConstraintType() != T::INSTANCE_POINT3) ||
            SketchpadConstraintEvaluator::evaluate(model, constraint, residuals) == 0 ) {
            continue;
        }
        SketchpadEntity &point = *model.get(constraint.getReference(0));
        for ( int j = 0; j < (flat ? 2 : 3); j++ ) {
            point.setValue(j, point.getValue(j) - residuals[j]);
        }
    }
}

const SketchpadSolveReport &
SketchpadDocument::solve(const java::ArrayList<int> &held)
{
    solver.solve(model, currentPictureId, held, report);
    revision++;
    return report;
}

const SketchpadSolveReport &
SketchpadDocument::solve()
{
    const java::ArrayList<int> none;
    return solve(none);
}
