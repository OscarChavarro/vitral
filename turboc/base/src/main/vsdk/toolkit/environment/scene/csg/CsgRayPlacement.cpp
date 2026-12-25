#include "vsdk/toolkit/environment/scene/csg/CsgRayPlacement.h"
CsgRayPlacement::CsgRayPlacement() : operandRef(NULL), childToParent(), parentToChild() {}
CsgRayPlacement::CsgRayPlacement(const CsgOperandView* valueRef, const Matrix4x4d& forward,
    const Matrix4x4d& inverse) : operandRef(valueRef), childToParent(forward), parentToChild(inverse) {}
