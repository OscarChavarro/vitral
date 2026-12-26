#include <cmath>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadConstraintCatalog.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadPicker.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadButton.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadDocument.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadPen.h"
#include "vsdk/toolkit/environment/sketchpad/topology/SketchpadTopologyEditor.h"

typedef SketchpadEntityKind K;
typedef SketchpadButton B;
typedef SketchpadConstraintType T;

// Sides of the scope in a second (see the ledger, "flick")
static const double FLICK_SPEED = 25.0;
// Sizes of new things, of the half size of the scope
static const double NEW_TEXT_SIZE = 0.06;
static const double NEW_COPY_SIZE = 0.25;
static const double DUMMY_RADIUS = 0.15;

SketchpadPen::SketchpadPen(SketchpadDocument *inDocumentRef)
    : documentRef(inDocumentRef), scopeX(0.0), scopeY(0.0), time(0.0), tracking(false), motion(STILL), movingId(0),
      startX(0.0), startY(0.0), moveIsNew(false), circleCenterId(0), sweep(0.0), holding(false), flickEnabled(false),
      spacePen(inDocumentRef)
{
}

// A movement ends where it began
bool
SketchpadPen::isInSpace() const
{
    return motion == STILL && (spacePen.isMoving() || documentRef->isThreeDimensional());
}

SketchpadResult
SketchpadPen::choose(int index)
{
    return isInSpace() ? spacePen.choose(index) : SketchpadResult::failure(SketchpadResult::INCOMPATIBLE,
        "only in pictures in space");
}

double
SketchpadPen::getPageX() const
{
    return documentRef->getWindow().toPageX(pick.getX());
}

double
SketchpadPen::getPageY() const
{
    return documentRef->getWindow().toPageY(pick.getY());
}

SketchpadPlace
SketchpadPen::getPlace() const
{
    SketchpadPlace place(getPageX(), getPageY());
    const SketchpadModel &model = documentRef->getModel();
    if ( pick.isEmpty() || model.get(pick.getEntityId()) == nullptr ) {
        return place;
    }
    if ( model.isKind(pick.getEntityId(), K::POINT) ) {
        place.setPointId(pick.getEntityId());
        return place;
    }
    place.getCrossed().addAll(pick.getCrossed());
    return place;
}

void
SketchpadPen::moveTo(double inScopeX, double inScopeY, double milliseconds, const SketchpadPicker &picker)
{
    const double dx = inScopeX - scopeX;
    const double dy = inScopeY - scopeY;
    const double elapsed = milliseconds - time;
    const bool wasTracking = tracking;
    tracking = java::Math::abs(inScopeX) <= 1.0 && java::Math::abs(inScopeY) <= 1.0;
    time = milliseconds;
    if ( isMoving() && flickEnabled && wasTracking && milliseconds > 0.0 && elapsed > 0.0 &&
        std::sqrt(dx * dx + dy * dy) * 500.0 / elapsed > FLICK_SPEED ) {
        lose();
        return;
    }
    if ( !tracking ) {
        lose();
        return;
    }
    scopeX = inScopeX;
    scopeY = inScopeY;
    if ( isInSpace() ) {
        spacePen.moveTo(scopeX, scopeY, picker);
        return;
    }
    pick = picker.pick(documentRef->getModel(), scopeX, scopeY, SketchpadUnits::PICK_TOLERANCE, -1, &tied);
    updateMotion();
}

void
SketchpadPen::beginMotion(Motion kind, int id)
{
    motion = kind;
    movingId = id;
    moved = documentRef->getMovedVariables(id);
    origins.clear();
    const SketchpadModel &model = documentRef->getModel();
    for ( long i = 0; i < moved.size(); i++ ) {
        origins.add(model.get(moved.get(i))->getX());
        origins.add(model.get(moved.get(i))->getY());
    }
    findTied();
    startX = getPageX();
    startY = getPageY();
    documentRef->touch();
}

// Lines that a constraint already joins to what moves: they follow it, and the
// pen would go after them
void
SketchpadPen::findTied()
{
    const SketchpadModel &model = documentRef->getModel();
    tied.clear();
    for ( long i = 0; i < moved.size(); i++ ) {
        const java::ArrayList<int> &dependents = model.get(moved.get(i))->getDependents();
        for ( long j = 0; j < dependents.size(); j++ ) {
            const SketchpadEntity &constraint = *model.get(dependents.get(j));
            if ( constraint.getKind() != K::CONSTRAINT ) {
                continue;
            }
            const java::ArrayList<int> &variables = constraint.getReferences();
            for ( long k = 0; k < variables.size(); k++ ) {
                const java::ArrayList<int> &others = model.get(variables.get(k))->getDependents();
                for ( long m = 0; m < others.size(); m++ ) {
                    const SketchpadEntity &line = *model.get(others.get(m));
                    if ( line.getKind() == K::LINE && variables.contains(line.getReference(0)) &&
                        variables.contains(line.getReference(1)) && !tied.contains(line.getId()) ) {
                        tied.add(line.getId());
                    }
                }
            }
        }
    }
}

void
SketchpadPen::clearMotion()
{
    motion = STILL;
    movingId = 0;
    moved.clear();
    tied.clear();
    origins.clear();
    documentRef->touch();
}

void
SketchpadPen::updateMotion()
{
    if ( motion == STILL ) {
        return;
    }
    SketchpadModel &model = documentRef->getModel();
    double x = getPageX();
    double y = getPageY();
    if ( motion == TURNING ) {
        const SketchpadEntity &arc = *model.get(movingId);
        const SketchpadEntity &center = *model.get(arc.getReference(0));
        const SketchpadEntity &start = *model.get(arc.getReference(1));
        SketchpadEntity &end = *model.get(moved.get(0));
        const double radiusX = start.getX() - center.getX();
        const double radiusY = start.getY() - center.getY();
        const double radius = std::sqrt(radiusX * radiusX + radiusY * radiusY);
        const double dx = x - center.getX();
        const double dy = y - center.getY();
        const double length = std::sqrt(dx * dx + dy * dy);
        if ( length <= 0.0 ) {
            return;
        }
        const double oldAngle = std::atan2(end.getY() - center.getY(), end.getX() - center.getX());
        double step = std::atan2(dy, dx) - oldAngle;
        const double turn = 2.0 * java::Math::PI;
        step -= turn * std::floor(step / turn + 0.5);
        sweep = java::Math::max(-turn, java::Math::min(turn, sweep + step));
        end.setPosition(center.getX() + radius * dx / length, center.getY() + radius * dy / length);
        model.get(movingId)->setSweep(sweep);
        model.updateArc(*model.get(movingId));
        documentRef->touch();
        return;
    }
    for ( long i = 0; i < moved.size(); i++ ) {
        SketchpadEntity &variable = *model.get(moved.get(i));
        if ( moved.size() == 1 && (variable.getKind() == K::POINT || variable.getKind() == K::DUMMY) ) {
            variable.setPosition(x, y);
        }
        else {
            // Without the pull of the things around
            const SketchpadWindow &window = documentRef->getWindow();
            variable.setPosition(origins.get(2 * i) + window.toPageX(scopeX) - startX,
                origins.get(2 * i + 1) + window.toPageY(scopeY) - startY);
        }
    }
    if ( documentRef->isSolving() ) {
        documentRef->solve(moved);
    }
    else {
        documentRef->carryAttachers(documentRef->getCurrentPictureId());
        model.updateArcs(documentRef->getCurrentPictureId());
        documentRef->touch();
    }
}

// The end of every movement
SketchpadResult
SketchpadPen::endMotion(bool merging)
{
    if ( motion == STILL ) {
        return SketchpadResult::success();
    }
    const SketchpadModel &model = documentRef->getModel();
    const int id = movingId;
    const Motion kind = motion;
    const java::ArrayList<int> left = moved;
    SketchpadPlace place = getPlace();
    clearMotion();
    SketchpadResult result = SketchpadResult::success(id);
    const int targetId = pick.getEntityId();
    if ( kind == TURNING ) {
        const int endId = left.get(0);
        if ( merging && place.getPointId() != 0 && place.getPointId() != model.get(id)->getReference(0) ) {
            result = documentRef->dropPoint(endId, place);
        }
        else if ( documentRef->isSolving() ) {
            documentRef->solve();
        }
    }
    else if ( left.size() == 1 && (model.isKind(id, K::POINT) || model.isKind(id, K::DUMMY)) ) {
        if ( model.isKind(id, K::DUMMY) && targetId != 0 && place.getPointId() == 0 && place.getCrossed().isEmpty() ) {
            place.setPointId(targetId);
        }
        if ( merging ) {
            result = documentRef->dropPoint(id, place);
        }
        if ( model.isKind(id, K::DUMMY) && !pendingDummies.contains(id) ) {
            pendingDummies.add(0, id);
        }
    }
    else if ( merging && targetId != 0 && targetId != id && model.get(targetId) != nullptr &&
        model.get(targetId)->getKind() == model.get(id)->getKind() ) {
        const SketchpadResult merged = documentRef->mergeEntities(id, targetId);
        // Two things that can not be one are only one over the other
        if ( merged.isOk() ) {
            result = merged;
        }
    }
    if ( documentRef->isSolving() ) {
        documentRef->solve();
    }
    documentRef->endCommand(true);
    // The next variable of a constraint takes the pen
    while ( pendingDummies.size() > 0 && !model.isKind(pendingDummies.get(0), K::DUMMY) ) {
        pendingDummies.remove(0L);
    }
    if ( pendingDummies.size() > 0 && merging && tracking ) {
        const int next = pendingDummies.get(0);
        pendingDummies.remove(0L);
        documentRef->beginCommand();
        beginMotion(MOVING, next);
    }
    return result;
}

SketchpadResult
SketchpadPen::lose()
{
    tracking = false;
    if ( !isMoving() ) {
        return SketchpadResult::success();
    }
    if ( holding ) {
        holding = false;
        return SketchpadResult::success();
    }
    // A flick leaves the thing where it is; only `stop` merges
    return isInSpace() ? spacePen.lose() : endMotion(false);
}

void
SketchpadPen::cancel()
{
    spacePen.cancel();
    pendingDummies.clear();
    circleCenterId = 0;
    if ( motion == STILL ) {
        return;
    }
    clearMotion();
    documentRef->endCommand(false);
}

SketchpadResult
SketchpadPen::press(int button)
{
    if ( button == B::HOLD ) {
        holding = true;
        return SketchpadResult::success();
    }
    if ( button == B::STOP ) {
        return isInSpace() ? spacePen.press(button, registers, tracking) : endMotion(true);
    }
    if ( button == B::SNAPSHOT ) {
        return documentRef->takeSnapshot();
    }
    if ( isInSpace() ) {
        return spacePen.press(button, registers, tracking);
    }
    // These two act on the thing that moves; the others leave it first
    const int moving = getMovingId();
    if ( moving != 0 && button != B::CHANGE_INSTANCE && button != B::DELETE_ENTITY ) {
        const SketchpadResult ended = endMotion(true);
        if ( !ended.isOk() ) {
            return ended;
        }
        if ( motion != STILL ) {
            cancel();
        }
        if ( button == B::DRAW && ended.getId() != 0 && documentRef->getModel().isKind(ended.getId(), K::POINT) ) {
            // A chain of lines: the new one begins where the last ended
            pick.setEntityId(ended.getId());
            pick.getCrossed().clear();
        }
    }
    const int pointed = moving != 0 && (button == B::CHANGE_INSTANCE || button == B::DELETE_ENTITY) ? moving :
        pick.getEntityId();
    switch ( button ) {
      case B::DRAW:
        return draw();
      case B::CIRCLE_CENTER:
        return placeCenter();
      case B::MOVE:
        return beginMove();
      case B::INSTANCE:
        return createInstance();
      case B::COPY_1:
      case B::COPY_2:
      case B::COPY_3:
      case B::COPY_4:
        return copyDefinition(button - B::COPY_1);
      case B::CONSTRAINT:
        return createConstraint();
      case B::TEXT:
        return createText(false);
      case B::NUMBER:
        return createText(true);
      case B::GARBAGE:
        return collectGarbage();
      case B::UNFIX:
        documentRef->clearDesignations();
        return pointed == 0 ? SketchpadResult::success() : documentRef->setFixed(pointed, false);
      default:
        break;
    }
    if ( pointed == 0 || documentRef->getModel().get(pointed) == nullptr ) {
        return SketchpadResult::failure(SketchpadResult::NOTHING_POINTED,
            java::String("point at something to use ") + B::getLabel(button));
    }
    switch ( button ) {
      case B::DELETE_ENTITY:
        if ( moving != 0 ) {
            // What moves is deleted, and is not left to be merged
            clearMotion();
            pendingDummies.clear();
            documentRef->endCommand(true);
        }
        pick = SketchpadPick();
        pick.setPosition(scopeX, scopeY);
        return documentRef->deleteEntity(pointed);
      case B::HORV:
        return documentRef->makeHorizontalOrVertical(pointed);
      case B::TIE:
        return documentRef->setAttacher(pointed, !documentRef->getModel().isAttacher(pointed));
      case B::DESIGNATE:
        return documentRef->setDesignated(pointed, true);
      case B::FIX:
        return documentRef->setFixed(pointed, true);
      case B::CHANGE_INSTANCE:
        return documentRef->changeInstance(pointed, registers.getMasterPictureId());
      case B::DISMEMBER:
        return documentRef->dismember(pointed);
      case B::TRANSPARENT:
        return documentRef->setVisibility(pointed,
            documentRef->getModel().get(pointed)->getVisibility() == SketchpadVisibility::VISIBLE ?
                SketchpadVisibility::CONSTRUCTION : SketchpadVisibility::VISIBLE);
      default:
        return SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT, "unknown button");
    }
}

SketchpadResult
SketchpadPen::draw()
{
    SketchpadModel &model = documentRef->getModel();
    documentRef->beginCommand();
    const SketchpadPlace start = getPlace();
    if ( circleCenterId != 0 && model.isKind(circleCenterId, K::POINT) ) {
        const int centerId = circleCenterId;
        circleCenterId = 0;
        // The end begins over the start, but it is other point
        const int pictureId = documentRef->getCurrentPictureId();
        int startId = start.getPointId();
        if ( startId == centerId ) {
            documentRef->endCommand(false);
            return SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT,
                "the arc must begin away from its center");
        }
        if ( startId == 0 ) {
            startId = model.addPoint(pictureId, start.getX(), start.getY());
            SketchpadPlace onLines = start;
            const SketchpadResult dropped = documentRef->dropPoint(startId, onLines);
            if ( !dropped.isOk() ) {
                return dropped;
            }
            documentRef->beginCommand();
        }
        const int endId = model.addPoint(pictureId, model.get(startId)->getX(), model.get(startId)->getY());
        const SketchpadResult arc = SketchpadTopologyEditor::createArc(model, pictureId, centerId, startId, endId,
            0.0);
        if ( !arc.isOk() ) {
            documentRef->endCommand(false);
            return arc;
        }
        sweep = 0.0;
        beginMotion(TURNING, arc.getId());
        moved.clear();
        moved.add(endId);
        return arc;
    }
    int startId = start.getPointId();
    if ( startId == 0 ) {
        const SketchpadResult created = documentRef->createPoint(start);
        if ( !created.isOk() ) {
            return created;
        }
        startId = created.getId();
        documentRef->beginCommand();
    }
    const SketchpadEntity &from = *model.get(startId);
    const int pictureId = documentRef->getCurrentPictureId();
    const int endId = model.addPoint(pictureId, from.getX(), from.getY());
    const int lineId = model.addLine(pictureId, startId, endId);
    beginMotion(MOVING, endId);
    return SketchpadResult::success(lineId);
}

SketchpadResult
SketchpadPen::placeCenter()
{
    const SketchpadResult result = documentRef->createPoint(getPlace());
    if ( result.isOk() ) {
        circleCenterId = result.getId();
    }
    return result;
}

SketchpadResult
SketchpadPen::beginMove()
{
    const int id = pick.getEntityId();
    if ( id == 0 ) {
        return SketchpadResult::failure(SketchpadResult::NOTHING_POINTED, "point at something to move it");
    }
    if ( documentRef->getMovedVariables(id).isEmpty() ) {
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE, "a constraint has no place of its own");
    }
    documentRef->beginCommand();
    beginMotion(MOVING, id);
    return SketchpadResult::success(id);
}

SketchpadResult
SketchpadPen::createInstance()
{
    documentRef->beginCommand();
    const SketchpadResult result = documentRef->createInstance(registers.getMasterPictureId(), 0.0, 0.0,
        documentRef->getWindow().toPageX(scopeX), documentRef->getWindow().toPageY(scopeY));
    if ( result.isOk() ) {
        documentRef->beginCommand();
        pick = SketchpadPick();
        pick.setPosition(scopeX, scopeY);
        beginMotion(MOVING, result.getId());
    }
    return result;
}

SketchpadResult
SketchpadPen::copyDefinition(int slot)
{
    const SketchpadModel &model = documentRef->getModel();
    const int definitionId = registers.getDefinition(slot);
    const SketchpadPicture *definitionRef = model.getPicture(definitionId);
    if ( definitionRef == nullptr ) {
        return SketchpadResult::failure(SketchpadResult::UNKNOWN_PICTURE,
            java::String::format("no picture is assigned to copy %d", slot + 1));
    }
    // The designated things take the attachers in order, and the pointed one
    // the next
    java::ArrayList<int> targets;
    const java::ArrayList<int> &own = model.getPicture(documentRef->getCurrentPictureId())->getEntities();
    const long attacherCount = definitionRef->getAttachers().size();
    for ( long i = 0; i < own.size() && targets.size() < attacherCount; i++ ) {
        if ( model.get(own.get(i))->isDesignated() ) {
            targets.add(own.get(i));
        }
    }
    if ( pick.getEntityId() != 0 && targets.size() < attacherCount && !targets.contains(pick.getEntityId()) ) {
        targets.add(pick.getEntityId());
    }
    double minX;
    double minY;
    double maxX;
    double maxY;
    double scale = 1.0;
    if ( model.getBounds(definitionId, minX, minY, maxX, maxY) ) {
        const double extent = java::Math::max(maxX - minX, maxY - minY);
        if ( extent > 0.0 ) {
            scale = 2.0 * NEW_COPY_SIZE * documentRef->getWindow().getHalfSize() / extent;
        }
    }
    java::ArrayList<int> copies;
    const bool allTaken = targets.size() == attacherCount;
    const SketchpadResult result = documentRef->copyDefinition(definitionId, targets, getPageX(), getPageY(), scale,
        copies);
    if ( !result.isOk() ) {
        return result;
    }
    documentRef->clearDesignations();
    if ( !allTaken && result.getId() != 0 && !documentRef->getMovedVariables(result.getId()).isEmpty() ) {
        pick = SketchpadPick();
        pick.setPosition(scopeX, scopeY);
        documentRef->beginCommand();
        beginMotion(MOVING, result.getId());
    }
    return result;
}

SketchpadResult
SketchpadPen::createConstraint()
{
    const int type = registers.getConstraintType();
    if ( type >= T::INSTANCE_POINT3 ) {
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE, "it needs a three-dimensional picture");
    }
    documentRef->beginCommand();
    SketchpadModel &model = documentRef->getModel();
    const int pictureId = documentRef->getCurrentPictureId();
    const int count = SketchpadConstraintCatalog::getReferenceCount(type);
    const SketchpadWindow &window = documentRef->getWindow();
    const double centerX = window.toPageX(scopeX);
    const double centerY = window.toPageY(scopeY);
    const double radius = DUMMY_RADIUS * window.getHalfSize();
    java::ArrayList<int> references;
    pendingDummies.clear();
    for ( int i = 0; i < count; i++ ) {
        const double angle = 2.0 * java::Math::PI * i / count + 0.5 * java::Math::PI;
        const double x = centerX + radius * std::cos(angle);
        const double y = centerY + radius * std::sin(angle);
        if ( SketchpadConstraintCatalog::accepts(type, i, K::SCALAR) ) {
            // A new number, with the digits that show it
            const int scalarId = model.addScalar(pictureId, 0.0);
            model.addDigits(pictureId, scalarId, NEW_TEXT_SIZE * window.getHalfSize(), 0.0, centerX, centerY);
            references.add(scalarId);
            continue;
        }
        const int dummyId = model.addDummy(pictureId, x, y);
        references.add(dummyId);
        pendingDummies.add(dummyId);
    }
    const SketchpadResult result = documentRef->createConstraint(type, references, registers.getVariation());
    if ( !result.isOk() ) {
        pendingDummies.clear();
        return result;
    }
    // The first variable is what the pen points at; the next goes with it
    documentRef->beginCommand();
    const int first = pendingDummies.get(0);
    pendingDummies.remove(0L);
    beginMotion(MOVING, first);
    if ( !pick.isEmpty() ) {
        const SketchpadResult dropped = endMotion(true);
        if ( !dropped.isOk() ) {
            return dropped;
        }
    }
    return result;
}

SketchpadResult
SketchpadPen::createText(bool number)
{
    const double size = NEW_TEXT_SIZE * documentRef->getWindow().getHalfSize();
    const double x = documentRef->getWindow().toPageX(scopeX);
    const double y = documentRef->getWindow().toPageY(scopeY);
    const SketchpadResult result = number ? documentRef->createNumber(registers.getNumber(), size, 0.0, x, y) :
        documentRef->createText(registers.getText(), size, 0.0, x, y);
    if ( result.isOk() ) {
        pick = SketchpadPick();
        pick.setPosition(scopeX, scopeY);
        documentRef->beginCommand();
        beginMotion(MOVING, result.getId());
    }
    return result;
}

SketchpadResult
SketchpadPen::collectGarbage()
{
    if ( tracking ) {
        SketchpadWindow window = documentRef->getWindow();
        window.setCenter(getPageX(), getPageY());
        documentRef->setWindow(window);
        return SketchpadResult::success(pick.getEntityId());
    }
    const java::String problem = documentRef->getModel().validate();
    return problem.length() == 0 ? SketchpadResult::success() :
        SketchpadResult::failure(SketchpadResult::INCOMPATIBLE, problem);
}

SketchpadResult
SketchpadPen::turnKnob(double sizeFactor, double angle)
{
    if ( isInSpace() ) {
        return spacePen.turnKnob(sizeFactor, angle);
    }
    const int id = motion == STILL ? pick.getEntityId() : movingId;
    const SketchpadEntity *entityRef = documentRef->getModel().get(id);
    if ( entityRef == nullptr || !K::isFourThing(entityRef->getKind()) ) {
        return SketchpadResult::failure(SketchpadResult::NOTHING_POINTED,
            "the knob works on instances, texts and numbers");
    }
    const double size = entityRef->getSize() * sizeFactor;
    const double newAngle = entityRef->getAngle() + angle;
    if ( motion == STILL ) {
        return documentRef->setSizeAndAngle(id, size, newAngle);
    }
    // Inside the movement in course
    documentRef->getModel().get(id)->setSizeAndAngle(size, newAngle);
    updateMotion();
    return SketchpadResult::success(id);
}
