package vsdk.toolkit.environment.geometry.curve.nurbs;

import java.util.NoSuchElementException;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.numerics.ContinuityOrder;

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
public abstract class DifferentiableCurve
{
    /** Result of D1 evaluation: point and first derivative. */
    public static class ValuesUpToFirstDerivative
    {
        private Vector3Dd point = new Vector3Dd();
        private Vector3Dd firstDerivative = new Vector3Dd();

        public ValuesUpToFirstDerivative()
        {
        }

        public ValuesUpToFirstDerivative(Vector3Dd point, Vector3Dd firstDerivative)
        {
            this.point = point;
            this.firstDerivative = firstDerivative;
        }

        public Vector3Dd getPoint()
        {
            return point;
        }

        public void setPoint(Vector3Dd value)
        {
            point = value;
        }

        public Vector3Dd getFirstDerivative()
        {
            return firstDerivative;
        }

        public void setFirstDerivative(Vector3Dd value)
        {
            firstDerivative = value;
        }
    }

    /** Result of D2 evaluation: point and first two derivatives. */
    public static class ValuesUpToSecondDerivative
    {
        private Vector3Dd point = new Vector3Dd();
        private Vector3Dd firstDerivative = new Vector3Dd();
        private Vector3Dd secondDerivative = new Vector3Dd();

        public ValuesUpToSecondDerivative()
        {
        }

        public ValuesUpToSecondDerivative(Vector3Dd point, Vector3Dd firstDerivative, Vector3Dd secondDerivative)
        {
            this.point = point;
            this.firstDerivative = firstDerivative;
            this.secondDerivative = secondDerivative;
        }

        public Vector3Dd getPoint()
        {
            return point;
        }

        public void setPoint(Vector3Dd value)
        {
            point = value;
        }

        public Vector3Dd getFirstDerivative()
        {
            return firstDerivative;
        }

        public void setFirstDerivative(Vector3Dd value)
        {
            firstDerivative = value;
        }

        public Vector3Dd getSecondDerivative()
        {
            return secondDerivative;
        }

        public void setSecondDerivative(Vector3Dd value)
        {
            secondDerivative = value;
        }
    }

    /** Result of D3 evaluation: point and first three derivatives. */
    public static class ValuesUpToThirdDerivative
    {
        private Vector3Dd point = new Vector3Dd();
        private Vector3Dd firstDerivative = new Vector3Dd();
        private Vector3Dd secondDerivative = new Vector3Dd();
        private Vector3Dd thirdDerivative = new Vector3Dd();

        public ValuesUpToThirdDerivative()
        {
        }

        public ValuesUpToThirdDerivative(Vector3Dd point, Vector3Dd firstDerivative, Vector3Dd secondDerivative,
            Vector3Dd thirdDerivative)
        {
            this.point = point;
            this.firstDerivative = firstDerivative;
            this.secondDerivative = secondDerivative;
            this.thirdDerivative = thirdDerivative;
        }

        public Vector3Dd getPoint()
        {
            return point;
        }

        public void setPoint(Vector3Dd value)
        {
            point = value;
        }

        public Vector3Dd getFirstDerivative()
        {
            return firstDerivative;
        }

        public void setFirstDerivative(Vector3Dd value)
        {
            firstDerivative = value;
        }

        public Vector3Dd getSecondDerivative()
        {
            return secondDerivative;
        }

        public void setSecondDerivative(Vector3Dd value)
        {
            secondDerivative = value;
        }

        public Vector3Dd getThirdDerivative()
        {
            return thirdDerivative;
        }

        public void setThirdDerivative(Vector3Dd value)
        {
            thirdDerivative = value;
        }
    }

    /**
     * Changes the direction of parametrization of <me>.
     * The "getFirstParameter" and the "getLastParameter" are not changed
     * but the orientation of the curve is modified. If the curve
     * is bounded the StartPoint of the initial curve becomes the
     * getEndPoint of the reversed curve and the getEndPoint of the initial
     * curve becomes the StartPoint of the reversed curve.
     */
    public abstract void reverse();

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
    public abstract double getReversedParameter(double parameter);

    /**
     * Returns the value of the first parameter.
     * Warnings :
     * It can be RealFirst
     * if the curve is infinite
     */
    public abstract double getFirstParameter();

    /**
     * Returns the value of the last parameter.
     * Warnings :
     * It can be RealLast
     * if the curve is infinite
     */
    public abstract double getLastParameter();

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
    public abstract boolean isClosed();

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
    public abstract boolean isPeriodic();

    /**
     * Returns the period of this curve.
     * Exceptions NoSuchElementException if this curve is not periodic.
     */
    public double getPeriod()
    {
        if (!isPeriodic()) {
            throw new NoSuchElementException("DifferentiableCurve::getPeriod");
        }

        return (getLastParameter() - getFirstParameter());
    }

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
    public abstract ContinuityOrder getContinuity();

    /**
     * Returns true if the degree of continuity of this curve is at least N.
     * Exceptions - IllegalArgumentException if N is less than 0.
     */
    public abstract boolean hasContinuityOrder(int order);

    /**
     * Computes the point of parameter U.
     * Raises an exception on failure (e.g. getOffsetCurve at singular point).
     */
    public abstract Vector3Dd evaluatePoint(double parameter);

    /**
     * Computes the point and first derivative at parameter U.
     * Raises an exception if the curve continuity is not C1.
     */
    public abstract ValuesUpToFirstDerivative evaluateUpToFirstDerivative(double parameter);

    /**
     * Computes the point and first two derivatives at parameter U.
     * Raises an exception if the curve continuity is not C2.
     */
    public abstract ValuesUpToSecondDerivative evaluateUpToSecondDerivative(double parameter);

    /**
     * Computes the point and first three derivatives at parameter U.
     * Raises an exception if the curve continuity is not C3.
     */
    public abstract ValuesUpToThirdDerivative evaluateUpToThirdDerivative(double parameter);

    /**
     * Computes the Nth derivative at parameter U.
     * Raises an exception if the curve continuity is not CN, or N < 1.
     */
    public abstract Vector3Dd evaluateDerivative(double parameter, int derivativeOrder);

    /** Returns in P the point of parameter U. */
    public Vector3Dd computePoint(double parameter)
    {
        return evaluatePoint(parameter);
    }

    /** Returns the point P of parameter U and the first derivative V1. */
    public ValuesUpToFirstDerivative computeUpToFirstDerivative(double parameter)
    {
        return evaluateUpToFirstDerivative(parameter);
    }

    /** Returns the point P of parameter U, the first and second derivatives V1 and V2. */
    public ValuesUpToSecondDerivative computeUpToSecondDerivative(double parameter)
    {
        return evaluateUpToSecondDerivative(parameter);
    }

    /** Returns the point P of parameter U, the first, the second and the third derivative. */
    public ValuesUpToThirdDerivative computeUpToThirdDerivative(double parameter)
    {
        return evaluateUpToThirdDerivative(parameter);
    }

    /** The returned vector gives the value of the derivative for the order of derivation N. */
    public Vector3Dd computeDerivative(double parameter, int derivativeOrder)
    {
        return evaluateDerivative(parameter, derivativeOrder);
    }

    /** Computes the point of parameter U on <me>. */
    public Vector3Dd getValue(double parameter)
    {
        return evaluatePoint(parameter);
    }
}
