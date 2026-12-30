#ifndef __CSG_PLACED_EXPRESSION__
#define __CSG_PLACED_EXPRESSION__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Class.h"
#include "vsdk/toolkit/environment/scene/AffinePlacement.h"
#include "vsdk/toolkit/environment/scene/csg/CsgOperandView.h"
class CsgExpression;
// Borrowed child expression and an independently editable child-to-parent placement.
class CsgPlacedExpression : public CsgOperandView {
private:
    /// BORROW: expression of the caller; must outlive this one; never deleted here.
    const CsgExpression& child;
    AffinePlacement placement;
    long long modificationVersion;
public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;
    explicit CsgPlacedExpression(const CsgExpression& child);
    AffinePlacementStatus::Value setAffinePlacement(const Matrix4x4d& forward, const Matrix4x4d& inverse);
    virtual BOOLEAN isSameSolid(const CsgOperandView& other) const;
    /// BORROW (return): geometry of the viewed body, or null for a nested expression; valid while
    /// the operand lives; never deleted by the caller.
    virtual const Geometry* getGeometry() const;
    virtual Matrix4x4d getAffinePlacement() const;
    virtual AffinePlacementStatus::Value queryAffinePlacement(Matrix4x4d& forward, Matrix4x4d& inverse) const;
    /// BORROW (return): nested expression, or null for a leaf; valid while the operand lives; never
    /// deleted by the caller.
    virtual const CsgExpression* getChildExpression() const;
    virtual BOOLEAN isStructuralTraversalSafe() const;
    virtual BOOLEAN queryModificationVersion(long long& version) const;
};
#endif
