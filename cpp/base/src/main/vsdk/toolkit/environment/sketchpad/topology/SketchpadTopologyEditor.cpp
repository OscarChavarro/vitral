#include <cmath>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"

#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadConstraintCatalog.h"
#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadConstraintEvaluator.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadModel.h"
#include "vsdk/toolkit/environment/sketchpad/topology/SketchpadTopologyEditor.h"

typedef SketchpadConstraintType T;
typedef SketchpadEntityKind K;

static SketchpadResult
unknownEntity(int id)
{
    return SketchpadResult::failure(SketchpadResult::UNKNOWN_ENTITY,
        java::String("there is no entity ") + java::String::valueOf(id));
}

static SketchpadResult
unknownPicture(int id)
{
    return SketchpadResult::failure(SketchpadResult::UNKNOWN_PICTURE,
        java::String("there is no picture ") + java::String::valueOf(id));
}

SketchpadResult
SketchpadTopologyEditor::createArc(SketchpadModel &model, int pictureId, int centerId, int startId, int endId,
    double sweep)
{
    if ( model.getPicture(pictureId) == nullptr ) {
        return unknownPicture(pictureId);
    }
    if ( !model.isKind(centerId, K::POINT) || !model.isKind(startId, K::POINT) || !model.isKind(endId, K::POINT) ||
        centerId == startId || centerId == endId ) {
        return SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT,
            "an arc needs a center point and other points for its ends");
    }
    const int arcId = model.addArc(pictureId, centerId, startId, endId, sweep);
    if ( startId != endId ) {
        java::ArrayList<int> references;
        references.add(centerId);
        references.add(startId);
        references.add(endId);
        createConstraint(model, pictureId, T::EQUAL_DISTANCE, references, 0, DEFAULT_REFERENCE_ONLY, true);
    }
    return SketchpadResult::success(arcId);
}

bool
SketchpadTopologyEditor::isAttachable(const SketchpadModel &model, int id)
{
    return model.isKind(id, K::POINT) || model.isKind(id, K::POINT3);
}

int
SketchpadTopologyEditor::addInstancePoint(SketchpadModel &model, int instanceId, int masterPointId)
{
    const SketchpadEntity &instance = *model.get(instanceId);
    const SketchpadEntity &masterPoint = *model.get(masterPointId);
    const int pictureId = instance.getPictureId();
    int pointId;
    int type;
    if ( instance.getKind() == K::INSTANCE ) {
        const SketchpadTransform2D transform = model.getInstanceTransform(instance);
        pointId = model.addPoint(pictureId, transform.transformX(masterPoint.getX(), masterPoint.getY()),
            transform.transformY(masterPoint.getX(), masterPoint.getY()));
        type = T::INSTANCE_POINT;
    }
    else {
        pointId = model.addPoint3(pictureId, 0, 0, 0);
        type = T::INSTANCE_POINT3;
    }
    java::ArrayList<int> references;
    references.add(pointId);
    references.add(instanceId);
    references.add(masterPointId);
    const int constraintId = model.addConstraint(pictureId, type, references, 0,
        SketchpadConstraintCatalog::get(type).referenceOnlyMask, true);
    if ( type == T::INSTANCE_POINT3 ) {
        double residuals[SketchpadConstraintEvaluator::MAXIMUM_RESIDUALS];
        SketchpadConstraintEvaluator::evaluate(model, *model.get(constraintId), residuals);
        model.get(pointId)->setPosition3(-residuals[0], -residuals[1], -residuals[2]);
    }
    return pointId;
}

SketchpadResult
SketchpadTopologyEditor::createInstance(SketchpadModel &model, int pictureId, int masterPictureId, double size,
    double angle, double x, double y)
{
    if ( model.getPicture(pictureId) == nullptr ) {
        return unknownPicture(pictureId);
    }
    if ( model.getPicture(masterPictureId) == nullptr ) {
        return unknownPicture(masterPictureId);
    }
    if ( model.getPicture(pictureId)->isThreeDimensional() ||
        model.getPicture(masterPictureId)->isThreeDimensional() ) {
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE, "both pictures must be flat");
    }
    model.defineNaturalSize(masterPictureId);
    const double naturalSize = model.getPicture(masterPictureId)->getNaturalSize();
    const double usedSize = size > 0.0 ? size : (naturalSize > 0.0 ? naturalSize : 1.0);
    const int instanceId = model.addInstance(pictureId, masterPictureId, usedSize, angle, x, y);
    // A copy: with a picture inside itself the list may grow
    const java::ArrayList<int> attachers = model.getPicture(masterPictureId)->getAttachers();
    for ( long i = 0; i < attachers.size(); i++ ) {
        if ( isAttachable(model, attachers.get(i)) ) {
            addInstancePoint(model, instanceId, attachers.get(i));
        }
    }
    return SketchpadResult::success(instanceId);
}

SketchpadResult
SketchpadTopologyEditor::createInstance3(SketchpadModel &model, int pictureId, int masterPictureId, double x,
    double y, double z, double scale)
{
    if ( model.getPicture(pictureId) == nullptr ) {
        return unknownPicture(pictureId);
    }
    if ( model.getPicture(masterPictureId) == nullptr ) {
        return unknownPicture(masterPictureId);
    }
    if ( !model.getPicture(pictureId)->isThreeDimensional() ||
        !model.getPicture(masterPictureId)->isThreeDimensional() || scale <= 0.0 ) {
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE,
            "both pictures must be three-dimensional and the scale positive");
    }
    const double values[7] = {x, y, z, 0, 0, 0, std::log(scale)};
    const int instanceId = model.addInstance3(pictureId, masterPictureId, values);
    const java::ArrayList<int> attachers = model.getPicture(masterPictureId)->getAttachers();
    for ( long i = 0; i < attachers.size(); i++ ) {
        if ( isAttachable(model, attachers.get(i)) ) {
            addInstancePoint(model, instanceId, attachers.get(i));
        }
    }
    return SketchpadResult::success(instanceId);
}

// When all its variables are real: what depends on the drawing
void
SketchpadTopologyEditor::completeConstraint(SketchpadModel &model, SketchpadEntity &constraint)
{
    if ( !SketchpadConstraintEvaluator::hasVariables(model, constraint) ) {
        return;
    }
    if ( constraint.getVariation() == NEAREST_VARIATION ) {
        constraint.setVariation(SketchpadConstraintEvaluator::findNearestVariation(model, constraint));
    }
    constraint.setSnapshotLength(SketchpadConstraintEvaluator::measureSnapshot(model, constraint));
}

SketchpadResult
SketchpadTopologyEditor::createConstraint(SketchpadModel &model, int pictureId, int type,
    const java::ArrayList<int> &references, int variation, int referenceOnlyMask, bool automatic)
{
    if ( model.getPicture(pictureId) == nullptr ) {
        return unknownPicture(pictureId);
    }
    if ( type < 0 || type >= T::COUNT ) {
        return SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT, "unknown type of constraint");
    }
    const SketchpadConstraintDescriptor &descriptor = SketchpadConstraintCatalog::get(type);
    if ( references.size() != SketchpadConstraintCatalog::getReferenceCount(type) ) {
        return SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT,
            java::String::format("%s needs %d variables", descriptor.nameRef,
                SketchpadConstraintCatalog::getReferenceCount(type)));
    }
    if ( variation >= descriptor.variationCount || variation < NEAREST_VARIATION ) {
        return SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT,
            java::String::format("%s has %d variations", descriptor.nameRef, descriptor.variationCount));
    }
    for ( long i = 0; i < references.size(); i++ ) {
        const SketchpadEntity *entityRef = model.get(references.get(i));
        if ( entityRef == nullptr ) {
            return unknownEntity(references.get(i));
        }
        const bool inMaster = (type == T::INSTANCE_POINT || type == T::INSTANCE_POINT3) && i == 2;
        if ( entityRef->getPictureId() != pictureId && !inMaster ) {
            return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE,
                java::String::format("entity %d is in other picture", references.get(i)));
        }
        if ( entityRef->getKind() != K::DUMMY &&
            !SketchpadConstraintCatalog::accepts(type, static_cast<int>(i), entityRef->getKind()) ) {
            return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE,
                java::String::format("a %s can not be variable %ld of %s", K::getName(entityRef->getKind()), i + 1,
                    descriptor.nameRef));
        }
    }
    SketchpadEntity candidate(0, K::CONSTRAINT, pictureId);
    candidate.setConstraintType(type);
    candidate.getReferences().addAll(references);
    if ( isDegenerate(candidate) ) {
        return SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT,
            java::String::format("%s needs different variables", descriptor.nameRef));
    }
    const int constraintId = model.addConstraint(pictureId, type, references, variation,
        referenceOnlyMask == DEFAULT_REFERENCE_ONLY ? descriptor.referenceOnlyMask : referenceOnlyMask, automatic);
    completeConstraint(model, *model.get(constraintId));
    return SketchpadResult::success(constraintId);
}

// Without recursion: a chain of dependents may be long
void
SketchpadTopologyEditor::removeTree(SketchpadModel &model, int id)
{
    java::ArrayList<int> pending;
    java::ArrayList<int> looseCandidates;
    pending.add(id);
    while ( pending.size() > 0 ) {
        const SketchpadEntity *entityRef = model.get(pending.get(pending.size() - 1));
        if ( entityRef == nullptr ) {
            pending.remove(pending.size() - 1);
            continue;
        }
        if ( entityRef->getDependents().size() > 0 ) {
            const int dependentId = entityRef->getDependents().get(entityRef->getDependents().size() - 1);
            const SketchpadEntity &dependent = *model.get(dependentId);
            // The points that an instance put in the picture go with it
            const bool isInstance = entityRef->getKind() == K::INSTANCE || entityRef->getKind() == K::INSTANCE3;
            if ( isInstance && dependent.getKind() == K::CONSTRAINT && dependent.isAutomatic() &&
                (dependent.getConstraintType() == T::INSTANCE_POINT ||
                    dependent.getConstraintType() == T::INSTANCE_POINT3) ) {
                looseCandidates.add(dependent.getReference(0));
            }
            pending.add(dependentId);
            continue;
        }
        if ( entityRef->getKind() == K::ARC ) {
            // And the relation that an arc made between its ends
            const int centerId = entityRef->getReference(0);
            const int startId = entityRef->getReference(1);
            const int endId = entityRef->getReference(2);
            const java::ArrayList<int> dependents = model.get(centerId)->getDependents();
            for ( long i = 0; i < dependents.size(); i++ ) {
                const SketchpadEntity &other = *model.get(dependents.get(i));
                if ( other.getKind() == K::CONSTRAINT && other.isAutomatic() &&
                    other.getConstraintType() == T::EQUAL_DISTANCE && other.getReference(0) == centerId &&
                    other.getReference(1) == startId && other.getReference(2) == endId ) {
                    pending.add(0, other.getId());
                    break;
                }
            }
        }
        model.remove(entityRef->getId());
        pending.remove(pending.size() - 1);
    }
    for ( long i = 0; i < looseCandidates.size(); i++ ) {
        const SketchpadEntity *entityRef = model.get(looseCandidates.get(i));
        if ( entityRef != nullptr && entityRef->getDependents().isEmpty() ) {
            model.remove(entityRef->getId());
        }
    }
}

SketchpadResult
SketchpadTopologyEditor::deleteEntity(SketchpadModel &model, int id)
{
    if ( model.get(id) == nullptr ) {
        return unknownEntity(id);
    }
    removeTree(model, id);
    return SketchpadResult::success();
}

int
SketchpadTopologyEditor::findRoot(IdMap &parents, int id)
{
    int root = id;
    while ( parents.containsKey(root) && *parents.get(root) != root ) {
        root = *parents.get(root);
    }
    return root;
}

static double
squaredDistance(const SketchpadEntity &a, const SketchpadEntity &b)
{
    const double dx = a.getX() - b.getX();
    const double dy = a.getY() - b.getY();
    const double dz = SketchpadEntityKind::is3D(a.getKind()) ? a.getZ() - b.getZ() : 0.0;
    return dx * dx + dy * dy + dz * dz;
}

// Adds to `outPairs` what must be merged when `a` and `b` are
bool
SketchpadTopologyEditor::pairForMerge(const SketchpadModel &model, int a, int b, java::ArrayList<int> &outPairs,
    java::String &outProblem)
{
    const SketchpadEntity &first = *model.get(a);
    const SketchpadEntity &second = *model.get(b);
    if ( first.getPictureId() != second.getPictureId() ) {
        outProblem = "the entities are in different pictures";
        return false;
    }
    const K::Value kind = first.getKind();
    if ( kind == K::DUMMY || second.getKind() == K::DUMMY ) {
        const K::Value other = kind == K::DUMMY ? second.getKind() : kind;
        if ( K::getValueCount(other) == 0 || K::is3D(other) ) {
            outProblem = java::String::format("a dummy can not become a %s", K::getName(other));
            return false;
        }
        // The constraints that use the dummy must be possible with the other
        const SketchpadEntity &dummy = kind == K::DUMMY ? first : second;
        for ( long i = 0; i < dummy.getDependents().size(); i++ ) {
            const SketchpadEntity &constraint = *model.get(dummy.getDependents().get(i));
            for ( int j = 0; j < constraint.getReferences().size(); j++ ) {
                if ( constraint.getReference(j) == dummy.getId() && other != K::DUMMY &&
                    !SketchpadConstraintCatalog::accepts(constraint.getConstraintType(), j, other) ) {
                    outProblem = java::String::format("a %s can not be variable %d of %s", K::getName(other), j + 1,
                        SketchpadConstraintCatalog::get(constraint.getConstraintType()).nameRef);
                    return false;
                }
            }
        }
        return true;
    }
    if ( kind != second.getKind() ) {
        outProblem = java::String::format("a %s and a %s can not be merged", K::getName(kind),
            K::getName(second.getKind()));
        return false;
    }
    switch ( kind ) {
      case K::LINE:
      case K::LINE3: {
        // The ends that are nearer go together
        const SketchpadEntity &a0 = *model.get(first.getReference(0));
        const SketchpadEntity &a1 = *model.get(first.getReference(1));
        const SketchpadEntity &b0 = *model.get(second.getReference(0));
        const SketchpadEntity &b1 = *model.get(second.getReference(1));
        const bool reversed = squaredDistance(a0, b1) + squaredDistance(a1, b0) <
            squaredDistance(a0, b0) + squaredDistance(a1, b1);
        outPairs.add(a0.getId());
        outPairs.add(reversed ? b1.getId() : b0.getId());
        outPairs.add(a1.getId());
        outPairs.add(reversed ? b0.getId() : b1.getId());
        return true;
      }
      case K::CONSTRAINT:
        if ( first.getConstraintType() != second.getConstraintType() ||
            first.getVariation() != second.getVariation() ) {
            outProblem = "the constraints are of different types";
            return false;
        }
        break;
      case K::INSTANCE:
      case K::INSTANCE3: {
        if ( first.getMasterPictureId() != second.getMasterPictureId() ) {
            outProblem = "the instances have different masters";
            return false;
        }
        for ( long i = 0; i < first.getDependents().size(); i++ ) {
            const SketchpadEntity &ownPoint = *model.get(first.getDependents().get(i));
            for ( long j = 0; j < second.getDependents().size(); j++ ) {
                const SketchpadEntity &otherPoint = *model.get(second.getDependents().get(j));
                if ( ownPoint.getKind() == K::CONSTRAINT && otherPoint.getKind() == K::CONSTRAINT &&
                    ownPoint.getConstraintType() == otherPoint.getConstraintType() &&
                    (ownPoint.getConstraintType() == T::INSTANCE_POINT ||
                        ownPoint.getConstraintType() == T::INSTANCE_POINT3) &&
                    ownPoint.getReference(2) == otherPoint.getReference(2) ) {
                    outPairs.add(ownPoint.getReference(0));
                    outPairs.add(otherPoint.getReference(0));
                }
            }
        }
        return true;
      }
      case K::FACE3:
      case K::SOLID3:
        outProblem = "faces and solids can not be merged";
        return false;
      default:
        break;
    }
    for ( int i = 0; i < first.getReferences().size(); i++ ) {
        outPairs.add(first.getReference(i));
        outPairs.add(second.getReference(i));
    }
    return true;
}

// True when it can not mean anything because it uses twice the same thing
bool
SketchpadTopologyEditor::isDegenerate(const SketchpadEntity &entity)
{
    const java::ArrayList<int> &r = entity.getReferences();
    switch ( entity.getKind() ) {
      case K::LINE:
      case K::LINE3:
        return r.get(0) == r.get(1);
      case K::ARC:
        return r.get(0) == r.get(1) || r.get(0) == r.get(2);
      case K::CONSTRAINT:
        break;
      default:
        return false;
    }
    switch ( entity.getConstraintType() ) {
      case T::EQUAL_DISTANCE:
      case T::COLLINEAR:
      case T::MIDPOINT:
      case T::POINT_ON_LINE3:
        return r.get(0) == r.get(1) || r.get(1) == r.get(2) || r.get(0) == r.get(2);
      case T::HORIZONTAL_OR_VERTICAL:
      case T::SIZE_RATIO:
      case T::FIXED_DISTANCE:
      case T::NUMBER_GAP:
      case T::FIXED_DISTANCE3:
      case T::AXIS_ALIGNED3:
        return r.get(0) == r.get(1);
      case T::PARALLEL_TO_THING:
      case T::SCALAR_DISTANCE:
      case T::DISTANCE_CHANGE:
      case T::SCALAR_DISTANCE3:
        return r.get(1) == r.get(2);
      case T::LENGTH_RATIO:
      case T::PARALLEL_OR_PERPENDICULAR:
      case T::EQUAL_LENGTH3:
      case T::PARALLEL_OR_PERPENDICULAR3:
        return r.get(0) == r.get(1) || r.get(2) == r.get(3) ||
            (r.get(0) == r.get(2) && r.get(1) == r.get(3)) || (r.get(0) == r.get(3) && r.get(1) == r.get(2));
      case T::POINT_ON_PLANE3:
        return r.get(0) == r.get(1) || r.get(0) == r.get(2) || r.get(0) == r.get(3) || r.get(1) == r.get(2) ||
            r.get(1) == r.get(3) || r.get(2) == r.get(3);
      default:
        return false;
    }
}

// After a merge: takes away what became degenerate and the constraints that
// say the same as an older one
void
SketchpadTopologyEditor::removeRepeated(SketchpadModel &model, int id)
{
    const java::ArrayList<int> dependents = model.get(id)->getDependents();
    for ( long i = 0; i < dependents.size(); i++ ) {
        const SketchpadEntity *entityRef = model.get(dependents.get(i));
        if ( entityRef == nullptr ) {
            continue;
        }
        bool removed = isDegenerate(*entityRef);
        for ( long j = 0; j < dependents.size() && !removed; j++ ) {
            const SketchpadEntity *otherRef = model.get(dependents.get(j));
            removed = otherRef != nullptr && entityRef->getKind() == K::CONSTRAINT &&
                otherRef->getKind() == K::CONSTRAINT && otherRef->getId() < entityRef->getId() &&
                otherRef->getConstraintType() == entityRef->getConstraintType() &&
                otherRef->getVariation() == entityRef->getVariation() &&
                otherRef->getReferenceOnlyMask() == entityRef->getReferenceOnlyMask() &&
                otherRef->getReferences().equals(entityRef->getReferences());
        }
        if ( removed ) {
            removeTree(model, dependents.get(i));
            if ( model.get(id) == nullptr ) {
                return;
            }
        }
    }
}

SketchpadResult
SketchpadTopologyEditor::merge(SketchpadModel &model, int a, int b)
{
    if ( model.get(a) == nullptr ) {
        return unknownEntity(a);
    }
    if ( model.get(b) == nullptr ) {
        return unknownEntity(b);
    }
    // All the groups first, so that nothing changes if a pair is not possible
    IdMap parents;
    java::ArrayList<int> pairs;
    java::ArrayList<int> members;
    pairs.add(a);
    pairs.add(b);
    for ( long i = 0; i + 1 < pairs.size(); i += 2 ) {
        const int rootA = findRoot(parents, pairs.get(i));
        const int rootB = findRoot(parents, pairs.get(i + 1));
        if ( rootA == rootB ) {
            continue;
        }
        java::String problem;
        const int first = rootA;
        const int second = rootB;
        if ( !pairForMerge(model, first, second, pairs, problem) ) {
            return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE, problem);
        }
        const bool dummyA = model.isKind(rootA, K::DUMMY);
        const bool dummyB = model.isKind(rootB, K::DUMMY);
        const bool keepA = dummyA == dummyB ? rootA < rootB : dummyB;
        parents.put(keepA ? rootB : rootA, keepA ? rootA : rootB);
        if ( !members.contains(rootA) ) {
            members.add(rootA);
        }
        if ( !members.contains(rootB) ) {
            members.add(rootB);
        }
    }
    java::ArrayList<int> survivors;
    java::ArrayList<int> completed;
    for ( long i = 0; i < members.size(); i++ ) {
        const int id = members.get(i);
        const int survivorId = findRoot(parents, id);
        if ( survivorId == id ) {
            survivors.add(id);
            continue;
        }
        const SketchpadEntity &merged = *model.get(id);
        SketchpadEntity &survivor = *model.get(survivorId);
        survivor.setFixed(survivor.isFixed() || merged.isFixed());
        survivor.setDesignated(survivor.isDesignated() || merged.isDesignated());
        if ( model.isAttacher(id) && !model.isAttacher(survivorId) ) {
            model.setAttacher(survivorId, true);
        }
        const java::ArrayList<int> dependents = merged.getDependents();
        for ( long j = 0; j < dependents.size(); j++ ) {
            const SketchpadEntity &dependent = *model.get(dependents.get(j));
            for ( int k = 0; k < dependent.getReferences().size(); k++ ) {
                if ( dependent.getReference(k) == id ) {
                    model.setReference(dependent.getId(), k, survivorId);
                }
            }
            if ( merged.getKind() == K::DUMMY && dependent.getKind() == K::CONSTRAINT ) {
                completed.add(dependent.getId());
            }
        }
    }
    for ( long i = 0; i < members.size(); i++ ) {
        if ( findRoot(parents, members.get(i)) != members.get(i) ) {
            model.remove(members.get(i));
        }
    }
    for ( long i = 0; i < survivors.size(); i++ ) {
        if ( model.get(survivors.get(i)) != nullptr ) {
            removeRepeated(model, survivors.get(i));
        }
    }
    for ( long i = 0; i < completed.size(); i++ ) {
        if ( model.get(completed.get(i)) != nullptr ) {
            completeConstraint(model, *model.get(completed.get(i)));
        }
    }
    model.touchStructure();
    return SketchpadResult::success(findRoot(parents, a));
}

SketchpadResult
SketchpadTopologyEditor::setAttacher(SketchpadModel &model, int id, bool attacher)
{
    const SketchpadEntity *entityRef = model.get(id);
    if ( entityRef == nullptr ) {
        return unknownEntity(id);
    }
    if ( entityRef->getKind() == K::DUMMY ) {
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE, "a dummy can not be an attacher");
    }
    const bool wasAttacher = model.isAttacher(id);
    model.setAttacher(id, attacher);
    if ( !isAttachable(model, id) || wasAttacher == attacher ) {
        return SketchpadResult::success(id);
    }
    const java::ArrayList<int> instances = model.getInstancesOf(entityRef->getPictureId());
    for ( long i = 0; i < instances.size(); i++ ) {
        if ( attacher ) {
            addInstancePoint(model, instances.get(i), id);
            continue;
        }
        const java::ArrayList<int> dependents = model.get(instances.get(i))->getDependents();
        for ( long j = 0; j < dependents.size(); j++ ) {
            const SketchpadEntity &constraint = *model.get(dependents.get(j));
            if ( constraint.getKind() == K::CONSTRAINT && constraint.isAutomatic() &&
                constraint.getReferences().size() == 3 && constraint.getReference(2) == id ) {
                const int pointId = constraint.getReference(0);
                removeTree(model, constraint.getId());
                if ( model.get(pointId)->getDependents().isEmpty() ) {
                    model.remove(pointId);
                }
            }
        }
    }
    return SketchpadResult::success(id);
}

SketchpadResult
SketchpadTopologyEditor::changeInstance(SketchpadModel &model, int instanceId, int masterPictureId)
{
    SketchpadEntity *instanceRef = model.get(instanceId);
    if ( instanceRef == nullptr ) {
        return unknownEntity(instanceId);
    }
    const SketchpadPicture *masterRef = model.getPicture(masterPictureId);
    if ( masterRef == nullptr ) {
        return unknownPicture(masterPictureId);
    }
    const bool flat = instanceRef->getKind() == K::INSTANCE;
    if ( (!flat && instanceRef->getKind() != K::INSTANCE3) || masterRef->isThreeDimensional() == flat ) {
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE,
            "only an instance can change its picture, by other of the same dimension");
    }
    model.defineNaturalSize(masterPictureId);
    java::ArrayList<int> attachers;
    for ( long i = 0; i < masterRef->getAttachers().size(); i++ ) {
        if ( isAttachable(model, masterRef->getAttachers().get(i)) ) {
            attachers.add(masterRef->getAttachers().get(i));
        }
    }
    // The points keep their order: the first with the first attacher...
    java::ArrayList<int> bindings;
    for ( long i = 0; i < instanceRef->getDependents().size(); i++ ) {
        const SketchpadEntity &constraint = *model.get(instanceRef->getDependents().get(i));
        if ( constraint.getKind() == K::CONSTRAINT && constraint.isAutomatic() &&
            (constraint.getConstraintType() == T::INSTANCE_POINT ||
                constraint.getConstraintType() == T::INSTANCE_POINT3) ) {
            bindings.add(constraint.getId());
        }
    }
    instanceRef->setMasterPictureId(masterPictureId);
    for ( long i = 0; i < bindings.size(); i++ ) {
        if ( i < attachers.size() ) {
            model.setReference(bindings.get(i), 2, attachers.get(i));
            continue;
        }
        const int pointId = model.get(bindings.get(i))->getReference(0);
        removeTree(model, bindings.get(i));
        if ( model.get(pointId)->getDependents().isEmpty() ) {
            model.remove(pointId);
        }
    }
    for ( long i = bindings.size(); i < attachers.size(); i++ ) {
        addInstancePoint(model, instanceId, attachers.get(i));
    }
    model.touchStructure();
    return SketchpadResult::success(instanceId);
}

// Copies the entities of a flat picture. `clones` gives the copy of each one,
// and may have already entities of the host for some of them
void
SketchpadTopologyEditor::clonePicture(SketchpadModel &model, int sourceId, int hostId,
    const SketchpadTransform2D &transform, bool keepingOrientation, IdMap &clones)
{
    const double scale = std::sqrt(transform.getScaleSquared());
    const double epsilon = 1e-9 * scale;
    // Quarter of turn, or no turn: H and E can be translated
    const bool straight = java::Math::abs(transform.getScaledSine()) < epsilon;
    const bool quarter = java::Math::abs(transform.getScaledCosine()) < epsilon;
    const java::ArrayList<int> source = model.getPicture(sourceId)->getEntities();
    // Things before the relations between them
    for ( int pass = 0; pass < 2; pass++ ) {
        for ( long i = 0; i < source.size(); i++ ) {
            const SketchpadEntity original = *model.get(source.get(i));
            const bool isRelation = original.getKind() == K::CONSTRAINT;
            if ( clones.containsKey(original.getId()) || isRelation != (pass == 1) ) {
                continue;
            }
            const int type = original.getConstraintType();
            if ( isRelation && !keepingOrientation ) {
                const bool turns = type == T::HORIZONTAL_OR_VERTICAL || type == T::ERECT;
                const bool sizes = type == T::ABSOLUTE_SIZE || type == T::NATURAL_SIZE;
                if ( (turns && !straight && !quarter) || (sizes && java::Math::abs(scale - 1.0) > 1e-9) ) {
                    continue;
                }
            }
            java::ArrayList<int> references;
            for ( long j = 0; j < original.getReferences().size(); j++ ) {
                const int *cloneRef = clones.get(original.getReferences().get(j));
                references.add(cloneRef == nullptr ? original.getReferences().get(j) : *cloneRef);
            }
            const double x = transform.transformX(original.getX(), original.getY());
            const double y = transform.transformY(original.getX(), original.getY());
            int cloneId = 0;
            switch ( original.getKind() ) {
              case K::POINT:
                cloneId = model.addPoint(hostId, x, y);
                break;
              case K::LINE:
                cloneId = model.addLine(hostId, references.get(0), references.get(1));
                break;
              case K::ARC:
                cloneId = model.addArc(hostId, references.get(0), references.get(1), references.get(2),
                    original.getSweep());
                break;
              case K::SCALAR:
                cloneId = model.addScalar(hostId, original.getValue(0) * scale);
                break;
              case K::TEXT:
                cloneId = model.addText(hostId, original.getText(), 1.0, 0.0, x, y);
                break;
              case K::DIGITS:
                cloneId = model.addDigits(hostId, references.get(0), 1.0, 0.0, x, y);
                break;
              case K::INSTANCE:
                cloneId = model.addInstance(hostId, original.getMasterPictureId(), 1.0, 0.0, x, y);
                break;
              case K::CONSTRAINT:
                cloneId = model.addConstraint(hostId, type, references, original.getVariation(),
                    original.getReferenceOnlyMask(), original.isAutomatic());
                break;
              default:
                continue;
            }
            SketchpadEntity &clone = *model.get(cloneId);
            clone.setVisibility(original.getVisibility());
            clone.setSnapshotLength(original.getSnapshotLength() * scale);
            if ( K::isFourThing(original.getKind()) ) {
                const double a = original.getValue(0);
                const double b = original.getValue(1);
                clone.setValue(0, transform.getScaledCosine() * a - transform.getScaledSine() * b);
                clone.setValue(1, transform.getScaledCosine() * b + transform.getScaledSine() * a);
            }
            if ( isRelation && !keepingOrientation && quarter &&
                (type == T::HORIZONTAL_OR_VERTICAL || type == T::ERECT) ) {
                clone.setVariation(1 - original.getVariation());
            }
            clones.put(original.getId(), cloneId);
        }
    }
}

SketchpadResult
SketchpadTopologyEditor::dismember(SketchpadModel &model, int instanceId)
{
    const SketchpadEntity *instanceRef = model.get(instanceId);
    if ( instanceRef == nullptr ) {
        return unknownEntity(instanceId);
    }
    if ( instanceRef->getKind() != K::INSTANCE || model.getPicture(instanceRef->getMasterPictureId()) == nullptr ) {
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE,
            "only a flat instance with a picture can be dismembered");
    }
    // The points of the instance take the place of the attachers
    IdMap clones;
    java::ArrayList<int> bindings;
    for ( long i = 0; i < instanceRef->getDependents().size(); i++ ) {
        const SketchpadEntity &constraint = *model.get(instanceRef->getDependents().get(i));
        if ( constraint.getKind() == K::CONSTRAINT && constraint.isAutomatic() &&
            constraint.getConstraintType() == T::INSTANCE_POINT ) {
            clones.put(constraint.getReference(2), constraint.getReference(0));
            bindings.add(constraint.getId());
        }
    }
    clonePicture(model, instanceRef->getMasterPictureId(), instanceRef->getPictureId(),
        model.getInstanceTransform(*instanceRef), false, clones);
    for ( long i = 0; i < bindings.size(); i++ ) {
        removeTree(model, bindings.get(i));
    }
    removeTree(model, instanceId);
    return SketchpadResult::success();
}

// The first two attachers go over their targets: the copy begins near its
// solution, and nothing in it ends upside down
void
SketchpadTopologyEditor::findCopyTransform(const SketchpadModel &model, const java::ArrayList<int> &attachers,
    const java::ArrayList<int> &targets, SketchpadTransform2D &transform)
{
    const SketchpadEntity *fromRefs[2];
    const SketchpadEntity *toRefs[2];
    for ( int i = 0; i < 2; i++ ) {
        fromRefs[i] = model.get(attachers.get(i));
        toRefs[i] = model.get(targets.get(i));
        if ( fromRefs[i] == nullptr || toRefs[i] == nullptr || fromRefs[i]->getKind() != K::POINT ||
            toRefs[i]->getKind() != K::POINT ) {
            return;
        }
    }
    const double dx = fromRefs[1]->getX() - fromRefs[0]->getX();
    const double dy = fromRefs[1]->getY() - fromRefs[0]->getY();
    const double tx = toRefs[1]->getX() - toRefs[0]->getX();
    const double ty = toRefs[1]->getY() - toRefs[0]->getY();
    const double square = dx * dx + dy * dy;
    if ( square < 1e-18 || tx * tx + ty * ty < 1e-18 ) {
        return;
    }
    const SketchpadTransform2D turn((dx * tx + dy * ty) / square, (dy * tx - dx * ty) / square, 0.0, 0.0);
    transform = SketchpadTransform2D(turn.getScaledCosine(), turn.getScaledSine(),
        toRefs[0]->getX() - turn.transformX(fromRefs[0]->getX(), fromRefs[0]->getY()),
        toRefs[0]->getY() - turn.transformY(fromRefs[0]->getX(), fromRefs[0]->getY()));
}

SketchpadResult
SketchpadTopologyEditor::copyDefinition(SketchpadModel &model, int definitionId, int hostId,
    const java::ArrayList<int> &targets, double x, double y, double scale, java::ArrayList<int> &outCopies)
{
    const SketchpadPicture *definitionRef = model.getPicture(definitionId);
    if ( definitionRef == nullptr ) {
        return unknownPicture(definitionId);
    }
    if ( model.getPicture(hostId) == nullptr ) {
        return unknownPicture(hostId);
    }
    if ( definitionRef->isThreeDimensional() || model.getPicture(hostId)->isThreeDimensional() || scale <= 0.0 ) {
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE,
            "both pictures must be flat and the scale positive");
    }
    const java::ArrayList<int> attachers = definitionRef->getAttachers();
    if ( targets.size() > attachers.size() ) {
        return SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT,
            java::String::format("the definition has %ld attachers", attachers.size()));
    }
    const SketchpadModel before(model);
    IdMap clones;
    const int firstNewId = model.getIdLimit();
    SketchpadTransform2D transform(scale, 0.0, x, y);
    if ( targets.size() > 1 ) {
        findCopyTransform(model, attachers, targets, transform);
    }
    clonePicture(model, definitionId, hostId, transform, true, clones);
    int lastId = 0;
    for ( long i = attachers.size() - 1; i >= 0; i-- ) {
        const int *cloneRef = clones.get(attachers.get(i));
        int id = cloneRef == nullptr ? 0 : *cloneRef;
        if ( i < targets.size() && targets.get(i) != 0 && model.get(id) != nullptr ) {
            const SketchpadResult merged = merge(model, targets.get(i), id);
            if ( !merged.isOk() ) {
                model = before;
                return merged;
            }
            id = merged.getId();
        }
        if ( i == attachers.size() - 1 ) {
            lastId = id;
        }
    }
    outCopies.clear();
    for ( int id = firstNewId; id < model.getIdLimit(); id++ ) {
        SketchpadEntity *copyRef = model.get(id);
        if ( copyRef == nullptr ) {
            continue;
        }
        outCopies.add(id);
        // A length that is kept is now that of the things of the drawing
        bool onDrawing = false;
        for ( int i = 0; i < copyRef->getReferences().size(); i++ ) {
            onDrawing = onDrawing || copyRef->getReference(i) < firstNewId;
        }
        if ( copyRef->getKind() == K::CONSTRAINT && onDrawing ) {
            copyRef->setSnapshotLength(SketchpadConstraintEvaluator::measureSnapshot(model, *copyRef));
        }
    }
    return SketchpadResult::success(model.get(lastId) == nullptr ? 0 : lastId);
}

void
SketchpadTopologyEditor::takeSnapshot(SketchpadModel &model, int pictureId)
{
    const java::ArrayList<int> ids = model.getEntities(pictureId, K::CONSTRAINT);
    for ( long i = 0; i < ids.size(); i++ ) {
        SketchpadEntity &constraint = *model.get(ids.get(i));
        if ( SketchpadConstraintEvaluator::isActive(model, constraint) ) {
            constraint.setSnapshotLength(SketchpadConstraintEvaluator::measureSnapshot(model, constraint));
        }
    }
}
