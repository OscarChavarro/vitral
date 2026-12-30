#ifndef __CSG_OPERAND_VIEW__
#define __CSG_OPERAND_VIEW__

#include "vsdk/toolkit/environment/geometry/element/SignedDistanceQuality.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/scene/AffinePlacementStatus.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryContainment.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.h"
class Geometry;
class GeometryBounds;
class CsgExpression;
class Ray;
class RayCrossingQuery;
class RaySolidClassification;

// A borrowed operand view; its geometry, child expression and placement live
// at least as long as the expression that references this view.
class CsgOperandView {
public:
    virtual ~CsgOperandView();
    /// BORROW (return): geometry of the viewed body, or null for a nested expression; valid while
    /// the operand lives; never deleted by the caller.
    virtual const Geometry* getGeometry() const = 0;
    virtual Matrix4x4d getAffinePlacement() const = 0;
    // Output matrices are usable only when the returned status is Valid.
    virtual AffinePlacementStatus queryAffinePlacement(Matrix4x4d& forward, Matrix4x4d& inverse) const;
    /// BORROW (return): nested expression, or null for a leaf; valid while the operand lives; never
    /// deleted by the caller.
    virtual const CsgExpression* getChildExpression() const;
    // Opt in only when child and placement fully describe this view's solid.
    virtual bool isStructuralTraversalSafe() const;
    // True only when both views denote the very same placed solid.
    virtual bool isSameSolid(const CsgOperandView& other) const;
    // World-space certified query; unknown operand implementations stay explicit.
    virtual GeometryContainment classifyPointCertified(const Vector3Dd& point, double tolerance) const;
    // Conservative parent-space bounds of a leaf's solid; Unsupported by default.
    virtual void getSolidBounds(GeometryBounds& result) const;
    // Solid segments of a leaf in this operand's parent coordinates.
    virtual RaySolidQueryStatus classifyRay(const Ray& ray, const RayCrossingQuery& query,
        RaySolidClassification& result) const;
    // Signed distance bound of the operand in its parent coordinates, see
    // `Geometry::signedDistance`; Unsupported, NaN and not convex by default.
    virtual SignedDistanceQuality getSignedDistanceQuality() const;
    virtual double signedDistance(const Vector3Dd& point) const;
    virtual bool isSignedDistanceConvex() const;
    // `Geometry::getSignedDistanceSpread` of the operand; 1 by default.
    virtual double getSignedDistanceSpread() const;
    // `Geometry::signedAdvance` in the same coordinates; NaN by default.
    virtual double signedAdvance(const Ray& ray, double t, double length) const;
    // Counter that changes whenever this view's solid or placement is edited
    // through its API; false when the view does not track its edits.
    virtual bool queryModificationVersion(long long& version) const;
};
#endif
