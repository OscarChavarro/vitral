#ifndef __CSG_BODY_OPERAND__
#define __CSG_BODY_OPERAND__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Class.h"

#include "vsdk/toolkit/environment/scene/csg/CsgOperandView.h"
class SceneSolid;

// Borrowed scene body (any SceneSolid); retains its existing geometry and affine placement.
class CsgBodyOperand : public CsgOperandView {
private:
    /// BORROW: body of the CSG tree; must outlive this operand; never deleted here.
    const SceneSolid& body;
public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;
    explicit CsgBodyOperand(const SceneSolid& body);
    virtual GeometryContainment::Value classifyPointCertified(const Vector3Dd& point, double tolerance) const;
    virtual void getSolidBounds(GeometryBounds& result) const;
    virtual RaySolidQueryStatus::Value classifyRay(const Ray& ray, const RayCrossingQuery& query,
        RaySolidClassification& result) const;
    virtual BOOLEAN isSameSolid(const CsgOperandView& other) const;
    // A body whose geometry is a CSG expression is traversed structurally only
    // when the body denotes exactly that placed geometry.
    virtual BOOLEAN isStructuralTraversalSafe() const;
    virtual BOOLEAN queryModificationVersion(long long& version) const;
    /// BORROW (return): this object; never deleted by the caller.
    virtual const CsgBodyOperand* getBodyOperand() const;
    /// BORROW (return): geometry of the viewed body, or null for a nested expression; valid while
    /// the operand lives; never deleted by the caller.
    virtual const Geometry* getGeometry() const;
    virtual Matrix4x4d getAffinePlacement() const;
    virtual AffinePlacementStatus::Value queryAffinePlacement(Matrix4x4d& forward, Matrix4x4d& inverse) const;
};
#endif
