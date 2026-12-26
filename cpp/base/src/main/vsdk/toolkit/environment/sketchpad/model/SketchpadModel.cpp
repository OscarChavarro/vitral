#include <cmath>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadConstraintType.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadModel.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadUnits.h"

// Deepest chain of instances that is measured
static const long MAXIMUM_DEPTH = 32;

SketchpadModel::SketchpadModel() : structureRevision(0)
{
    entities.add(nullptr);
    pictures.add(nullptr);
}

SketchpadModel::SketchpadModel(const SketchpadModel &other) : structureRevision(0)
{
    copyFrom(other);
}

SketchpadModel &
SketchpadModel::operator=(const SketchpadModel &other)
{
    if ( this != &other ) {
        const long revision = structureRevision;
        clear();
        copyFrom(other);
        structureRevision = java::Math::max(revision, other.structureRevision) + 1;
    }
    return *this;
}

SketchpadModel::~SketchpadModel()
{
    clear();
}

void
SketchpadModel::copyFrom(const SketchpadModel &other)
{
    entities.clear();
    pictures.clear();
    entities.ensureCapacity(other.entities.size());
    for ( long i = 0; i < other.entities.size(); i++ ) {
        const SketchpadEntity *entityRef = other.entities.get(i);
        entities.add(entityRef == nullptr ? nullptr : new SketchpadEntity(*entityRef));
    }
    for ( long i = 0; i < other.pictures.size(); i++ ) {
        const SketchpadPicture *pictureRef = other.pictures.get(i);
        pictures.add(pictureRef == nullptr ? nullptr : new SketchpadPicture(*pictureRef));
    }
    structureRevision = other.structureRevision;
}

void
SketchpadModel::clear()
{
    for ( long i = 0; i < entities.size(); i++ ) {
        delete entities.get(i);
    }
    for ( long i = 0; i < pictures.size(); i++ ) {
        delete pictures.get(i);
    }
    entities.clear();
    pictures.clear();
    entities.add(nullptr);
    pictures.add(nullptr);
    structureRevision++;
}

int
SketchpadModel::createPicture(const java::String &name, bool threeDimensional)
{
    const int id = static_cast<int>(pictures.size());
    pictures.add(new SketchpadPicture(id, name, threeDimensional));
    return id;
}

SketchpadPicture *
SketchpadModel::getPicture(int pictureId)
{
    return pictureId <= 0 || pictureId >= pictures.size() ? nullptr : pictures.get(pictureId);
}

const SketchpadPicture *
SketchpadModel::getPicture(int pictureId) const
{
    return pictureId <= 0 || pictureId >= pictures.size() ? nullptr : pictures.get(pictureId);
}

java::ArrayList<int>
SketchpadModel::getPictureIds() const
{
    java::ArrayList<int> ids;
    for ( long i = 0; i < pictures.size(); i++ ) {
        if ( pictures.get(i) != nullptr ) {
            ids.add(static_cast<int>(i));
        }
    }
    return ids;
}

int
SketchpadModel::findPicture(const java::String &name) const
{
    for ( long i = 0; i < pictures.size(); i++ ) {
        if ( pictures.get(i) != nullptr && pictures.get(i)->getName().equals(name) ) {
            return static_cast<int>(i);
        }
    }
    return SketchpadEntity::NO_ID;
}

void
SketchpadModel::removePicture(int pictureId)
{
    const SketchpadPicture *pictureRef = getPicture(pictureId);
    if ( pictureRef == nullptr ) {
        return;
    }
    // References inside the picture first; those from other pictures are the
    // T constraints of its instances, which cannot be satisfied any more
    const java::ArrayList<int> own = pictureRef->getEntities();
    for ( long i = own.size() - 1; i >= 0; i-- ) {
        const SketchpadEntity *entityRef = get(own.get(i));
        while ( entityRef->getDependents().size() > 0 ) {
            const int dependentId = entityRef->getDependents().get(entityRef->getDependents().size() - 1);
            java::ArrayList<int> pending;
            pending.add(dependentId);
            while ( pending.size() > 0 ) {
                const SketchpadEntity *topRef = get(pending.get(pending.size() - 1));
                if ( topRef != nullptr && topRef->getDependents().size() > 0 ) {
                    pending.add(topRef->getDependents().get(0));
                    continue;
                }
                if ( topRef != nullptr ) {
                    remove(topRef->getId());
                }
                pending.remove(pending.size() - 1);
            }
        }
    }
    const java::ArrayList<int> rest = pictureRef->getEntities();
    for ( long i = 0; i < rest.size(); i++ ) {
        remove(rest.get(i));
    }
    delete pictures.get(pictureId);
    pictures.set(pictureId, nullptr);
    structureRevision++;
}

SketchpadEntity *
SketchpadModel::get(int id)
{
    return id <= 0 || id >= entities.size() ? nullptr : entities.get(id);
}

const SketchpadEntity *
SketchpadModel::get(int id) const
{
    return id <= 0 || id >= entities.size() ? nullptr : entities.get(id);
}

bool
SketchpadModel::isKind(int id, SketchpadEntityKind::Value kind) const
{
    const SketchpadEntity *entityRef = get(id);
    return entityRef != nullptr && entityRef->getKind() == kind;
}

int
SketchpadModel::getIdLimit() const
{
    return static_cast<int>(entities.size());
}

java::ArrayList<int>
SketchpadModel::getEntities(int pictureId, SketchpadEntityKind::Value kind) const
{
    java::ArrayList<int> ids;
    const SketchpadPicture *pictureRef = getPicture(pictureId);
    if ( pictureRef != nullptr ) {
        const java::ArrayList<int> &own = pictureRef->getEntities();
        for ( long i = 0; i < own.size(); i++ ) {
            if ( isKind(own.get(i), kind) ) {
                ids.add(own.get(i));
            }
        }
    }
    return ids;
}

java::ArrayList<int>
SketchpadModel::getInstancesOf(int pictureId) const
{
    java::ArrayList<int> ids;
    for ( long i = 0; i < entities.size(); i++ ) {
        const SketchpadEntity *entityRef = entities.get(i);
        if ( entityRef != nullptr && entityRef->getMasterPictureId() == pictureId &&
            (entityRef->getKind() == SketchpadEntityKind::INSTANCE ||
                entityRef->getKind() == SketchpadEntityKind::INSTANCE3) ) {
            ids.add(static_cast<int>(i));
        }
    }
    return ids;
}

SketchpadEntity *
SketchpadModel::insert(SketchpadEntityKind::Value kind, int pictureId)
{
    const int id = static_cast<int>(entities.size());
    /// ARENA: owned by `entities`.
    SketchpadEntity *entityRef = new SketchpadEntity(id, kind, pictureId);
    entities.add(entityRef);
    pictures.get(pictureId)->getEntities().add(id);
    structureRevision++;
    return entityRef;
}

void
SketchpadModel::attach(SketchpadEntity &entity, int referencedId)
{
    entity.getReferences().add(referencedId);
    entities.get(referencedId)->getDependents().add(entity.getId());
}

void
SketchpadModel::detach(const SketchpadEntity &entity, int referencedId)
{
    java::ArrayList<int> &dependents = entities.get(referencedId)->getDependents();
    const long index = dependents.indexOf(entity.getId());
    if ( index >= 0 ) {
        dependents.remove(index);
    }
}

int
SketchpadModel::addPoint(int pictureId, double x, double y)
{
    SketchpadEntity *entityRef = insert(SketchpadEntityKind::POINT, pictureId);
    entityRef->setPosition(x, y);
    return entityRef->getId();
}

int
SketchpadModel::addDummy(int pictureId, double x, double y)
{
    SketchpadEntity *entityRef = insert(SketchpadEntityKind::DUMMY, pictureId);
    entityRef->setPosition(x, y);
    return entityRef->getId();
}

int
SketchpadModel::addLine(int pictureId, int startId, int endId)
{
    SketchpadEntity *entityRef = insert(SketchpadEntityKind::LINE, pictureId);
    attach(*entityRef, startId);
    attach(*entityRef, endId);
    return entityRef->getId();
}

int
SketchpadModel::addArc(int pictureId, int centerId, int startId, int endId, double sweep)
{
    SketchpadEntity *entityRef = insert(SketchpadEntityKind::ARC, pictureId);
    attach(*entityRef, centerId);
    attach(*entityRef, startId);
    attach(*entityRef, endId);
    entityRef->setSweep(sweep);
    updateArc(*entityRef);
    return entityRef->getId();
}

int
SketchpadModel::addScalar(int pictureId, double value)
{
    SketchpadEntity *entityRef = insert(SketchpadEntityKind::SCALAR, pictureId);
    entityRef->setValue(0, value);
    return entityRef->getId();
}

int
SketchpadModel::addText(int pictureId, const java::String &text, double size, double angle, double x, double y)
{
    SketchpadEntity *entityRef = insert(SketchpadEntityKind::TEXT, pictureId);
    entityRef->setText(text);
    entityRef->setSizeAndAngle(size, angle);
    entityRef->setPosition(x, y);
    return entityRef->getId();
}

int
SketchpadModel::addDigits(int pictureId, int scalarId, double size, double angle, double x, double y)
{
    SketchpadEntity *entityRef = insert(SketchpadEntityKind::DIGITS, pictureId);
    attach(*entityRef, scalarId);
    entityRef->setSizeAndAngle(size, angle);
    entityRef->setPosition(x, y);
    return entityRef->getId();
}

int
SketchpadModel::addInstance(int pictureId, int masterPictureId, double size, double angle, double x, double y)
{
    defineNaturalSize(masterPictureId);
    SketchpadEntity *entityRef = insert(SketchpadEntityKind::INSTANCE, pictureId);
    entityRef->setMasterPictureId(masterPictureId);
    entityRef->setSizeAndAngle(size, angle);
    entityRef->setPosition(x, y);
    return entityRef->getId();
}

int
SketchpadModel::addConstraint(int pictureId, int type, const java::ArrayList<int> &references, int variation,
    int referenceOnlyMask, bool automatic)
{
    SketchpadEntity *entityRef = insert(SketchpadEntityKind::CONSTRAINT, pictureId);
    for ( long i = 0; i < references.size(); i++ ) {
        attach(*entityRef, references.get(i));
    }
    entityRef->setConstraintType(type);
    entityRef->setVariation(variation);
    entityRef->setReferenceOnlyMask(referenceOnlyMask);
    entityRef->setAutomatic(automatic);
    return entityRef->getId();
}

int
SketchpadModel::addPoint3(int pictureId, double x, double y, double z)
{
    SketchpadEntity *entityRef = insert(SketchpadEntityKind::POINT3, pictureId);
    entityRef->setPosition3(x, y, z);
    return entityRef->getId();
}

int
SketchpadModel::addLine3(int pictureId, int startId, int endId)
{
    SketchpadEntity *entityRef = insert(SketchpadEntityKind::LINE3, pictureId);
    attach(*entityRef, startId);
    attach(*entityRef, endId);
    return entityRef->getId();
}

int
SketchpadModel::addFace3(int pictureId, const java::ArrayList<int> &points)
{
    SketchpadEntity *entityRef = insert(SketchpadEntityKind::FACE3, pictureId);
    for ( long i = 0; i < points.size(); i++ ) {
        attach(*entityRef, points.get(i));
    }
    return entityRef->getId();
}

int
SketchpadModel::addSolid3(int pictureId, const java::ArrayList<int> &faces)
{
    SketchpadEntity *entityRef = insert(SketchpadEntityKind::SOLID3, pictureId);
    for ( long i = 0; i < faces.size(); i++ ) {
        attach(*entityRef, faces.get(i));
    }
    return entityRef->getId();
}

int
SketchpadModel::addInstance3(int pictureId, int masterPictureId, const double *valuesRef)
{
    SketchpadEntity *entityRef = insert(SketchpadEntityKind::INSTANCE3, pictureId);
    entityRef->setMasterPictureId(masterPictureId);
    for ( int i = 0; i < entityRef->getValueCount(); i++ ) {
        entityRef->setValue(i, valuesRef[i]);
    }
    return entityRef->getId();
}

bool
SketchpadModel::restorePicture(const SketchpadPicture &picture)
{
    const int id = picture.getId();
    if ( id <= 0 || getPicture(id) != nullptr ) {
        return false;
    }
    while ( pictures.size() <= id ) {
        pictures.add(nullptr);
    }
    pictures.set(id, new SketchpadPicture(picture));
    structureRevision++;
    return true;
}

void
SketchpadModel::reserveIds(int limit)
{
    while ( entities.size() < limit ) {
        entities.add(nullptr);
    }
}

bool
SketchpadModel::restoreEntity(const SketchpadEntity &entity)
{
    const int id = entity.getId();
    if ( id <= 0 || get(id) != nullptr || getPicture(entity.getPictureId()) == nullptr ) {
        return false;
    }
    while ( entities.size() <= id ) {
        entities.add(nullptr);
    }
    SketchpadEntity *copyRef = new SketchpadEntity(entity);
    entities.set(id, copyRef);
    structureRevision++;
    return true;
}

bool
SketchpadModel::attachReferences()
{
    // First what is written in the file, in its order; then what is missing
    for ( long i = 0; i < entities.size(); i++ ) {
        const SketchpadEntity *entityRef = entities.get(i);
        if ( entityRef == nullptr ) {
            continue;
        }
        for ( long j = 0; j < entityRef->getReferences().size(); j++ ) {
            SketchpadEntity *referencedRef = get(entityRef->getReferences().get(j));
            if ( referencedRef == nullptr ) {
                return false;
            }
            long present = 0;
            for ( long k = 0; k < referencedRef->getDependents().size(); k++ ) {
                present += referencedRef->getDependents().get(k) == entityRef->getId() ? 1 : 0;
            }
            long needed = 0;
            for ( long k = 0; k <= j; k++ ) {
                needed += entityRef->getReferences().get(k) == referencedRef->getId() ? 1 : 0;
            }
            if ( present < needed ) {
                referencedRef->getDependents().add(entityRef->getId());
            }
        }
    }
    return validate().isEmpty();
}

void
SketchpadModel::remove(int id)
{
    SketchpadEntity *entityRef = get(id);
    if ( entityRef == nullptr ) {
        return;
    }
    for ( long i = 0; i < entityRef->getReferences().size(); i++ ) {
        detach(*entityRef, entityRef->getReferences().get(i));
    }
    SketchpadPicture *pictureRef = getPicture(entityRef->getPictureId());
    pictureRef->getEntities().remove(pictureRef->getEntities().indexOf(id));
    const long attacherIndex = pictureRef->getAttachers().indexOf(id);
    if ( attacherIndex >= 0 ) {
        pictureRef->getAttachers().remove(attacherIndex);
    }
    delete entityRef;
    entities.set(id, nullptr);
    structureRevision++;
}

void
SketchpadModel::setReference(int id, int index, int referencedId)
{
    SketchpadEntity *entityRef = get(id);
    detach(*entityRef, entityRef->getReference(index));
    entityRef->getReferences().set(index, referencedId);
    get(referencedId)->getDependents().add(id);
    structureRevision++;
}

void
SketchpadModel::setFixed(int id, bool fixed)
{
    SketchpadEntity *entityRef = get(id);
    if ( entityRef != nullptr && entityRef->isFixed() != fixed ) {
        entityRef->setFixed(fixed);
        structureRevision++;
    }
}

void
SketchpadModel::setAttacher(int id, bool attacher)
{
    const SketchpadEntity *entityRef = get(id);
    if ( entityRef == nullptr ) {
        return;
    }
    java::ArrayList<int> &attachers = getPicture(entityRef->getPictureId())->getAttachers();
    const long index = attachers.indexOf(id);
    if ( index >= 0 ) {
        attachers.remove(index);
    }
    if ( attacher ) {
        attachers.add(id);
    }
    structureRevision++;
}

bool
SketchpadModel::isAttacher(int id) const
{
    const SketchpadEntity *entityRef = get(id);
    return entityRef != nullptr && getPicture(entityRef->getPictureId())->getAttachers().contains(id);
}

SketchpadTransform2D
SketchpadModel::getInstanceTransform(const SketchpadEntity &instance) const
{
    const SketchpadPicture *masterRef = getPicture(instance.getMasterPictureId());
    const double naturalSize = masterRef == nullptr || masterRef->getNaturalSize() <= 0.0 ? 1.0 :
        masterRef->getNaturalSize();
    return SketchpadTransform2D(instance.getValue(0) / naturalSize, instance.getValue(1) / naturalSize,
        instance.getX(), instance.getY());
}

void
SketchpadModel::defineNaturalSize(int pictureId)
{
    SketchpadPicture *pictureRef = getPicture(pictureId);
    if ( pictureRef == nullptr || pictureRef->getNaturalSize() > 0.0 ) {
        return;
    }
    double minX;
    double minY;
    double maxX;
    double maxY;
    double size = 0.0;
    if ( getBounds(pictureId, minX, minY, maxX, maxY) ) {
        size = java::Math::max(java::Math::max(java::Math::abs(minX), java::Math::abs(maxX)),
            java::Math::max(java::Math::abs(minY), java::Math::abs(maxY)));
    }
    if ( size > 0.0 ) {
        pictureRef->setNaturalSize(size);
    }
}

static void
includePoint(const SketchpadTransform2D &transform, double x, double y, double (&bounds)[4])
{
    const double tx = transform.transformX(x, y);
    const double ty = transform.transformY(x, y);
    bounds[0] = java::Math::min(bounds[0], tx);
    bounds[1] = java::Math::min(bounds[1], ty);
    bounds[2] = java::Math::max(bounds[2], tx);
    bounds[3] = java::Math::max(bounds[3], ty);
}

void
SketchpadModel::extendBounds(int pictureId, const SketchpadTransform2D &transform, java::ArrayList<int> &path,
    double (&bounds)[4]) const
{
    const SketchpadPicture *pictureRef = getPicture(pictureId);
    if ( pictureRef == nullptr || path.contains(pictureId) || path.size() >= MAXIMUM_DEPTH ) {
        return;
    }
    path.add(pictureId);
    const java::ArrayList<int> &own = pictureRef->getEntities();
    for ( long i = 0; i < own.size(); i++ ) {
        const SketchpadEntity &entity = *entities.get(own.get(i));
        switch ( entity.getKind() ) {
          case SketchpadEntityKind::POINT:
            includePoint(transform, entity.getX(), entity.getY(), bounds);
            break;
          case SketchpadEntityKind::ARC: {
            const SketchpadEntity &center = *get(entity.getReference(0));
            const SketchpadEntity &start = *get(entity.getReference(1));
            const double angle = std::atan2(start.getY() - center.getY(), start.getX() - center.getX());
            const int steps = 32;
            for ( int j = 0; j <= steps; j++ ) {
                const double a = angle + entity.getSweep() * j / steps;
                includePoint(transform, center.getX() + entity.getRadius() * std::cos(a),
                    center.getY() + entity.getRadius() * std::sin(a), bounds);
            }
            break;
          }
          case SketchpadEntityKind::TEXT:
          case SketchpadEntityKind::DIGITS: {
            const int length = entity.getKind() == SketchpadEntityKind::TEXT ? entity.getText().length() :
                SketchpadUnits::DIGITS_LENGTH;
            const double half = entity.getSize() *
                java::Math::max(1.0, length * SketchpadUnits::CHARACTER_ADVANCE) * 0.5;
            includePoint(transform, entity.getX() - half, entity.getY() - half, bounds);
            includePoint(transform, entity.getX() + half, entity.getY() + half, bounds);
            break;
          }
          case SketchpadEntityKind::INSTANCE:
            extendBounds(entity.getMasterPictureId(), transform.compose(getInstanceTransform(entity)), path,
                bounds);
            break;
          default:
            break;
        }
    }
    path.remove(path.size() - 1);
}

bool
SketchpadModel::getBounds(int pictureId, double &outMinX, double &outMinY, double &outMaxX, double &outMaxY) const
{
    double bounds[4] = {1e300, 1e300, -1e300, -1e300};
    java::ArrayList<int> path;
    extendBounds(pictureId, SketchpadTransform2D(), path, bounds);
    outMinX = bounds[0];
    outMinY = bounds[1];
    outMaxX = bounds[2];
    outMaxY = bounds[3];
    return bounds[0] <= bounds[2];
}

bool
SketchpadModel::isArcConstrained(const SketchpadEntity &arc) const
{
    const int centerId = arc.getReference(0);
    const int startId = arc.getReference(1);
    const int endId = arc.getReference(2);
    if ( startId == endId ) {
        return true;
    }
    const java::ArrayList<int> &dependents = get(startId)->getDependents();
    for ( long i = 0; i < dependents.size(); i++ ) {
        const SketchpadEntity &entity = *get(dependents.get(i));
        if ( entity.getKind() == SketchpadEntityKind::CONSTRAINT &&
            entity.getConstraintType() == SketchpadConstraintType::EQUAL_DISTANCE &&
            entity.getReference(0) == centerId &&
            (entity.getReference(1) == endId || entity.getReference(2) == endId) ) {
            return true;
        }
    }
    return false;
}

void
SketchpadModel::updateArc(SketchpadEntity &arc)
{
    if ( arc.getRadius() > 0.0 && !isArcConstrained(arc) ) {
        return;
    }
    const SketchpadEntity &center = *get(arc.getReference(0));
    const SketchpadEntity &start = *get(arc.getReference(1));
    const SketchpadEntity &end = *get(arc.getReference(2));
    const double sx = start.getX() - center.getX();
    const double sy = start.getY() - center.getY();
    const double turn = 2.0 * java::Math::PI;
    arc.setRadius(std::sqrt(sx * sx + sy * sy));
    if ( arc.getReference(1) == arc.getReference(2) ) {
        arc.setSweep(arc.getSweep() < 0.0 ? -turn : turn);
        return;
    }
    // Of the angles that end at the same point, the nearest to the present
    // one, so that an arc can be opened over half a turn continuously
    const double angle = std::atan2(end.getY() - center.getY(), end.getX() - center.getX()) - std::atan2(sy, sx);
    const double sweep = angle + turn * std::floor((arc.getSweep() - angle) / turn + 0.5);
    arc.setSweep(java::Math::max(-turn, java::Math::min(turn, sweep)));
}

void
SketchpadModel::updateArcs(int pictureId)
{
    const SketchpadPicture *pictureRef = getPicture(pictureId);
    if ( pictureRef == nullptr ) {
        return;
    }
    for ( long i = 0; i < pictureRef->getEntities().size(); i++ ) {
        SketchpadEntity *entityRef = get(pictureRef->getEntities().get(i));
        if ( entityRef->getKind() == SketchpadEntityKind::ARC ) {
            updateArc(*entityRef);
        }
    }
}

java::String
SketchpadModel::validate() const
{
    for ( long i = 0; i < entities.size(); i++ ) {
        const SketchpadEntity *entityRef = entities.get(i);
        if ( entityRef == nullptr ) {
            continue;
        }
        const java::String name = java::String("entity ") + java::String::valueOf(entityRef->getId());
        const SketchpadPicture *pictureRef = getPicture(entityRef->getPictureId());
        if ( pictureRef == nullptr || !pictureRef->getEntities().contains(entityRef->getId()) ) {
            return name + " is not in its picture";
        }
        for ( long j = 0; j < entityRef->getReferences().size(); j++ ) {
            const SketchpadEntity *referencedRef = get(entityRef->getReferences().get(j));
            if ( referencedRef == nullptr ) {
                return name + " references an entity that does not exist";
            }
            if ( !referencedRef->getDependents().contains(entityRef->getId()) ) {
                return name + " is not a dependent of its reference";
            }
        }
        for ( long j = 0; j < entityRef->getDependents().size(); j++ ) {
            const SketchpadEntity *dependentRef = get(entityRef->getDependents().get(j));
            if ( dependentRef == nullptr || !dependentRef->getReferences().contains(entityRef->getId()) ) {
                return name + " has a dependent that does not reference it";
            }
        }
    }
    for ( long i = 0; i < pictures.size(); i++ ) {
        const SketchpadPicture *pictureRef = pictures.get(i);
        for ( long j = 0; pictureRef != nullptr && j < pictureRef->getAttachers().size(); j++ ) {
            const SketchpadEntity *entityRef = get(pictureRef->getAttachers().get(j));
            if ( entityRef == nullptr || entityRef->getPictureId() != pictureRef->getId() ) {
                return java::String("picture ") + java::String::valueOf(pictureRef->getId()) +
                    " has an attacher that is not in it";
            }
        }
    }
    return java::String();
}
