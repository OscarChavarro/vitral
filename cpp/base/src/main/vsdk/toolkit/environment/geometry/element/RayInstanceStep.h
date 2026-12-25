#ifndef __RAY_INSTANCE_STEP__
#define __RAY_INSTANCE_STEP__

#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
class Entity;

// Identity is borrowed; transforms are owned snapshots from child to parent and back.
class RayInstanceStep {
private:
    const Entity* instance;
    Matrix4x4d childToParent;
    Matrix4x4d parentToChild;

public:
    RayInstanceStep();
    RayInstanceStep(const Entity* instance, const Matrix4x4d& childToParent,
        const Matrix4x4d& parentToChild);

    const Entity *getInstance() const { return instance; }
    const Matrix4x4d &getChildToParent() const { return childToParent; }
    const Matrix4x4d &getParentToChild() const { return parentToChild; }
};
#endif
