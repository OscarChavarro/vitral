// Created on: 1993-03-10
// Created by: JCV

#ifndef __DIFFERENTIABLE_SURFACE__
#define __DIFFERENTIABLE_SURFACE__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numerics/ContinuityOrder.h"

/**
 * Describes the common behavior of surfaces in 3D space.
 * The key characteristic of these surfaces is that they are parameterized.
 * DifferentiableSurface demonstrates:
 * - how to work with the parametric equation of a surface
 *   to compute the point of parameters (u, v), and, at this point, the 1st, 2nd ... Nth
 *   derivative;
 * - how to find global information about a surface in
 *   each parametric direction (for example, level of continuity, whether the surface is closed,
 *   its periodicity, the bounds of the parameters and so on);
 * - how the parameters change when geometric transformations are applied to the surface,
 *   or the orientation is modified.
 *
 * Note that all surfaces must have a geometric continuity, and any surface is at least "C0".
 * Generally, continuity is checked at construction time or when the curve is edited.
 * Where this is not the case, the documentation makes this explicit.
 *
 * Warning
 * The classes of surfaces do not prevent the construction of
 * surfaces with null areas, or surfaces which self-intersect.
 */
class DifferentiableSurface {
public:
    virtual ~DifferentiableSurface() {}

    /** Result of D1 evaluation: point and partial first derivatives. */
    class ValuesUpToFirstDerivative {
    private:
        Vector3Dd point;
        Vector3Dd firstDerivativeU;
        Vector3Dd firstDerivativeV;

    public:
        ValuesUpToFirstDerivative() {}

        ValuesUpToFirstDerivative(
            const Vector3Dd& point, const Vector3Dd& firstDerivativeU, const Vector3Dd& firstDerivativeV)
            : point(point), firstDerivativeU(firstDerivativeU), firstDerivativeV(firstDerivativeV)
        {}

        const Vector3Dd& getPoint() const { return point; }

        void setPoint(const Vector3Dd& value) { point = value; }

        Vector3Dd& changePoint() { return point; }

        const Vector3Dd& getFirstDerivativeU() const { return firstDerivativeU; }

        void setFirstDerivativeU(const Vector3Dd& value) { firstDerivativeU = value; }

        Vector3Dd& changeFirstDerivativeU() { return firstDerivativeU; }

        const Vector3Dd& getFirstDerivativeV() const { return firstDerivativeV; }

        void setFirstDerivativeV(const Vector3Dd& value) { firstDerivativeV = value; }

        Vector3Dd& changeFirstDerivativeV() { return firstDerivativeV; }
    };

    /** Result of D2 evaluation: point and partial derivatives up to 2nd order. */
    class ValuesUpToSecondDerivative {
    private:
        Vector3Dd point;
        Vector3Dd firstDerivativeU;
        Vector3Dd firstDerivativeV;
        Vector3Dd secondDerivativeU;
        Vector3Dd secondDerivativeV;
        Vector3Dd mixedDerivativeUV;

    public:
        ValuesUpToSecondDerivative() {}

        ValuesUpToSecondDerivative(const Vector3Dd& point, const Vector3Dd& firstDerivativeU,
            const Vector3Dd& firstDerivativeV, const Vector3Dd& secondDerivativeU, const Vector3Dd& secondDerivativeV,
            const Vector3Dd& mixedDerivativeUV)
            : point(point),
              firstDerivativeU(firstDerivativeU),
              firstDerivativeV(firstDerivativeV),
              secondDerivativeU(secondDerivativeU),
              secondDerivativeV(secondDerivativeV),
              mixedDerivativeUV(mixedDerivativeUV)
        {}

        const Vector3Dd& getPoint() const { return point; }

        void setPoint(const Vector3Dd& value) { point = value; }

        Vector3Dd& changePoint() { return point; }

        const Vector3Dd& getFirstDerivativeU() const { return firstDerivativeU; }

        void setFirstDerivativeU(const Vector3Dd& value) { firstDerivativeU = value; }

        Vector3Dd& changeFirstDerivativeU() { return firstDerivativeU; }

        const Vector3Dd& getFirstDerivativeV() const { return firstDerivativeV; }

        void setFirstDerivativeV(const Vector3Dd& value) { firstDerivativeV = value; }

        Vector3Dd& changeFirstDerivativeV() { return firstDerivativeV; }

        const Vector3Dd& getSecondDerivativeU() const { return secondDerivativeU; }

        void setSecondDerivativeU(const Vector3Dd& value) { secondDerivativeU = value; }

        Vector3Dd& changeSecondDerivativeU() { return secondDerivativeU; }

        const Vector3Dd& getSecondDerivativeV() const { return secondDerivativeV; }

        void setSecondDerivativeV(const Vector3Dd& value) { secondDerivativeV = value; }

        Vector3Dd& changeSecondDerivativeV() { return secondDerivativeV; }

        const Vector3Dd& getMixedDerivativeUV() const { return mixedDerivativeUV; }

        void setMixedDerivativeUV(const Vector3Dd& value) { mixedDerivativeUV = value; }

        Vector3Dd& changeMixedDerivativeUV() { return mixedDerivativeUV; }
    };

    /** Result of D3 evaluation: point and partial derivatives up to 3rd order. */
    class ValuesUpToThirdDerivative {
    private:
        Vector3Dd point;
        Vector3Dd firstDerivativeU;
        Vector3Dd firstDerivativeV;
        Vector3Dd secondDerivativeU;
        Vector3Dd secondDerivativeV;
        Vector3Dd mixedDerivativeUV;
        Vector3Dd thirdDerivativeU;
        Vector3Dd thirdDerivativeV;
        Vector3Dd mixedDerivativeUUV;
        Vector3Dd mixedDerivativeUVV;

    public:
        ValuesUpToThirdDerivative() {}

        ValuesUpToThirdDerivative(const Vector3Dd& point, const Vector3Dd& firstDerivativeU,
            const Vector3Dd& firstDerivativeV, const Vector3Dd& secondDerivativeU, const Vector3Dd& secondDerivativeV,
            const Vector3Dd& mixedDerivativeUV, const Vector3Dd& thirdDerivativeU, const Vector3Dd& thirdDerivativeV,
            const Vector3Dd& thirdDerivativeUUV, const Vector3Dd& thirdDerivativeUVV)
            : point(point),
              firstDerivativeU(firstDerivativeU),
              firstDerivativeV(firstDerivativeV),
              secondDerivativeU(secondDerivativeU),
              secondDerivativeV(secondDerivativeV),
              mixedDerivativeUV(mixedDerivativeUV),
              thirdDerivativeU(thirdDerivativeU),
              thirdDerivativeV(thirdDerivativeV),
              mixedDerivativeUUV(thirdDerivativeUUV),
              mixedDerivativeUVV(thirdDerivativeUVV)
        {}

        const Vector3Dd& getPoint() const { return point; }

        void setPoint(const Vector3Dd& value) { point = value; }

        Vector3Dd& changePoint() { return point; }

        const Vector3Dd& getFirstDerivativeU() const { return firstDerivativeU; }

        void setFirstDerivativeU(const Vector3Dd& value) { firstDerivativeU = value; }

        Vector3Dd& changeFirstDerivativeU() { return firstDerivativeU; }

        const Vector3Dd& getFirstDerivativeV() const { return firstDerivativeV; }

        void setFirstDerivativeV(const Vector3Dd& value) { firstDerivativeV = value; }

        Vector3Dd& changeFirstDerivativeV() { return firstDerivativeV; }

        const Vector3Dd& getSecondDerivativeU() const { return secondDerivativeU; }

        void setSecondDerivativeU(const Vector3Dd& value) { secondDerivativeU = value; }

        Vector3Dd& changeSecondDerivativeU() { return secondDerivativeU; }

        const Vector3Dd& getSecondDerivativeV() const { return secondDerivativeV; }

        void setSecondDerivativeV(const Vector3Dd& value) { secondDerivativeV = value; }

        Vector3Dd& changeSecondDerivativeV() { return secondDerivativeV; }

        const Vector3Dd& getMixedDerivativeUV() const { return mixedDerivativeUV; }

        void setMixedDerivativeUV(const Vector3Dd& value) { mixedDerivativeUV = value; }

        Vector3Dd& changeMixedDerivativeUV() { return mixedDerivativeUV; }

        const Vector3Dd& getThirdDerivativeU() const { return thirdDerivativeU; }

        void setThirdDerivativeU(const Vector3Dd& value) { thirdDerivativeU = value; }

        Vector3Dd& changeThirdDerivativeU() { return thirdDerivativeU; }

        const Vector3Dd& getThirdDerivativeV() const { return thirdDerivativeV; }

        void setThirdDerivativeV(const Vector3Dd& value) { thirdDerivativeV = value; }

        Vector3Dd& changeThirdDerivativeV() { return thirdDerivativeV; }

        const Vector3Dd& getMixedDerivativeUUV() const { return mixedDerivativeUUV; }

        void setMixedDerivativeUUV(const Vector3Dd& value) { mixedDerivativeUUV = value; }

        Vector3Dd& changeMixedDerivativeUUV() { return mixedDerivativeUUV; }

        const Vector3Dd& getMixedDerivativeUVV() const { return mixedDerivativeUVV; }

        void setMixedDerivativeUVV(const Vector3Dd& value) { mixedDerivativeUVV = value; }

        Vector3Dd& changeMixedDerivativeUVV() { return mixedDerivativeUVV; }
    };

    /**
     * Reverses the U direction of parametrization of <me>.
     * The bounds of the surface are not modified.
     */
    virtual void reverseU() = 0;

    /**
     * Returns the parameter on the Ureversed surface for
     * the point of parameter U on <me>.
     * @code
     *   me->getUReversed()->getValue(me->getUReversedParameter(U),V)
     * @endcode
     * is the same point as
     * @code
     *   me->getValue(U,V)
     * @endcode
     */
    virtual double getUReversedParameter(const double uParameter) const = 0;

    /**
     * Reverses the V direction of parametrization of <me>.
     * The bounds of the surface are not modified.
     */
    virtual void reverseV() = 0;

    /**
     * Returns the parameter on the Vreversed surface for
     * the point of parameter V on <me>.
     * @code
     *   me->getVReversed()->getValue(U,me->getVReversedParameter(V))
     * @endcode
     * is the same point as
     * @code
     *   me->getValue(U,V)
     * @endcode
     */
    virtual double getVReversedParameter(const double vParameter) const = 0;

    /**
     * Returns the parametric bounds U1, U2, V1 and V2 of this surface.
     * If the surface is infinite, this function can return a very
     * large value, not the greatest double.
     */
    virtual void computeBounds(
        double& uFirstParameter, double& uLastParameter, double& vFirstParameter, double& vLastParameter) const = 0;

    /**
     * Checks whether this surface is closed in the u parametric direction.
     * Returns true if, in the u parametric direction:
     * taking uFirst and uLast as the parametric bounds in
     * the u parametric direction, for each parameter v,
     * the distance between the points P(uFirst, v) and
     * P(uLast, v) is less than or equal to NurbsTolerances::RESOLUTION.
     */
    virtual BOOLEAN isUClosed() const = 0;

    /**
     * Checks whether this surface is closed in the u parametric direction.
     * Returns true if, in the v parametric direction:
     * taking vFirst and vLast as the parametric bounds in the v parametric direction,
     * for each parameter u, the distance between the points
     * P(u, vFirst) and P(u, vLast) is less than or equal to NurbsTolerances::RESOLUTION.
     */
    virtual BOOLEAN isVClosed() const = 0;

    /**
     * Checks if this surface is periodic in the u parametric direction.
     * Returns true if:
     * - this surface is closed in the u parametric direction, and
     * - there is a constant T such that the distance
     *   between the points P (u, v) and P (u + T, v)
     *   (or the points P (u, v) and P (u, v + T)) is less than or equal to
     *   NurbsTolerances::RESOLUTION.
     *
     * Note: T is the parametric period in the u parametric direction.
     */
    virtual BOOLEAN isUPeriodic() const = 0;

    /**
     * Returns the period of this surface in the u parametric direction.
     * Raises if the surface is not uperiodic.
     */
    virtual double getUPeriod() const;

    /**
     * Checks if this surface is periodic in the v parametric direction.
     * Returns true if:
     * - this surface is closed in the v parametric direction, and
     * - there is a constant T such that the distance
     *   between the points P (u, v) and P (u + T, v)
     *   (or the points P (u, v) and P (u, v + T)) is less than or equal to
     *   NurbsTolerances::RESOLUTION.
     *
     * Note: T is the parametric period in the v parametric direction.
     */
    virtual BOOLEAN isVPeriodic() const = 0;

    /**
     * Returns the period of this surface in the v parametric direction.
     * raises if the surface is not vperiodic.
     */
    virtual double getVPeriod() const;

    /**
     * Returns the Global Continuity of the surface in direction U and V :
     * - C0: only geometric continuity,
     * - C1: continuity of the first derivative all along the surface,
     * - C2: continuity of the second derivative all along the surface,
     * - C3: continuity of the third derivative all along the surface,
     * - G1: tangency continuity all along the surface,
     * - G2: curvature continuity all along the surface,
     * - CN: the order of continuity is infinite.
     *
     * Example:
     * If the surface is C1 in the V parametric direction and C2
     * in the U parametric direction Shape = C1.
     */
    virtual ContinuityOrder getContinuity() const = 0;

    /**
     * Returns the order of continuity of the surface in the U parametric direction.
     * Raised if N < 0.
     */
    virtual BOOLEAN hasUContinuityOrder(const int order) const = 0;

    /**
     * Returns the order of continuity of the surface in the V parametric direction.
     * Raised if N < 0.
     */
    virtual BOOLEAN hasVContinuityOrder(const int order) const = 0;

    /**
     * Computes the point of parameter (U, V) on the surface.
     * Raises an exception on failure.
     */
    virtual Vector3Dd evaluatePoint(const double uParameter, const double vParameter) const = 0;

    /**
     * Computes the point and first partial derivatives at (U, V).
     * Raises an exception if the surface continuity is not C1.
     */
    virtual ValuesUpToFirstDerivative evaluateUpToFirstDerivative(
        const double uParameter, const double vParameter) const = 0;

    /**
     * Computes the point and partial derivatives up to 2nd order at (U, V).
     * Raises an exception if the surface continuity is not C2.
     */
    virtual ValuesUpToSecondDerivative evaluateUpToSecondDerivative(
        const double uParameter, const double vParameter) const = 0;

    /**
     * Computes the point and partial derivatives up to 3rd order at (U, V).
     * Raises an exception if the surface continuity is not C3.
     */
    virtual ValuesUpToThirdDerivative evaluateUpToThirdDerivative(
        const double uParameter, const double vParameter) const = 0;

    /**
     * Computes the derivative of order Nu in U and Nv in V at the point (U, V).
     * Raises an exception on failure.
     */
    virtual Vector3Dd evaluateDerivative(const double uParameter, const double vParameter, const int uDerivativeOrder,
        const int vDerivativeOrder) const = 0;

    /** Computes the point of parameter (U, V). */
    inline void computePoint(const double uParameter, const double vParameter, Vector3Dd& point) const
    {
        point = evaluatePoint(uParameter, vParameter);
    }

    /** Computes the point and first partial derivatives. */
    inline void computeUpToFirstDerivative(const double uParameter, const double vParameter, Vector3Dd& point,
        Vector3Dd& firstDerivativeU, Vector3Dd& firstDerivativeV) const
    {
        const ValuesUpToFirstDerivative result = evaluateUpToFirstDerivative(uParameter, vParameter);
        point = result.getPoint();
        firstDerivativeU = result.getFirstDerivativeU();
        firstDerivativeV = result.getFirstDerivativeV();
    }

    /** Computes the point and partial derivatives up to 2nd order. */
    inline void computeUpToSecondDerivative(const double uParameter, const double vParameter, Vector3Dd& point,
        Vector3Dd& firstDerivativeU, Vector3Dd& firstDerivativeV, Vector3Dd& secondDerivativeU,
        Vector3Dd& secondDerivativeV, Vector3Dd& mixedDerivativeUV) const
    {
        const ValuesUpToSecondDerivative result = evaluateUpToSecondDerivative(uParameter, vParameter);
        point = result.getPoint();
        firstDerivativeU = result.getFirstDerivativeU();
        firstDerivativeV = result.getFirstDerivativeV();
        secondDerivativeU = result.getSecondDerivativeU();
        secondDerivativeV = result.getSecondDerivativeV();
        mixedDerivativeUV = result.getMixedDerivativeUV();
    }

    /** Computes the point and partial derivatives up to 3rd order. */
    inline void computeUpToThirdDerivative(const double uParameter, const double vParameter, Vector3Dd& point,
        Vector3Dd& firstDerivativeU, Vector3Dd& firstDerivativeV, Vector3Dd& secondDerivativeU,
        Vector3Dd& secondDerivativeV, Vector3Dd& mixedDerivativeUV, Vector3Dd& thirdDerivativeU,
        Vector3Dd& thirdDerivativeV, Vector3Dd& thirdDerivativeUUV, Vector3Dd& thirdDerivativeUVV) const
    {
        const ValuesUpToThirdDerivative result = evaluateUpToThirdDerivative(uParameter, vParameter);
        point = result.getPoint();
        firstDerivativeU = result.getFirstDerivativeU();
        firstDerivativeV = result.getFirstDerivativeV();
        secondDerivativeU = result.getSecondDerivativeU();
        secondDerivativeV = result.getSecondDerivativeV();
        mixedDerivativeUV = result.getMixedDerivativeUV();
        thirdDerivativeU = result.getThirdDerivativeU();
        thirdDerivativeV = result.getThirdDerivativeV();
        thirdDerivativeUUV = result.getMixedDerivativeUUV();
        thirdDerivativeUVV = result.getMixedDerivativeUVV();
    }

    /** Computes the derivative of order Nu in U and Nv in V. */
    inline Vector3Dd computeDerivative(
        const double uParameter, const double vParameter, const int uDerivativeOrder, const int vDerivativeOrder) const
    {
        return evaluateDerivative(uParameter, vParameter, uDerivativeOrder, vDerivativeOrder);
    }

    /** Computes the point of parameter (U, V) on the surface. */
    Vector3Dd getValue(const double uParameter, const double vParameter) const
    {
        return evaluatePoint(uParameter, vParameter);
    }
};

#endif
