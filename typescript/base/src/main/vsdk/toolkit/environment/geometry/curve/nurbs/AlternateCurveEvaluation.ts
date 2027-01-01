import type { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { DifferentiableCurve } from "./DifferentiableCurve.js";

/**
 * Another way to evaluate a curve, that a client attaches to it: for example, the same curve with simpler formulas. The curve
 * asks it first, and evaluates itself when the answer is false.
 */
export abstract class AlternateCurveEvaluation {
    public abstract tryEvaluatePoint(parameter: number, result: Vector3Dd[]): boolean;
    public abstract tryEvaluateUpToFirstDerivative(
        parameter: number,
        result: DifferentiableCurve.ValuesUpToFirstDerivative,
    ): boolean;
    public abstract tryEvaluateUpToSecondDerivative(
        parameter: number,
        result: DifferentiableCurve.ValuesUpToSecondDerivative,
    ): boolean;
    public abstract tryEvaluateUpToThirdDerivative(
        parameter: number,
        result: DifferentiableCurve.ValuesUpToThirdDerivative,
    ): boolean;
    public abstract tryEvaluateDerivative(parameter: number, derivativeOrder: number, result: Vector3Dd[]): boolean;

    /** Throws a RuntimeException when it can not be attached to that curve. */
    public abstract validate(user: DifferentiableCurve): void;
}
