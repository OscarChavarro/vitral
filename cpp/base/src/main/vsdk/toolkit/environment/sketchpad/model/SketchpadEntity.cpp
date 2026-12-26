#include <cmath>

#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/model/SketchpadEntity.h"

SketchpadEntity::SketchpadEntity()
    : SketchpadEntity(NO_ID, SketchpadEntityKind::NONE, NO_ID)
{
}

SketchpadEntity::SketchpadEntity(int inId, SketchpadEntityKind::Value inKind, int inPictureId)
    : id(inId), kind(inKind), pictureId(inPictureId), references(3L), dependents(4L),
      visibility(SketchpadVisibility::VISIBLE), fixed(false), designated(false), automatic(false),
      external(false), masterPictureId(NO_ID), sweep(0.0), radius(0.0), constraintType(0), variation(0),
      referenceOnlyMask(0), snapshotLength(0.0)
{
    for ( int i = 0; i < MAXIMUM_VALUES; i++ ) {
        values[i] = 0.0;
    }
}

int
SketchpadEntity::getReference(int index) const
{
    return references.get(index);
}

void
SketchpadEntity::setPosition(double x, double y)
{
    const int first = SketchpadEntityKind::isFourThing(kind) ? 2 : 0;
    values[first] = x;
    values[first + 1] = y;
}

void
SketchpadEntity::setPosition3(double x, double y, double z)
{
    values[0] = x;
    values[1] = y;
    values[2] = z;
}

double
SketchpadEntity::getSize() const
{
    return std::sqrt(values[0] * values[0] + values[1] * values[1]);
}

double
SketchpadEntity::getAngle() const
{
    return std::atan2(values[1], values[0]);
}

void
SketchpadEntity::setSizeAndAngle(double size, double angle)
{
    values[0] = size * std::cos(angle);
    values[1] = size * std::sin(angle);
}
