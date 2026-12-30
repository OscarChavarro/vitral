#ifndef __CSG_RAY_PLACEMENT__
#define __CSG_RAY_PLACEMENT__
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
class CsgOperandView;
// Borrowed identity and owned child-to-parent and inverse snapshots.
class CsgRayPlacement {
private:
    /// BORROW: operand of the classified CSG expression, which must outlive this placement; never
    /// deleted here.
    const CsgOperandView* operandRef;
    Matrix4x4d childToParent;
    Matrix4x4d parentToChild;

public:
    // Only used by ArrayList
    CsgRayPlacement();
    /// BORROW: `operandRef`: kept in attribute `operandRef` (see its owner); never deleted here.
    CsgRayPlacement(const CsgOperandView* operandRef, const Matrix4x4d& forward, const Matrix4x4d& inverse);

    /// BORROW (return): attribute `operandRef`; never deleted by the caller.
    const CsgOperandView *getOperand() const { return operandRef; }
    const Matrix4x4d &getChildToParent() const { return childToParent; }
    const Matrix4x4d &getParentToChild() const { return parentToChild; }
};
#endif
