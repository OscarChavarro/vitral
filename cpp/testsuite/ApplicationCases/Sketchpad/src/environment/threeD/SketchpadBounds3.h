#ifndef __SKETCHPAD_BOUNDS_3__
#define __SKETCHPAD_BOUNDS_3__

#include "java/util/ArrayList.h"

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

class SketchpadModel;
class SketchpadTransform3D;

/**
Box of a picture in space, with its instances.
*/
class SketchpadBounds3 {
  private:
    Vector3Dd minimum;
    Vector3Dd maximum;
    bool empty;

    void include(const Vector3Dd &point);
    void addPicture(const SketchpadModel &model, int pictureId, const SketchpadTransform3D &transform,
        java::ArrayList<int> &path);

  public:
    SketchpadBounds3() : empty(true) {}
    SketchpadBounds3(const SketchpadModel &model, int pictureId);

    bool isEmpty() const { return empty; }
    const Vector3Dd &getMinimum() const { return minimum; }
    const Vector3Dd &getMaximum() const { return maximum; }
};

#endif
