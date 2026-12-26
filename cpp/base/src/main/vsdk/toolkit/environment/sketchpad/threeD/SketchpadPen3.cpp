#include <cmath>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadConstraintCatalog.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadButton.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadDocument.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadRegisters.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadCommands3.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadPen3.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadRotation3.h"
#include "vsdk/toolkit/environment/sketchpad/topology/SketchpadTopologyEditor.h"

typedef SketchpadButton B;
typedef SketchpadConstraintType T;
typedef SketchpadEntityKind K;
typedef SketchpadTopologyEditor Editor;

static Vector3Dd
getPosition(const SketchpadEntity &entity)
{
    return Vector3Dd(entity.getValue(0), entity.getValue(1), entity.getValue(2));
}

static double
getDepth(const SketchpadView3 &view, const Vector3Dd &position)
{
    double u;
    double v;
    double depth;
    return view.project(position, u, v, depth) ? depth : view.getDistance();
}

SketchpadPen3::SketchpadPen3(SketchpadDocument *inDocumentRef)
    : documentRef(inDocumentRef), scopeX(0.0), scopeY(0.0), view(SketchpadView3::TOP), alongRay(false),
      snapping(true), movingId(0), movingIsNew(false), motionView(SketchpadView3::TOP), motionAlongRay(false),
      startV(0.0), pendingType(-1), pendingVariation(-1)
{
}

int
SketchpadPen3::getPendingCount() const
{
    return pendingType < 0 ? 0 :
        SketchpadConstraintCatalog::getReferenceCount(pendingType) - static_cast<int>(pendingVariables.size());
}

// The pick, if it is still in the drawing
int
SketchpadPen3::getPointedId() const
{
    const SketchpadEntity *entityRef = documentRef->getModel().get(pick.getEntityId());
    return entityRef != nullptr && entityRef->getPictureId() == documentRef->getCurrentPictureId() ?
        entityRef->getId() : 0;
}

SketchpadResult
SketchpadPen3::choose(int index)
{
    if ( index < 0 || index >= pick.getCandidates().size() ) {
        return SketchpadResult::failure(SketchpadResult::NOTHING_POINTED,
            java::String::format("there are %ld things here", pick.getCandidates().size()));
    }
    pick.choose(index);
    return SketchpadResult::success(pick.getEntityId());
}

void
SketchpadPen3::setWorkPoint(const Vector3Dd &position)
{
    if ( !(position == documentRef->getViewSet().getWorkPoint()) ) {
        SketchpadViewSet3 viewSet = documentRef->getViewSet();
        viewSet.setWorkPoint(position);
        documentRef->setViewSet(viewSet);
    }
}

// The work planes pass by the last point that was used
void
SketchpadPen3::select(int pointId)
{
    if ( documentRef->getModel().isKind(pointId, K::POINT3) ) {
        setWorkPoint(getPosition(*documentRef->getModel().get(pointId)));
    }
}

void
SketchpadPen3::moveTo(double inScopeX, double inScopeY, const SketchpadPicker &picker)
{
    const SketchpadViewSet3 &viewSet = documentRef->getViewSet();
    scopeX = inScopeX;
    scopeY = inScopeY;
    view = viewSet.findView(scopeX, scopeY);
    if ( snapping ) {
        pick = viewSet.pick(picker, documentRef->getModel(), scopeX, scopeY);
    }
    else {
        pick = SketchpadPick();
        pick.setPosition(scopeX, scopeY);
        pick.setView(view);
    }
    updateMotion();
}

// Movement

void
SketchpadPen3::beginMotion(int id, double depth)
{
    movingId = id;
    moved = documentRef->getMovedVariables(id);
    workPointBefore = documentRef->getViewSet().getWorkPoint();
    anchorMotion(depth);
    documentRef->touch();
}

// The movement is measured from here
void
SketchpadPen3::anchorMotion(double depth)
{
    const SketchpadModel &model = documentRef->getModel();
    const SketchpadViewSet3 &viewSet = documentRef->getViewSet();
    double u;
    motionView = view;
    motionAlongRay = alongRay;
    origins.clear();
    for ( long i = 0; i < moved.size(); i++ ) {
        origins.add(getPosition(*model.get(moved.get(i))));
    }
    viewSet.toView(view, scopeX, scopeY, u, startV);
    start = viewSet.getView(view).unproject(u, startV, depth);
}

void
SketchpadPen3::clearMotion()
{
    movingId = 0;
    moved.clear();
    origins.clear();
    movingIsNew = false;
    documentRef->touch();
}

void
SketchpadPen3::updateMotion()
{
    if ( movingId == 0 ) {
        return;
    }
    SketchpadModel &model = documentRef->getModel();
    const SketchpadViewSet3 &viewSet = documentRef->getViewSet();
    const SketchpadView3 &camera = viewSet.getView(view);
    if ( view != motionView || alongRay != motionAlongRay ) {
        anchorMotion(getDepth(camera, getPosition(*model.get(moved.get(0)))));
    }
    const bool single = moved.size() == 1 && model.isKind(movingId, K::POINT3);
    double u;
    double v;
    if ( alongRay && camera.isPerspective() ) {
        // The distance to the eye grows by a factor: it never passes by it
        viewSet.toView(view, scopeX, scopeY, u, v);
        const Vector3Dd anchor = single ? origins.get(0) : start;
        const Vector3Dd change = anchor.subtract(camera.getEye()).multiply(
            std::exp((v - startV) * camera.getHalfAperture()) - 1.0);
        for ( long i = 0; i < moved.size(); i++ ) {
            const Vector3Dd position = origins.get(i).add(change);
            model.get(moved.get(i))->setPosition3(position.x(), position.y(), position.z());
        }
    }
    else if ( single ) {
        // Goes to the things that are near the pen, with its own depth
        SketchpadEntity &point = *model.get(movingId);
        viewSet.toView(view, pick.getX(), pick.getY(), u, v);
        const Vector3Dd position = camera.unproject(u, v, getDepth(camera, getPosition(point)));
        point.setPosition3(position.x(), position.y(), position.z());
    }
    else {
        viewSet.toView(view, scopeX, scopeY, u, v);
        const Vector3Dd change = camera.unproject(u, v, getDepth(camera, start)).subtract(start);
        for ( long i = 0; i < moved.size(); i++ ) {
            const Vector3Dd position = origins.get(i).add(change);
            model.get(moved.get(i))->setPosition3(position.x(), position.y(), position.z());
        }
    }
    if ( documentRef->isSolving() ) {
        documentRef->solve(moved);
    }
    else {
        documentRef->carryAttachers(documentRef->getCurrentPictureId());
        documentRef->touch();
    }
}

// True if the thing pointed at is also there in the coordinate that is not seen
bool
SketchpadPen3::isAtSameDepth(int id) const
{
    const SketchpadModel &model = documentRef->getModel();
    const SketchpadViewSet3 &viewSet = documentRef->getViewSet();
    const java::ArrayList<int> variables = documentRef->getMovedVariables(id);
    if ( variables.isEmpty() ) {
        return false;
    }
    double depth = getDepth(viewSet.getView(view), getPosition(*model.get(variables.get(0))));
    if ( variables.size() > 1 ) {
        // Where the pen has the line
        double u;
        double v;
        viewSet.toView(view, scopeX, scopeY, u, v);
        const Vector3Dd origin = origins.isEmpty() ? start : start.add(
            getPosition(*model.get(variables.get(0))).subtract(origins.get(0)));
        depth = getDepth(viewSet.getView(view), origin);
    }
    const double target = model.isKind(getPointedId(), K::INSTANCE3) ?
        getDepth(viewSet.getView(view), getPosition(*model.get(getPointedId()))) : pick.getDepth();
    return java::Math::abs(depth - target) <= viewSet.getTolerance(view, target);
}

SketchpadResult
SketchpadPen3::endMotion(bool merging)
{
    if ( movingId == 0 ) {
        return SketchpadResult::success();
    }
    SketchpadModel &model = documentRef->getModel();
    const int id = movingId;
    const int targetId = getPointedId();
    // Along the ray the pen is not over what it moves
    const bool isMerging = merging && targetId != 0 && targetId != id && snapping &&
        !(motionAlongRay && documentRef->getViewSet().getView(view).isPerspective());
    SketchpadResult result = SketchpadResult::success(id);
    if ( isMerging && model.isKind(id, K::POINT3) ) {
        // A new point is the one pointed at. Other that is only seen over it
        // from this side stays apart
        if ( model.isKind(targetId, K::POINT3) && (movingIsNew ||
            documentRef->getViewSet().getView(view).isPerspective() || isAtSameDepth(id)) ) {
            result = Editor::merge(model, id, targetId);
        }
        else if ( movingIsNew && model.isKind(targetId, K::LINE3) &&
            documentRef->getViewSet().getView(view).isPerspective() ) {
            // On the line, not in front of it
            double u;
            double v;
            documentRef->getViewSet().toView(view, pick.getX(), pick.getY(), u, v);
            const Vector3Dd position = documentRef->getViewSet().getView(view).unproject(u, v, pick.getDepth());
            model.get(id)->setPosition3(position.x(), position.y(), position.z());
        }
        if ( result.isOk() && model.get(id) != nullptr ) {
            keepOnLines(id);
        }
    }
    else if ( isMerging && model.get(targetId)->getKind() == model.get(id)->getKind() && isAtSameDepth(id) ) {
        const SketchpadResult merged = Editor::merge(model, id, targetId);
        // Two things that can not be one are only one over the other
        if ( merged.isOk() ) {
            result = merged;
        }
    }
    clearMotion();
    if ( result.isOk() ) {
        SketchpadCommands3(*documentRef).settle();
    }
    documentRef->endCommand(result.isOk());
    select(result.getId());
    return result;
}

SketchpadResult
SketchpadPen3::lose()
{
    return endMotion(false);
}

void
SketchpadPen3::cancel()
{
    pendingType = -1;
    pendingVariables.clear();
    if ( movingId == 0 ) {
        return;
    }
    clearMotion();
    documentRef->endCommand(false);
    setWorkPoint(workPointBefore);
}

// Buttons

SketchpadResult
SketchpadPen3::press(int button, const SketchpadRegisters &registers, bool tracking)
{
    if ( button == B::STOP ) {
        return movingId == 0 && pendingType >= 0 ? addVariable() : endMotion(true);
    }
    const SketchpadResult possible = SketchpadCommands3(*documentRef).check();
    if ( !possible.isOk() ) {
        return possible;
    }
    pendingType = -1;
    pendingVariables.clear();
    // These two act on the thing that moves; the others leave it first
    const int moving = button == B::CHANGE_INSTANCE || button == B::DELETE_ENTITY ? movingId : 0;
    if ( movingId != 0 && moving == 0 ) {
        const SketchpadResult ended = endMotion(true);
        if ( !ended.isOk() ) {
            return ended;
        }
        if ( button == B::DRAW && documentRef->getModel().isKind(ended.getId(), K::POINT3) ) {
            // A chain of lines: the new one begins where the last ended
            pick.setEntityId(ended.getId());
        }
    }
    switch ( button ) {
      case B::DRAW:
        return draw();
      case B::MOVE:
        return beginMove();
      case B::INSTANCE:
        return createInstance(registers.getMasterPictureId());
      case B::CONSTRAINT:
        return createConstraint(registers);
      case B::NUMBER:
        return createNumber();
      case B::GARBAGE:
        return collectGarbage(tracking);
      case B::CIRCLE_CENTER:
      case B::COPY_1:
      case B::COPY_2:
      case B::COPY_3:
      case B::COPY_4:
      case B::TEXT:
      case B::DISMEMBER:
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE,
            java::String("only flat pictures have ") + B::getLabel(button));
      default:
        break;
    }
    const int pointed = moving != 0 ? moving : getPointedId();
    if ( button == B::UNFIX ) {
        documentRef->clearDesignations();
        return pointed == 0 ? SketchpadResult::success() : documentRef->setFixed(pointed, false);
    }
    if ( pointed == 0 ) {
        return SketchpadResult::failure(SketchpadResult::NOTHING_POINTED,
            java::String("point at something to use ") + B::getLabel(button));
    }
    select(pointed);
    const SketchpadModel &model = documentRef->getModel();
    switch ( button ) {
      case B::DELETE_ENTITY:
        if ( moving != 0 ) {
            // One command: it is as if the movement had not been
            clearMotion();
        }
        pick = SketchpadPick();
        pick.setPosition(scopeX, scopeY);
        pick.setView(view);
        return documentRef->deleteEntity(pointed);
      case B::HORV:
        return SketchpadCommands3(*documentRef).alignLine(pointed, view);
      case B::TIE:
        return documentRef->setAttacher(pointed, !model.isAttacher(pointed));
      case B::DESIGNATE:
        return documentRef->setDesignated(pointed, true);
      case B::FIX:
        return documentRef->setFixed(pointed, true);
      case B::CHANGE_INSTANCE: {
        const SketchpadResult result = documentRef->changeInstance(pointed, registers.getMasterPictureId());
        if ( moving != 0 ) {
            // The movement goes on, or ends with the command that failed
            if ( result.isOk() ) {
                documentRef->beginCommand();
            }
            else {
                clearMotion();
            }
        }
        return result;
      }
      case B::TRANSPARENT:
        return documentRef->setVisibility(pointed,
            model.get(pointed)->getVisibility() == SketchpadVisibility::VISIBLE ?
                SketchpadVisibility::CONSTRUCTION : SketchpadVisibility::VISIBLE);
      default:
        return SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT, "unknown button");
    }
}

// The point where the pen is: the one pointed at, or a new one
int
SketchpadPen3::makePoint()
{
    SketchpadModel &model = documentRef->getModel();
    const int pointed = getPointedId();
    if ( model.isKind(pointed, K::POINT3) ) {
        select(pointed);
        return pointed;
    }
    const SketchpadViewSet3 &viewSet = documentRef->getViewSet();
    double u;
    double v;
    viewSet.toView(view, pick.getX(), pick.getY(), u, v);
    const bool isOnLine = viewSet.getView(view).isPerspective() && model.isKind(pointed, K::LINE3);
    const Vector3Dd position = isOnLine ? viewSet.getView(view).unproject(u, v, pick.getDepth()) :
        viewSet.placeOnWorkPlane(view, u, v);
    const int id = model.addPoint3(documentRef->getCurrentPictureId(), position.x(), position.y(), position.z());
    keepOnLines(id);
    select(id);
    return id;
}

// A constraint with each line that is under the pen and passes by the point
void
SketchpadPen3::keepOnLines(int pointId)
{
    SketchpadModel &model = documentRef->getModel();
    const Vector3Dd position = getPosition(*model.get(pointId));
    const SketchpadViewSet3 &viewSet = documentRef->getViewSet();
    const double tolerance = viewSet.getTolerance(view, getDepth(viewSet.getView(view), position));
    for ( long i = 0; i < pick.getCandidates().size(); i++ ) {
        const int lineId = pick.getCandidates().get(i);
        if ( !model.isKind(lineId, K::LINE3) || model.get(lineId)->getReferences().contains(pointId) ) {
            continue;
        }
        const java::ArrayList<int> ends = model.get(lineId)->getReferences();
        const Vector3Dd from = getPosition(*model.get(ends.get(0)));
        const Vector3Dd line = getPosition(*model.get(ends.get(1))).subtract(from);
        const double squared = line.lengthSquared();
        const double t = squared <= 0.0 ? 0.0 :
            java::Math::max(0.0, java::Math::min(1.0, position.subtract(from).dotProduct(line) / squared));
        if ( from.add(line.multiply(t)).distance(position) > tolerance ) {
            continue;
        }
        java::ArrayList<int> references;
        references.add(pointId);
        references.addAll(ends);
        bool known = false;
        const java::ArrayList<int> &dependents = model.get(pointId)->getDependents();
        for ( long j = 0; j < dependents.size() && !known; j++ ) {
            const SketchpadEntity &other = *model.get(dependents.get(j));
            known = other.getKind() == K::CONSTRAINT && other.getConstraintType() == T::POINT_ON_LINE3 &&
                other.getReferences().equals(references);
        }
        if ( !known ) {
            Editor::createConstraint(model, documentRef->getCurrentPictureId(), T::POINT_ON_LINE3, references, 0,
                Editor::DEFAULT_REFERENCE_ONLY, true);
        }
    }
}

SketchpadResult
SketchpadPen3::draw()
{
    const Vector3Dd workPoint = documentRef->getViewSet().getWorkPoint();
    documentRef->beginCommand();
    SketchpadModel &model = documentRef->getModel();
    const int startId = makePoint();
    const Vector3Dd position = getPosition(*model.get(startId));
    const int pictureId = documentRef->getCurrentPictureId();
    const int endId = model.addPoint3(pictureId, position.x(), position.y(), position.z());
    const int lineId = model.addLine3(pictureId, startId, endId);
    beginMotion(endId, getDepth(documentRef->getViewSet().getView(view), position));
    workPointBefore = workPoint;
    movingIsNew = true;
    return SketchpadResult::success(lineId);
}

SketchpadResult
SketchpadPen3::beginMove()
{
    const int id = getPointedId();
    if ( id == 0 ) {
        return SketchpadResult::failure(SketchpadResult::NOTHING_POINTED, "point at something to move it");
    }
    if ( documentRef->getMovedVariables(id).isEmpty() ) {
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE, "it has no place of its own");
    }
    documentRef->beginCommand();
    beginMotion(id, pick.getDepth());
    return SketchpadResult::success(id);
}

SketchpadResult
SketchpadPen3::createInstance(int masterPictureId)
{
    double u;
    double v;
    documentRef->getViewSet().toView(view, scopeX, scopeY, u, v);
    const Vector3Dd position = documentRef->getViewSet().placeOnWorkPlane(view, u, v);
    documentRef->beginCommand();
    const SketchpadResult result = Editor::createInstance3(documentRef->getModel(),
        documentRef->getCurrentPictureId(), masterPictureId, position.x(), position.y(), position.z(), 1.0);
    if ( !result.isOk() ) {
        documentRef->endCommand(false);
        return result;
    }
    beginMotion(result.getId(), getDepth(documentRef->getViewSet().getView(view), position));
    return result;
}

SketchpadResult
SketchpadPen3::createConstraint(const SketchpadRegisters &registers)
{
    const int type = SketchpadCommands3::toSpaceType(registers.getConstraintType());
    if ( type < 0 || type == T::INSTANCE_POINT3 ) {
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE,
            java::String("there is no such constraint in space: ") +
                SketchpadConstraintCatalog::get(registers.getConstraintType()).nameRef);
    }
    pendingType = type;
    pendingVariation = registers.getVariation();
    if ( SketchpadConstraintCatalog::accepts(type, 0, K::SCALAR) ) {
        // It is made with the constraint
        pendingVariables.add(0);
    }
    return pick.isEmpty() ? SketchpadResult::success() : addVariable();
}

// True if the constraint has, from this variable, the two ends of a line
static bool
wantsLine(int type, long index)
{
    switch ( type ) {
      case T::FIXED_DISTANCE3:
      case T::AXIS_ALIGNED3:
        return index == 0;
      case T::EQUAL_LENGTH3:
      case T::PARALLEL_OR_PERPENDICULAR3:
        return index == 0 || index == 2;
      case T::POINT_ON_LINE3:
      case T::SCALAR_DISTANCE3:
        return index == 1;
      default:
        return false;
    }
}

SketchpadResult
SketchpadPen3::addVariable()
{
    const SketchpadModel &model = documentRef->getModel();
    const int id = getPointedId();
    if ( model.isKind(id, K::POINT3) ) {
        select(id);
        pendingVariables.add(id);
    }
    else if ( model.isKind(id, K::LINE3) && wantsLine(pendingType, pendingVariables.size()) ) {
        pendingVariables.addAll(model.get(id)->getReferences());
    }
    else {
        return SketchpadResult::failure(SketchpadResult::NOTHING_POINTED,
            java::String("point at a vertex for ") + SketchpadConstraintCatalog::get(pendingType).nameRef);
    }
    if ( getPendingCount() > 0 ) {
        return SketchpadResult::success(id);
    }
    const int type = pendingType;
    const java::ArrayList<int> references = pendingVariables;
    pendingType = -1;
    pendingVariables.clear();
    if ( type == T::SCALAR_DISTANCE3 ) {
        return SketchpadCommands3(*documentRef).createDistance(references.get(1), references.get(2));
    }
    return documentRef->createConstraint(type, references, pendingVariation);
}

// The length of a line
SketchpadResult
SketchpadPen3::createNumber()
{
    const int id = getPointedId();
    if ( !documentRef->getModel().isKind(id, K::LINE3) ) {
        return SketchpadResult::failure(SketchpadResult::NOTHING_POINTED, "point at a line to show its length");
    }
    const java::ArrayList<int> ends = documentRef->getModel().get(id)->getReferences();
    return SketchpadCommands3(*documentRef).createDistance(ends.get(0), ends.get(1));
}

SketchpadResult
SketchpadPen3::collectGarbage(bool tracking)
{
    if ( tracking ) {
        SketchpadViewSet3 viewSet = documentRef->getViewSet();
        double u;
        double v;
        viewSet.toView(view, pick.getX(), pick.getY(), u, v);
        viewSet.move(view, u, v);
        documentRef->setViewSet(viewSet);
        return SketchpadResult::success(pick.getEntityId());
    }
    const java::String problem = documentRef->getModel().validate();
    return problem.length() == 0 ? SketchpadResult::success() :
        SketchpadResult::failure(SketchpadResult::INCOMPATIBLE, problem);
}

SketchpadResult
SketchpadPen3::turnKnob(double sizeFactor, double angle)
{
    const int id = movingId == 0 ? getPointedId() : movingId;
    SketchpadModel &model = documentRef->getModel();
    if ( !model.isKind(id, K::INSTANCE3) ) {
        return SketchpadResult::failure(SketchpadResult::NOTHING_POINTED, "the knob works on instances");
    }
    if ( !(sizeFactor > 0.0) || !std::isfinite(sizeFactor) || !std::isfinite(angle) ) {
        return SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT, "the size must be positive");
    }
    Vector3Dd right;
    Vector3Dd up;
    Vector3Dd toEye;
    documentRef->getViewSet().getView(view).getAxes(right, up, toEye);
    SketchpadEntity &instance = *model.get(id);
    const double logarithm = instance.getValue(6) + std::log(sizeFactor);
    const Vector3Dd rotation = SketchpadRotation3::compose(toEye.multiply(-angle),
        Vector3Dd(instance.getValue(3), instance.getValue(4), instance.getValue(5)));
    if ( movingId == 0 ) {
        return SketchpadCommands3(*documentRef).setInstance(id, std::exp(logarithm), rotation);
    }
    // Inside the movement in course
    instance.setValue(3, rotation.x());
    instance.setValue(4, rotation.y());
    instance.setValue(5, rotation.z());
    instance.setValue(6, logarithm);
    updateMotion();
    return SketchpadResult::success(id);
}
