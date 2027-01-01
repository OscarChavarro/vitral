// Created on: 1993-03-10
// Created by: JCV

#ifndef __DIFFERENTIABLE_CURVE__
#define __DIFFERENTIABLE_CURVE__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numerics/ContinuityOrder.h"

/**
 * The abstract class DifferentiableCurve describes the
 * common behavior of curves in 3D space that can be derived.
 * The main characteristic of these curves is that they
 * are parameterized. The DifferentiableCurve class shows:
 * - how to work with the parametric equation of a curve
 * in order to calculate the point of parameter u,
 * together with the vector tangent and the derivative
 * vectors of order 2, 3,..., N at this point;
 * - how to obtain general information about the curve
 * (for example, level of continuity, closed
 * characteristics, periodicity, bounds of the parameter field);
 * - how the parameter changes when a geometric
 * transformation is applied to the curve or when the
 * orientation of the curve is inverted.
 * All curves must have a geometric continuity: a curve is
 * at least "C0". Generally, this property is checked at
 * the time of construction or when the curve is edited.
 * Where this is not the case, the documentation states so explicitly.
 * Warning
 * The classes of curves do not prevent the
 * construction of curves with null length or curves which
 * self-intersect.
 */
class DifferentiableCurve {
public:
    virtual ~DifferentiableCurve() {}

    /** Result of D1 evaluation: point and first derivative. */
    class ValuesUpToFirstDerivative {
    private:
        Vector3Dd point;
        Vector3Dd firstDerivative;

    public:
        ValuesUpToFirstDerivative() {}

        ValuesUpToFirstDerivative(const Vector3Dd& point, const Vector3Dd& firstDerivative)
            : point(point), firstDerivative(firstDerivative)
        {}

        const Vector3Dd& getPoint() const { return point; }

        void setPoint(const Vector3Dd& value) { point = value; }

        Vector3Dd& changePoint() { return point; }

        const Vector3Dd& getFirstDerivative() const { return firstDerivative; }

        void setFirstDerivative(const Vector3Dd& value) { firstDerivative = value; }

        Vector3Dd& changeFirstDerivative() { return firstDerivative; }
    };

    /** Result of D2 evaluation: point and first two derivatives. */
    class ValuesUpToSecondDerivative {
    private:
        Vector3Dd point;
        Vector3Dd firstDerivative;
        Vector3Dd secondDerivative;

    public:
        ValuesUpToSecondDerivative() {}

        ValuesUpToSecondDerivative(
            const Vector3Dd& point, const Vector3Dd& firstDerivative, const Vector3Dd& secondDerivative)
            : point(point), firstDerivative(firstDerivative), secondDerivative(secondDerivative)
        {}

        const Vector3Dd& getPoint() const { return point; }

        void setPoint(const Vector3Dd& value) { point = value; }

        Vector3Dd& changePoint() { return point; }

        const Vector3Dd& getFirstDerivative() const { return firstDerivative; }

        void setFirstDerivative(const Vector3Dd& value) { firstDerivative = value; }

        Vector3Dd& changeFirstDerivative() { return firstDerivative; }

        const Vector3Dd& getSecondDerivative() const { return secondDerivative; }

        void setSecondDerivative(const Vector3Dd& value) { secondDerivative = value; }

        Vector3Dd& changeSecondDerivative() { return secondDerivative; }
    };

    /** Result of D3 evaluation: point and first three derivatives. */
    class ValuesUpToThirdDerivative {
    private:
        Vector3Dd point;
        Vector3Dd firstDerivative;
        Vector3Dd secondDerivative;
        Vector3Dd thirdDerivative;

    public:
        ValuesUpToThirdDerivative() {}

        ValuesUpToThirdDerivative(const Vector3Dd& point, const Vector3Dd& firstDerivative,
            const Vector3Dd& secondDerivative, const Vector3Dd& thirdDerivative)
            : point(point),
              firstDerivative(firstDerivative),
              secondDerivative(secondDerivative),
              thirdDerivative(thirdDerivative)
        {}

        const Vector3Dd& getPoint() const { return point; }

        void setPoint(const Vector3Dd& value) { point = value; }

        Vector3Dd& changePoint() { return point; }

        const Vector3Dd& getFirstDerivative() const { return firstDerivative; }

        void setFirstDerivative(const Vector3Dd& value) { firstDerivative = value; }

        Vector3Dd& changeFirstDerivative() { return firstDerivative; }

        const Vector3Dd& getSecondDerivative() const { return secondDerivative; }

        void setSecondDerivative(const Vector3Dd& value) { secondDerivative = value; }

        Vector3Dd& changeSecondDerivative() { return secondDerivative; }

        const Vector3Dd& getThirdDerivative() const { return thirdDerivative; }

        void setThirdDerivative(const Vector3Dd& value) { thirdDerivative = value; }

        Vector3Dd& changeThirdDerivative() { return thirdDerivative; }
    };

    /**
     * Changes the direction of parametrization of <me>.
     * The "getFirstParameter" and the "getLastParameter" are not changed
     * but the orientation of the curve is modified. If the curve
     * is bounded the StartPoint of the initial curve becomes the
     * getEndPoint of the reversed curve and the getEndPoint of the initial
     * curve becomes the StartPoint of the reversed curve.
     */
    virtual void reverse() = 0;

    /**
     * Returns the parameter on the reversed curve for
     * the point of parameter U on <me>.
     *
     * me->reversed()->getValue(me->getReversedParameter(U))
     *
     * is the same point as
     *
     * me->getValue(U)
     */
    virtual double getReversedParameter(const double parameter) const = 0;

    /**
     * Returns the value of the first parameter.
     * Warnings :
     * It can be RealFirst
     * if the curve is infinite
     */
    virtual double getFirstParameter() const = 0;

    /**
     * Returns the value of the last parameter.
     * Warnings :
     * It can be RealLast
     * if the curve is infinite
     */
    virtual double getLastParameter() const = 0;

    /**
     * Returns true if the curve is closed.
     * Some curves such as circle are always closed, others such as line
     * are never closed (by definition).
     * Some Curves such as getOffsetCurve can be closed or not. These curves
     * are considered as closed if the distance between the first point
     * and the last point of the curve is lower or equal to the Resolution
     * from the linear algebra package which is a fixed criterion independent of the
     * application.
     */
    virtual BOOLEAN isClosed() const = 0;

    /**
     * Is the parametrization of the curve periodic ?
     * It is possible only if the curve is closed and if the
     * following relation is satisfied :
     * for each parametric value U the distance between the point
     * P(u) and the point P (u + T) is lower or equal to Resolution
     * from the linear algebra package, T is the period and must be a constant.
     * There are three possibilities :
     * . the curve is never periodic by definition (SegmentLine)
     * . the curve is always periodic by definition (Circle)
     * . the curve can be defined as periodic (BSpline). In this case
     * a function setPeriodic allows you to give the shape of the
     * curve. The general rule for this case is : if a curve can be
     * periodic or not the default periodicity set is non periodic
     * and you have to turn (explicitly) the curve into a periodic
     * curve if you want the curve to be periodic.
     */
    virtual BOOLEAN isPeriodic() const = 0;

    /**
     * Returns the period of this curve.
     * Exceptions NoSuchElementException if this curve is not periodic.
     */
    virtual double getPeriod() const;

    /**
     * It is the global continuity of the curve
     * C0 : only geometric continuity,
     * C1 : continuity of the first derivative all along the Curve,
     * C2 : continuity of the second derivative all along the Curve,
     * C3 : continuity of the third derivative all along the Curve,
     * G1 : tangency continuity all along the Curve,
     * G2 : curvature continuity all along the Curve,
     * CN : the order of continuity is infinite.
     */
    virtual ContinuityOrder getContinuity() const = 0;

    /**
     * Returns true if the degree of continuity of this curve is at least N.
     * Exceptions - IllegalArgumentException if N is less than 0.
     */
    virtual BOOLEAN hasContinuityOrder(const int order) const = 0;

    /**
     * Computes the point of parameter U.
     * Raises an exception on failure (e.g. getOffsetCurve at singular point).
     */
    virtual Vector3Dd evaluatePoint(const double parameter) const = 0;

    /**
     * Computes the point and first derivative at parameter U.
     * Raises an exception if the curve continuity is not C1.
     */
    virtual ValuesUpToFirstDerivative evaluateUpToFirstDerivative(const double parameter) const = 0;

    /**
     * Computes the point and first two derivatives at parameter U.
     * Raises an exception if the curve continuity is not C2.
     */
    virtual ValuesUpToSecondDerivative evaluateUpToSecondDerivative(const double parameter) const = 0;

    /**
     * Computes the point and first three derivatives at parameter U.
     * Raises an exception if the curve continuity is not C3.
     */
    virtual ValuesUpToThirdDerivative evaluateUpToThirdDerivative(const double parameter) const = 0;

    /**
     * Computes the Nth derivative at parameter U.
     * Raises an exception if the curve continuity is not CN, or N < 1.
     */
    virtual Vector3Dd evaluateDerivative(const double parameter, const int derivativeOrder) const = 0;

    /** Returns in P the point of parameter U. */
    inline void computePoint(const double parameter, Vector3Dd& point) const { point = evaluatePoint(parameter); }

    /** Returns the point P of parameter U and the first derivative V1. */
    inline void computeUpToFirstDerivative(const double parameter, Vector3Dd& point, Vector3Dd& firstDerivative) const
    {
        const ValuesUpToFirstDerivative result = evaluateUpToFirstDerivative(parameter);
        point = result.getPoint();
        firstDerivative = result.getFirstDerivative();
    }

    /** Returns the point P of parameter U, the first and second derivatives V1 and V2. */
    inline void computeUpToSecondDerivative(
        const double parameter, Vector3Dd& point, Vector3Dd& firstDerivative, Vector3Dd& secondDerivative) const
    {
        const ValuesUpToSecondDerivative result = evaluateUpToSecondDerivative(parameter);
        point = result.getPoint();
        firstDerivative = result.getFirstDerivative();
        secondDerivative = result.getSecondDerivative();
    }

    /** Returns the point P of parameter U, the first, the second and the third derivative. */
    inline void computeUpToThirdDerivative(const double parameter, Vector3Dd& point, Vector3Dd& firstDerivative,
        Vector3Dd& secondDerivative, Vector3Dd& thirdDerivative) const
    {
        const ValuesUpToThirdDerivative result = evaluateUpToThirdDerivative(parameter);
        point = result.getPoint();
        firstDerivative = result.getFirstDerivative();
        secondDerivative = result.getSecondDerivative();
        thirdDerivative = result.getThirdDerivative();
    }

    /** The returned vector gives the value of the derivative for the order of derivation N. */
    inline Vector3Dd computeDerivative(const double parameter, const int derivativeOrder) const
    {
        return evaluateDerivative(parameter, derivativeOrder);
    }

    /** Computes the point of parameter U on <me>. */
    Vector3Dd getValue(const double parameter) const { return evaluatePoint(parameter); }
};

#endif
