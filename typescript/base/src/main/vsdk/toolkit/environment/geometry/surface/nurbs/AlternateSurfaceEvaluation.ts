import type { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { DifferentiableSurface } from "./DifferentiableSurface.js";

/**
 * Another way to evaluate a surface, that a client attaches to it: for example, the same surface with simpler formulas. The surface
 * asks it first, and evaluates itself when the answer is false.
 */
export abstract class AlternateSurfaceEvaluation {
    public abstract tryEvaluatePoint(uParameter: number, vParameter: number, result: Vector3Dd[]): boolean;
    public abstract tryEvaluateUpToFirstDerivative(
        uParameter: number,
        vParameter: number,
        result: DifferentiableSurface.ValuesUpToFirstDerivative,
    ): boolean;
    public abstract tryEvaluateUpToSecondDerivative(
        uParameter: number,
        vParameter: number,
        result: DifferentiableSurface.ValuesUpToSecondDerivative,
    ): boolean;
    public abstract tryEvaluateUpToThirdDerivative(
        uParameter: number,
        vParameter: number,
        result: DifferentiableSurface.ValuesUpToThirdDerivative,
    ): boolean;
    public abstract tryEvaluateDerivative(
        uParameter: number,
        vParameter: number,
        uDerivativeOrder: number,
        vDerivativeOrder: number,
        result: Vector3Dd[],
    ): boolean;

    /** Throws a RuntimeException when it can not be attached to that surface. */
    public abstract validate(user: DifferentiableSurface): void;
}
