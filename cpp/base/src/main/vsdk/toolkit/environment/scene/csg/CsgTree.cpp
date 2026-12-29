#include <typeinfo>
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"
#include "vsdk/toolkit/environment/scene/csg/CsgExpressionEquivalence.h"

CsgTree::CsgTree(CsgOperation value) : operation(value), operands(4), structureVersion(0) {}
CsgTree::~CsgTree() {}
CsgOperation CsgTree::getOperation() const { return operation; }
long int CsgTree::getOperandCount() const { return operands.size(); }
const CsgOperandView* CsgTree::getOperand(long int index) const
{ return index < 0 || index >= operands.size() ? nullptr : operands.get(index); }
bool CsgTree::canAttach(const CsgOperandView& operand) const
{
    /// BORROW: result of `CsgOperandView::getChildExpression`; valid in this function; never
    /// deleted here.
    const CsgExpression* childRef = operand.getChildExpression();
    if (!childRef) return true;
    java::ArrayList<const CsgExpression*> pending;
    java::ArrayList<const CsgExpression*> visited;
    if (!pending.add(childRef)) return false;
    for (long int i = 0; i < pending.size(); ++i) {
        /// BORROW: element of `pending`; valid in this function; never deleted here.
        const CsgExpression* currentRef = pending.get(i);
        if (currentRef == static_cast<const CsgExpression*>(this)) return false;
        bool known = false;
        for (long int j = 0; j < visited.size(); ++j) {
            if (visited.get(j) == currentRef) { known = true; break; }
        }
        if (known) continue;
        if (!visited.add(currentRef)) return false;
        for (long int j = 0; j < currentRef->getOperandCount(); ++j) {
            /// BORROW: result of `CsgExpression::getOperand`; valid in this function; never deleted
            /// here.
            const CsgOperandView* nestedRef = currentRef->getOperand(j);
            if (nestedRef && nestedRef->getChildExpression() && !pending.add(nestedRef->getChildExpression()))
                return false;
        }
    }
    return true;
}
bool CsgTree::addOperand(const CsgOperandView& operand)
{
    if (!canAttach(operand) || !operands.add(&operand)) return false;
    ++structureVersion;
    return true;
}
void CsgTree::setOperation(CsgOperation value)
{
    operation = value;
    ++structureVersion;
}
bool CsgTree::queryStructureVersion(long long& version) const { version=structureVersion; return true; }
bool CsgTree::queryModificationVersion(long long& version) const { version=structureVersion; return true; }
const Geometry* CsgTree::getGeometry() const { return nullptr; }
Matrix4x4d CsgTree::getAffinePlacement() const { return Matrix4x4d::identityMatrix(); }
AffinePlacementStatus CsgTree::queryAffinePlacement(Matrix4x4d& forward, Matrix4x4d& inverse) const
{ forward = Matrix4x4d::identityMatrix(); inverse = forward; return AffinePlacementStatus::Valid; }
const CsgExpression* CsgTree::getChildExpression() const { return this; }

bool CsgTree::isSameSolid(const CsgOperandView& other) const
{ return CsgExpressionEquivalence::same(*this,other); }

bool CsgTree::isStructuralTraversalSafe() const { return typeid(*this)==typeid(CsgTree); }

SignedDistanceQuality CsgTree::getSignedDistanceQuality() const
{
    for (long int i = 0; i < operands.size(); ++i) {
        if (operands.get(i)->getSignedDistanceQuality() == SignedDistanceQuality::Unsupported)
            return SignedDistanceQuality::Unsupported;
    }
    return operands.size() > 0 ? SignedDistanceQuality::Bound : SignedDistanceQuality::Unsupported;
}

// [HART1996a], equations 16 (union), 17 (complement) and 18 (intersection); a
// difference is the intersection with the complements of the other operands
double CsgTree::signedDistance(const Vector3Dd& point) const
{
    if (operands.size() == 0) return java::Double::NaN;
    double result = operands.get(0)->signedDistance(point);
    for (long int i = 1; i < operands.size(); ++i) {
        const double other = operands.get(i)->signedDistance(point);
        if (operation == CsgOperation::UNION) result = java::Math::min(result, other);
        else result = java::Math::max(result, operation == CsgOperation::DIFFERENCE ? -other : other);
    }
    return result;
}

double CsgTree::signedAdvance(const Ray& ray, double t, double length) const
{
    if (operands.size() == 0) return java::Double::NaN;
    double result = operands.get(0)->signedAdvance(ray, t, length);
    for (long int i = 1; i < operands.size(); ++i) {
        const double other = operands.get(i)->signedAdvance(ray, t, length);
        if (operation == CsgOperation::UNION) result = java::Math::min(result, other);
        else result = java::Math::max(result, operation == CsgOperation::DIFFERENCE ? -other : other);
    }
    return result;
}

double CsgTree::getSignedDistanceSpread() const
{
    double spread = 1;
    for (long int i = 0; i < operands.size(); ++i)
        spread = java::Math::max(spread, operands.get(i)->getSignedDistanceSpread());
    return spread;
}

// The maximum of convex functions is convex; the minimum and the complement are not
bool CsgTree::isSignedDistanceConvex() const
{
    if (operands.size() == 0 || (operands.size() > 1 && operation != CsgOperation::INTERSECTION)) return false;
    for (long int i = 0; i < operands.size(); ++i) {
        if (!operands.get(i)->isSignedDistanceConvex()) return false;
    }
    return true;
}
