#ifndef __CSG_RAY_PLACEMENT__
#define __CSG_RAY_PLACEMENT__
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
class CsgOperandView;
// Borrowed identity and owned child-to-parent and inverse snapshots.
class CsgRayPlacement {
private:
    const CsgOperandView* operand;
    Matrix4x4d childToParent;
    Matrix4x4d parentToChild;

public:
    // Only used by ArrayList
    CsgRayPlacement();
    CsgRayPlacement(const CsgOperandView* operand, const Matrix4x4d& forward, const Matrix4x4d& inverse);

    const CsgOperandView *getOperand() const { return operand; }
    const Matrix4x4d &getChildToParent() const { return childToParent; }
    const Matrix4x4d &getParentToChild() const { return parentToChild; }
};
#endif
