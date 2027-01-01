package vsdk.toolkit.environment.geometry.curve.nurbs;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
 * Another way to evaluate a curve, that a client attaches to it: for example, the same curve with simpler formulas. The
 * curve asks it first, and evaluates itself when the answer is false.
 */
public abstract class AlternateCurveEvaluation
{
    public abstract boolean tryEvaluatePoint(double parameter, Vector3Dd[] result);

    public abstract boolean tryEvaluateUpToFirstDerivative(double parameter,
        DifferentiableCurve.ValuesUpToFirstDerivative result);

    public abstract boolean tryEvaluateUpToSecondDerivative(double parameter,
        DifferentiableCurve.ValuesUpToSecondDerivative result);

    public abstract boolean tryEvaluateUpToThirdDerivative(double parameter,
        DifferentiableCurve.ValuesUpToThirdDerivative result);

    public abstract boolean tryEvaluateDerivative(double parameter, int derivativeOrder, Vector3Dd[] result);

    /** Throws a RuntimeException when it can not be attached to that curve. */
    public abstract void validate(DifferentiableCurve user);
}
