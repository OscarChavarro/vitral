package vsdk.toolkit.environment.geometry.surface.nurbs;

import java.util.NoSuchElementException;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.numerics.ContinuityOrder;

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
public abstract class DifferentiableSurface
{
    /** Result of D1 evaluation: point and partial first derivatives. */
    public static class ValuesUpToFirstDerivative
    {
        private Vector3Dd point = new Vector3Dd();
        private Vector3Dd firstDerivativeU = new Vector3Dd();
        private Vector3Dd firstDerivativeV = new Vector3Dd();

        public ValuesUpToFirstDerivative()
        {
        }

        public ValuesUpToFirstDerivative(Vector3Dd point, Vector3Dd firstDerivativeU, Vector3Dd firstDerivativeV)
        {
            this.point = point;
            this.firstDerivativeU = firstDerivativeU;
            this.firstDerivativeV = firstDerivativeV;
        }

        public Vector3Dd getPoint()
        {
            return point;
        }

        public void setPoint(Vector3Dd value)
        {
            point = value;
        }

        public Vector3Dd getFirstDerivativeU()
        {
            return firstDerivativeU;
        }

        public void setFirstDerivativeU(Vector3Dd value)
        {
            firstDerivativeU = value;
        }

        public Vector3Dd getFirstDerivativeV()
        {
            return firstDerivativeV;
        }

        public void setFirstDerivativeV(Vector3Dd value)
        {
            firstDerivativeV = value;
        }
    }

    /** Result of D2 evaluation: point and partial derivatives up to 2nd order. */
    public static class ValuesUpToSecondDerivative
    {
        private Vector3Dd point = new Vector3Dd();
        private Vector3Dd firstDerivativeU = new Vector3Dd();
        private Vector3Dd firstDerivativeV = new Vector3Dd();
        private Vector3Dd secondDerivativeU = new Vector3Dd();
        private Vector3Dd secondDerivativeV = new Vector3Dd();
        private Vector3Dd mixedDerivativeUV = new Vector3Dd();

        public ValuesUpToSecondDerivative()
        {
        }

        public ValuesUpToSecondDerivative(Vector3Dd point, Vector3Dd firstDerivativeU, Vector3Dd firstDerivativeV,
            Vector3Dd secondDerivativeU, Vector3Dd secondDerivativeV, Vector3Dd mixedDerivativeUV)
        {
            this.point = point;
            this.firstDerivativeU = firstDerivativeU;
            this.firstDerivativeV = firstDerivativeV;
            this.secondDerivativeU = secondDerivativeU;
            this.secondDerivativeV = secondDerivativeV;
            this.mixedDerivativeUV = mixedDerivativeUV;
        }

        public Vector3Dd getPoint()
        {
            return point;
        }

        public void setPoint(Vector3Dd value)
        {
            point = value;
        }

        public Vector3Dd getFirstDerivativeU()
        {
            return firstDerivativeU;
        }

        public void setFirstDerivativeU(Vector3Dd value)
        {
            firstDerivativeU = value;
        }

        public Vector3Dd getFirstDerivativeV()
        {
            return firstDerivativeV;
        }

        public void setFirstDerivativeV(Vector3Dd value)
        {
            firstDerivativeV = value;
        }

        public Vector3Dd getSecondDerivativeU()
        {
            return secondDerivativeU;
        }

        public void setSecondDerivativeU(Vector3Dd value)
        {
            secondDerivativeU = value;
        }

        public Vector3Dd getSecondDerivativeV()
        {
            return secondDerivativeV;
        }

        public void setSecondDerivativeV(Vector3Dd value)
        {
            secondDerivativeV = value;
        }

        public Vector3Dd getMixedDerivativeUV()
        {
            return mixedDerivativeUV;
        }

        public void setMixedDerivativeUV(Vector3Dd value)
        {
            mixedDerivativeUV = value;
        }
    }

    /** Result of D3 evaluation: point and partial derivatives up to 3rd order. */
    public static class ValuesUpToThirdDerivative
    {
        private Vector3Dd point = new Vector3Dd();
        private Vector3Dd firstDerivativeU = new Vector3Dd();
        private Vector3Dd firstDerivativeV = new Vector3Dd();
        private Vector3Dd secondDerivativeU = new Vector3Dd();
        private Vector3Dd secondDerivativeV = new Vector3Dd();
        private Vector3Dd mixedDerivativeUV = new Vector3Dd();
        private Vector3Dd thirdDerivativeU = new Vector3Dd();
        private Vector3Dd thirdDerivativeV = new Vector3Dd();
        private Vector3Dd mixedDerivativeUUV = new Vector3Dd();
        private Vector3Dd mixedDerivativeUVV = new Vector3Dd();

        public ValuesUpToThirdDerivative()
        {
        }

        public ValuesUpToThirdDerivative(Vector3Dd point, Vector3Dd firstDerivativeU, Vector3Dd firstDerivativeV,
            Vector3Dd secondDerivativeU, Vector3Dd secondDerivativeV, Vector3Dd mixedDerivativeUV,
            Vector3Dd thirdDerivativeU, Vector3Dd thirdDerivativeV, Vector3Dd thirdDerivativeUUV,
            Vector3Dd thirdDerivativeUVV)
        {
            this.point = point;
            this.firstDerivativeU = firstDerivativeU;
            this.firstDerivativeV = firstDerivativeV;
            this.secondDerivativeU = secondDerivativeU;
            this.secondDerivativeV = secondDerivativeV;
            this.mixedDerivativeUV = mixedDerivativeUV;
            this.thirdDerivativeU = thirdDerivativeU;
            this.thirdDerivativeV = thirdDerivativeV;
            mixedDerivativeUUV = thirdDerivativeUUV;
            mixedDerivativeUVV = thirdDerivativeUVV;
        }

        public Vector3Dd getPoint()
        {
            return point;
        }

        public void setPoint(Vector3Dd value)
        {
            point = value;
        }

        public Vector3Dd getFirstDerivativeU()
        {
            return firstDerivativeU;
        }

        public void setFirstDerivativeU(Vector3Dd value)
        {
            firstDerivativeU = value;
        }

        public Vector3Dd getFirstDerivativeV()
        {
            return firstDerivativeV;
        }

        public void setFirstDerivativeV(Vector3Dd value)
        {
            firstDerivativeV = value;
        }

        public Vector3Dd getSecondDerivativeU()
        {
            return secondDerivativeU;
        }

        public void setSecondDerivativeU(Vector3Dd value)
        {
            secondDerivativeU = value;
        }

        public Vector3Dd getSecondDerivativeV()
        {
            return secondDerivativeV;
        }

        public void setSecondDerivativeV(Vector3Dd value)
        {
            secondDerivativeV = value;
        }

        public Vector3Dd getMixedDerivativeUV()
        {
            return mixedDerivativeUV;
        }

        public void setMixedDerivativeUV(Vector3Dd value)
        {
            mixedDerivativeUV = value;
        }

        public Vector3Dd getThirdDerivativeU()
        {
            return thirdDerivativeU;
        }

        public void setThirdDerivativeU(Vector3Dd value)
        {
            thirdDerivativeU = value;
        }

        public Vector3Dd getThirdDerivativeV()
        {
            return thirdDerivativeV;
        }

        public void setThirdDerivativeV(Vector3Dd value)
        {
            thirdDerivativeV = value;
        }

        public Vector3Dd getMixedDerivativeUUV()
        {
            return mixedDerivativeUUV;
        }

        public void setMixedDerivativeUUV(Vector3Dd value)
        {
            mixedDerivativeUUV = value;
        }

        public Vector3Dd getMixedDerivativeUVV()
        {
            return mixedDerivativeUVV;
        }

        public void setMixedDerivativeUVV(Vector3Dd value)
        {
            mixedDerivativeUVV = value;
        }
    }

    /**
     * Reverses the U direction of parametrization of <me>.
     * The bounds of the surface are not modified.
     */
    public abstract void reverseU();

    /**
     * Returns the parameter on the Ureversed surface for
     * the point of parameter U on <me>.
     * <pre>
     *   me->getUReversed()->getValue(me->getUReversedParameter(U),V)
     * </pre>
     * is the same point as
     * <pre>
     *   me->getValue(U,V)
     * </pre>
     */
    public abstract double getUReversedParameter(double uParameter);

    /**
     * Reverses the V direction of parametrization of <me>.
     * The bounds of the surface are not modified.
     */
    public abstract void reverseV();

    /**
     * Returns the parameter on the Vreversed surface for
     * the point of parameter V on <me>.
     * <pre>
     *   me->getVReversed()->getValue(U,me->getVReversedParameter(V))
     * </pre>
     * is the same point as
     * <pre>
     *   me->getValue(U,V)
     * </pre>
     */
    public abstract double getVReversedParameter(double vParameter);

    /**
     * Returns the parametric bounds U1, U2, V1 and V2 of this surface.
     * If the surface is infinite, this function can return a very
     * large value, not the greatest double.
     */
    public abstract void computeBounds(double[] uFirstParameter, double[] uLastParameter, double[] vFirstParameter,
        double[] vLastParameter);

    /**
     * Checks whether this surface is closed in the u parametric direction.
     * Returns true if, in the u parametric direction:
     * taking uFirst and uLast as the parametric bounds in
     * the u parametric direction, for each parameter v,
     * the distance between the points P(uFirst, v) and
     * P(uLast, v) is less than or equal to NurbsTolerances.RESOLUTION.
     */
    public abstract boolean isUClosed();

    /**
     * Checks whether this surface is closed in the u parametric direction.
     * Returns true if, in the v parametric direction:
     * taking vFirst and vLast as the parametric bounds in the v parametric direction,
     * for each parameter u, the distance between the points
     * P(u, vFirst) and P(u, vLast) is less than or equal to NurbsTolerances.RESOLUTION.
     */
    public abstract boolean isVClosed();

    /**
     * Checks if this surface is periodic in the u parametric direction.
     * Returns true if:
     * - this surface is closed in the u parametric direction, and
     * - there is a constant T such that the distance
     *   between the points P (u, v) and P (u + T, v)
     *   (or the points P (u, v) and P (u, v + T)) is less than or equal to
     *   NurbsTolerances.RESOLUTION.
     *
     * Note: T is the parametric period in the u parametric direction.
     */
    public abstract boolean isUPeriodic();

    /**
     * Returns the period of this surface in the u parametric direction.
     * Raises if the surface is not uperiodic.
     */
    public double getUPeriod()
    {
        if (!isUPeriodic()) {
            throw new NoSuchElementException("DifferentiableSurface::getUPeriod");
        }

        double[] uFirstParameter = new double[1];
        double[] uLastParameter = new double[1];
        double[] vFirstParameter = new double[1];
        double[] vLastParameter = new double[1];
        computeBounds(uFirstParameter, uLastParameter, vFirstParameter, vLastParameter);
        return (uLastParameter[0] - uFirstParameter[0]);
    }

    /**
     * Checks if this surface is periodic in the v parametric direction.
     * Returns true if:
     * - this surface is closed in the v parametric direction, and
     * - there is a constant T such that the distance
     *   between the points P (u, v) and P (u + T, v)
     *   (or the points P (u, v) and P (u, v + T)) is less than or equal to
     *   NurbsTolerances.RESOLUTION.
     *
     * Note: T is the parametric period in the v parametric direction.
     */
    public abstract boolean isVPeriodic();

    /**
     * Returns the period of this surface in the v parametric direction.
     * raises if the surface is not vperiodic.
     */
    public double getVPeriod()
    {
        if (!isVPeriodic()) {
            throw new NoSuchElementException("DifferentiableSurface::getVPeriod");
        }

        double[] uFirstParameter = new double[1];
        double[] uLastParameter = new double[1];
        double[] vFirstParameter = new double[1];
        double[] vLastParameter = new double[1];
        computeBounds(uFirstParameter, uLastParameter, vFirstParameter, vLastParameter);
        return (vLastParameter[0] - vFirstParameter[0]);
    }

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
    public abstract ContinuityOrder getContinuity();

    /**
     * Returns the order of continuity of the surface in the U parametric direction.
     * Raised if N < 0.
     */
    public abstract boolean hasUContinuityOrder(int order);

    /**
     * Returns the order of continuity of the surface in the V parametric direction.
     * Raised if N < 0.
     */
    public abstract boolean hasVContinuityOrder(int order);

    /**
     * Computes the point of parameter (U, V) on the surface.
     * Raises an exception on failure.
     */
    public abstract Vector3Dd evaluatePoint(double uParameter, double vParameter);

    /**
     * Computes the point and first partial derivatives at (U, V).
     * Raises an exception if the surface continuity is not C1.
     */
    public abstract ValuesUpToFirstDerivative evaluateUpToFirstDerivative(double uParameter, double vParameter);

    /**
     * Computes the point and partial derivatives up to 2nd order at (U, V).
     * Raises an exception if the surface continuity is not C2.
     */
    public abstract ValuesUpToSecondDerivative evaluateUpToSecondDerivative(double uParameter, double vParameter);

    /**
     * Computes the point and partial derivatives up to 3rd order at (U, V).
     * Raises an exception if the surface continuity is not C3.
     */
    public abstract ValuesUpToThirdDerivative evaluateUpToThirdDerivative(double uParameter, double vParameter);

    /**
     * Computes the derivative of order Nu in U and Nv in V at the point (U, V).
     * Raises an exception on failure.
     */
    public abstract Vector3Dd evaluateDerivative(double uParameter, double vParameter, int uDerivativeOrder,
        int vDerivativeOrder);

    /** Computes the point of parameter (U, V). */
    public Vector3Dd computePoint(double uParameter, double vParameter)
    {
        return evaluatePoint(uParameter, vParameter);
    }

    /** Computes the point and first partial derivatives. */
    public ValuesUpToFirstDerivative computeUpToFirstDerivative(double uParameter, double vParameter)
    {
        return evaluateUpToFirstDerivative(uParameter, vParameter);
    }

    /** Computes the point and partial derivatives up to 2nd order. */
    public ValuesUpToSecondDerivative computeUpToSecondDerivative(double uParameter, double vParameter)
    {
        return evaluateUpToSecondDerivative(uParameter, vParameter);
    }

    /** Computes the point and partial derivatives up to 3rd order. */
    public ValuesUpToThirdDerivative computeUpToThirdDerivative(double uParameter, double vParameter)
    {
        return evaluateUpToThirdDerivative(uParameter, vParameter);
    }

    /** Computes the derivative of order Nu in U and Nv in V. */
    public Vector3Dd computeDerivative(double uParameter, double vParameter, int uDerivativeOrder, int vDerivativeOrder)
    {
        return evaluateDerivative(uParameter, vParameter, uDerivativeOrder, vDerivativeOrder);
    }

    /** Computes the point of parameter (U, V) on the surface. */
    public Vector3Dd getValue(double uParameter, double vParameter)
    {
        return evaluatePoint(uParameter, vParameter);
    }
}
