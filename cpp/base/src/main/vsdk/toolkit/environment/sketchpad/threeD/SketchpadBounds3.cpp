#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadTransform3D.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadModel.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadBounds3.h"

// Deepest chain of instances that is measured
static const long MAXIMUM_DEPTH = 32;

SketchpadBounds3::SketchpadBounds3(const SketchpadModel &model, int pictureId) : empty(true)
{
    java::ArrayList<int> path;
    addPicture(model, pictureId, SketchpadTransform3D(), path);
}

void
SketchpadBounds3::include(const Vector3Dd &point)
{
    if ( empty ) {
        minimum = point;
        maximum = point;
        empty = false;
        return;
    }
    minimum = Vector3Dd(java::Math::min(minimum.x(), point.x()), java::Math::min(minimum.y(), point.y()),
        java::Math::min(minimum.z(), point.z()));
    maximum = Vector3Dd(java::Math::max(maximum.x(), point.x()), java::Math::max(maximum.y(), point.y()),
        java::Math::max(maximum.z(), point.z()));
}

void
SketchpadBounds3::addPicture(const SketchpadModel &model, int pictureId, const SketchpadTransform3D &transform,
    java::ArrayList<int> &path)
{
    const SketchpadPicture *pictureRef = model.getPicture(pictureId);
    if ( pictureRef == nullptr || path.contains(pictureId) || path.size() >= MAXIMUM_DEPTH ) {
        return;
    }
    path.add(pictureId);
    for ( long i = 0; i < pictureRef->getEntities().size(); i++ ) {
        const SketchpadEntity &entity = *model.get(pictureRef->getEntities().get(i));
        if ( entity.getKind() == SketchpadEntityKind::POINT3 ) {
            include(transform.transform(entity.getValue(0), entity.getValue(1), entity.getValue(2)));
        }
        else if ( entity.getKind() == SketchpadEntityKind::INSTANCE3 ) {
            addPicture(model, entity.getMasterPictureId(), transform.compose(SketchpadTransform3D(entity)), path);
        }
    }
    path.remove(path.size() - 1);
}
