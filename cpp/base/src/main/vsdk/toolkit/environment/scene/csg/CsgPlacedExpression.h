#ifndef __CSG_PLACED_EXPRESSION__
#define __CSG_PLACED_EXPRESSION__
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
    explicit CsgPlacedExpression(const CsgExpression& child);
    AffinePlacementStatus setAffinePlacement(const Matrix4x4d& forward, const Matrix4x4d& inverse);
    bool isSameSolid(const CsgOperandView& other) const override;
    /// BORROW (return): geometry of the viewed body, or null for a nested expression; valid while
    /// the operand lives; never deleted by the caller.
    const Geometry* getGeometry() const override;
    Matrix4x4d getAffinePlacement() const override;
    AffinePlacementStatus queryAffinePlacement(Matrix4x4d& forward, Matrix4x4d& inverse) const override;
    /// BORROW (return): nested expression, or null for a leaf; valid while the operand lives; never
    /// deleted by the caller.
    const CsgExpression* getChildExpression() const override;
    bool isStructuralTraversalSafe() const override;
    bool queryModificationVersion(long long& version) const override;
};
#endif
