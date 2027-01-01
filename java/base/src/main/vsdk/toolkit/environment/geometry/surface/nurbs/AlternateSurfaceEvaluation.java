package vsdk.toolkit.environment.geometry.surface.nurbs;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
 * Another way to evaluate a surface, that a client attaches to it: for example, the same surface with simpler formulas.
 * The surface asks it first, and evaluates itself when the answer is false.
 */
public abstract class AlternateSurfaceEvaluation
{
    public abstract boolean tryEvaluatePoint(double uParameter, double vParameter, Vector3Dd[] result);

    public abstract boolean tryEvaluateUpToFirstDerivative(double uParameter, double vParameter,
        DifferentiableSurface.ValuesUpToFirstDerivative result);

    public abstract boolean tryEvaluateUpToSecondDerivative(double uParameter, double vParameter,
        DifferentiableSurface.ValuesUpToSecondDerivative result);

    public abstract boolean tryEvaluateUpToThirdDerivative(double uParameter, double vParameter,
        DifferentiableSurface.ValuesUpToThirdDerivative result);

    public abstract boolean tryEvaluateDerivative(double uParameter, double vParameter, int uDerivativeOrder,
        int vDerivativeOrder, Vector3Dd[] result);

    /** Throws a RuntimeException when it can not be attached to that surface. */
    public abstract void validate(DifferentiableSurface user);
}
