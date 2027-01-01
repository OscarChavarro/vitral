import { NoSuchElementException } from "../../../../../../java/util/NoSuchElementException.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { ContinuityOrder } from "../../../../mathCore/numerics/ContinuityOrder.js";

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
export abstract class DifferentiableSurface {
    /**
     * Reverses the U direction of parametrization of <me>.
     * The bounds of the surface are not modified.
     */
    public abstract reverseU(): void;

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
    public abstract getUReversedParameter(uParameter: number): number;

    /**
     * Reverses the V direction of parametrization of <me>.
     * The bounds of the surface are not modified.
     */
    public abstract reverseV(): void;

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
    public abstract getVReversedParameter(vParameter: number): number;

    /**
     * Returns the parametric bounds U1, U2, V1 and V2 of this surface.
     * If the surface is infinite, this function can return a very
     * large value, not the greatest double.
     */
    public abstract computeBounds(
        uFirstParameter: Float64Array,
        uLastParameter: Float64Array,
        vFirstParameter: Float64Array,
        vLastParameter: Float64Array,
    ): void;

    /**
     * Checks whether this surface is closed in the u parametric direction.
     * Returns true if, in the u parametric direction:
     * taking uFirst and uLast as the parametric bounds in
     * the u parametric direction, for each parameter v,
     * the distance between the points P(uFirst, v) and
     * P(uLast, v) is less than or equal to NurbsTolerances.RESOLUTION.
     */
    public abstract isUClosed(): boolean;

    /**
     * Checks whether this surface is closed in the u parametric direction.
     * Returns true if, in the v parametric direction:
     * taking vFirst and vLast as the parametric bounds in the v parametric direction,
     * for each parameter u, the distance between the points
     * P(u, vFirst) and P(u, vLast) is less than or equal to NurbsTolerances.RESOLUTION.
     */
    public abstract isVClosed(): boolean;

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
    public abstract isUPeriodic(): boolean;

    /**
     * Returns the period of this surface in the u parametric direction.
     * Raises if the surface is not uperiodic.
     */
    public getUPeriod(): number {
        if (!this.isUPeriodic()) {
            throw new NoSuchElementException("DifferentiableSurface.getUPeriod");
        }

        const uFirstParameter = new Float64Array(1);
        const uLastParameter = new Float64Array(1);
        const vFirstParameter = new Float64Array(1);
        const vLastParameter = new Float64Array(1);
        this.computeBounds(uFirstParameter, uLastParameter, vFirstParameter, vLastParameter);
        return uLastParameter[0]! - uFirstParameter[0]!;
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
    public abstract isVPeriodic(): boolean;

    /**
     * Returns the period of this surface in the v parametric direction.
     * raises if the surface is not vperiodic.
     */
    public getVPeriod(): number {
        if (!this.isVPeriodic()) {
            throw new NoSuchElementException("DifferentiableSurface.getVPeriod");
        }

        const uFirstParameter = new Float64Array(1);
        const uLastParameter = new Float64Array(1);
        const vFirstParameter = new Float64Array(1);
        const vLastParameter = new Float64Array(1);
        this.computeBounds(uFirstParameter, uLastParameter, vFirstParameter, vLastParameter);
        return vLastParameter[0]! - vFirstParameter[0]!;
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
    public abstract getContinuity(): ContinuityOrder;

    /**
     * Returns the order of continuity of the surface in the U parametric direction.
     * Raised if N < 0.
     */
    public abstract hasUContinuityOrder(order: number): boolean;

    /**
     * Returns the order of continuity of the surface in the V parametric direction.
     * Raised if N < 0.
     */
    public abstract hasVContinuityOrder(order: number): boolean;

    /**
     * Computes the point of parameter (U, V) on the surface.
     * Raises an exception on failure.
     */
    public abstract evaluatePoint(uParameter: number, vParameter: number): Vector3Dd;

    /**
     * Computes the point and first partial derivatives at (U, V).
     * Raises an exception if the surface continuity is not C1.
     */
    public abstract evaluateUpToFirstDerivative(
        uParameter: number,
        vParameter: number,
    ): DifferentiableSurface.ValuesUpToFirstDerivative;

    /**
     * Computes the point and partial derivatives up to 2nd order at (U, V).
     * Raises an exception if the surface continuity is not C2.
     */
    public abstract evaluateUpToSecondDerivative(
        uParameter: number,
        vParameter: number,
    ): DifferentiableSurface.ValuesUpToSecondDerivative;

    /**
     * Computes the point and partial derivatives up to 3rd order at (U, V).
     * Raises an exception if the surface continuity is not C3.
     */
    public abstract evaluateUpToThirdDerivative(
        uParameter: number,
        vParameter: number,
    ): DifferentiableSurface.ValuesUpToThirdDerivative;

    /**
     * Computes the derivative of order Nu in U and Nv in V at the point (U, V).
     * Raises an exception on failure.
     */
    public abstract evaluateDerivative(
        uParameter: number,
        vParameter: number,
        uDerivativeOrder: number,
        vDerivativeOrder: number,
    ): Vector3Dd;

    /** Computes the point of parameter (U, V). */
    public computePoint(uParameter: number, vParameter: number): Vector3Dd {
        return this.evaluatePoint(uParameter, vParameter);
    }

    /** Computes the point and first partial derivatives. */
    public computeUpToFirstDerivative(
        uParameter: number,
        vParameter: number,
    ): DifferentiableSurface.ValuesUpToFirstDerivative {
        return this.evaluateUpToFirstDerivative(uParameter, vParameter);
    }

    /** Computes the point and partial derivatives up to 2nd order. */
    public computeUpToSecondDerivative(
        uParameter: number,
        vParameter: number,
    ): DifferentiableSurface.ValuesUpToSecondDerivative {
        return this.evaluateUpToSecondDerivative(uParameter, vParameter);
    }

    /** Computes the point and partial derivatives up to 3rd order. */
    public computeUpToThirdDerivative(
        uParameter: number,
        vParameter: number,
    ): DifferentiableSurface.ValuesUpToThirdDerivative {
        return this.evaluateUpToThirdDerivative(uParameter, vParameter);
    }

    /** Computes the derivative of order Nu in U and Nv in V. */
    public computeDerivative(
        uParameter: number,
        vParameter: number,
        uDerivativeOrder: number,
        vDerivativeOrder: number,
    ): Vector3Dd {
        return this.evaluateDerivative(uParameter, vParameter, uDerivativeOrder, vDerivativeOrder);
    }

    /** Computes the point of parameter (U, V) on the surface. */
    public getValue(uParameter: number, vParameter: number): Vector3Dd {
        return this.evaluatePoint(uParameter, vParameter);
    }
}

export namespace DifferentiableSurface {
    /** Result of D1 evaluation: point and partial first derivatives. */
    export class ValuesUpToFirstDerivative {
        private point: Vector3Dd = new Vector3Dd();
        private firstDerivativeU: Vector3Dd = new Vector3Dd();
        private firstDerivativeV: Vector3Dd = new Vector3Dd();
        public constructor(
            point = new Vector3Dd(),
            firstDerivativeU = new Vector3Dd(),
            firstDerivativeV = new Vector3Dd(),
        ) {
            this.point = point;
            this.firstDerivativeU = firstDerivativeU;
            this.firstDerivativeV = firstDerivativeV;
        }

        public getPoint(): Vector3Dd {
            return this.point;
        }

        public setPoint(value: Vector3Dd): void {
            this.point = value;
        }

        public getFirstDerivativeU(): Vector3Dd {
            return this.firstDerivativeU;
        }

        public setFirstDerivativeU(value: Vector3Dd): void {
            this.firstDerivativeU = value;
        }

        public getFirstDerivativeV(): Vector3Dd {
            return this.firstDerivativeV;
        }

        public setFirstDerivativeV(value: Vector3Dd): void {
            this.firstDerivativeV = value;
        }
    }

    /** Result of D2 evaluation: point and partial derivatives up to 2nd order. */
    export class ValuesUpToSecondDerivative {
        private point: Vector3Dd = new Vector3Dd();
        private firstDerivativeU: Vector3Dd = new Vector3Dd();
        private firstDerivativeV: Vector3Dd = new Vector3Dd();
        private secondDerivativeU: Vector3Dd = new Vector3Dd();
        private secondDerivativeV: Vector3Dd = new Vector3Dd();
        private mixedDerivativeUV: Vector3Dd = new Vector3Dd();
        public constructor(
            point = new Vector3Dd(),
            firstDerivativeU = new Vector3Dd(),
            firstDerivativeV = new Vector3Dd(),
            secondDerivativeU = new Vector3Dd(),
            secondDerivativeV = new Vector3Dd(),
            mixedDerivativeUV = new Vector3Dd(),
        ) {
            this.point = point;
            this.firstDerivativeU = firstDerivativeU;
            this.firstDerivativeV = firstDerivativeV;
            this.secondDerivativeU = secondDerivativeU;
            this.secondDerivativeV = secondDerivativeV;
            this.mixedDerivativeUV = mixedDerivativeUV;
        }

        public getPoint(): Vector3Dd {
            return this.point;
        }

        public setPoint(value: Vector3Dd): void {
            this.point = value;
        }

        public getFirstDerivativeU(): Vector3Dd {
            return this.firstDerivativeU;
        }

        public setFirstDerivativeU(value: Vector3Dd): void {
            this.firstDerivativeU = value;
        }

        public getFirstDerivativeV(): Vector3Dd {
            return this.firstDerivativeV;
        }

        public setFirstDerivativeV(value: Vector3Dd): void {
            this.firstDerivativeV = value;
        }

        public getSecondDerivativeU(): Vector3Dd {
            return this.secondDerivativeU;
        }

        public setSecondDerivativeU(value: Vector3Dd): void {
            this.secondDerivativeU = value;
        }

        public getSecondDerivativeV(): Vector3Dd {
            return this.secondDerivativeV;
        }

        public setSecondDerivativeV(value: Vector3Dd): void {
            this.secondDerivativeV = value;
        }

        public getMixedDerivativeUV(): Vector3Dd {
            return this.mixedDerivativeUV;
        }

        public setMixedDerivativeUV(value: Vector3Dd): void {
            this.mixedDerivativeUV = value;
        }
    }

    /** Result of D3 evaluation: point and partial derivatives up to 3rd order. */
    export class ValuesUpToThirdDerivative {
        private point: Vector3Dd = new Vector3Dd();
        private firstDerivativeU: Vector3Dd = new Vector3Dd();
        private firstDerivativeV: Vector3Dd = new Vector3Dd();
        private secondDerivativeU: Vector3Dd = new Vector3Dd();
        private secondDerivativeV: Vector3Dd = new Vector3Dd();
        private mixedDerivativeUV: Vector3Dd = new Vector3Dd();
        private thirdDerivativeU: Vector3Dd = new Vector3Dd();
        private thirdDerivativeV: Vector3Dd = new Vector3Dd();
        private mixedDerivativeUUV: Vector3Dd = new Vector3Dd();
        private mixedDerivativeUVV: Vector3Dd = new Vector3Dd();
        public constructor(
            point = new Vector3Dd(),
            firstDerivativeU = new Vector3Dd(),
            firstDerivativeV = new Vector3Dd(),
            secondDerivativeU = new Vector3Dd(),
            secondDerivativeV = new Vector3Dd(),
            mixedDerivativeUV = new Vector3Dd(),
            thirdDerivativeU = new Vector3Dd(),
            thirdDerivativeV = new Vector3Dd(),
            thirdDerivativeUUV = new Vector3Dd(),
            thirdDerivativeUVV = new Vector3Dd(),
        ) {
            this.point = point;
            this.firstDerivativeU = firstDerivativeU;
            this.firstDerivativeV = firstDerivativeV;
            this.secondDerivativeU = secondDerivativeU;
            this.secondDerivativeV = secondDerivativeV;
            this.mixedDerivativeUV = mixedDerivativeUV;
            this.thirdDerivativeU = thirdDerivativeU;
            this.thirdDerivativeV = thirdDerivativeV;
            this.mixedDerivativeUUV = thirdDerivativeUUV;
            this.mixedDerivativeUVV = thirdDerivativeUVV;
        }

        public getPoint(): Vector3Dd {
            return this.point;
        }

        public setPoint(value: Vector3Dd): void {
            this.point = value;
        }

        public getFirstDerivativeU(): Vector3Dd {
            return this.firstDerivativeU;
        }

        public setFirstDerivativeU(value: Vector3Dd): void {
            this.firstDerivativeU = value;
        }

        public getFirstDerivativeV(): Vector3Dd {
            return this.firstDerivativeV;
        }

        public setFirstDerivativeV(value: Vector3Dd): void {
            this.firstDerivativeV = value;
        }

        public getSecondDerivativeU(): Vector3Dd {
            return this.secondDerivativeU;
        }

        public setSecondDerivativeU(value: Vector3Dd): void {
            this.secondDerivativeU = value;
        }

        public getSecondDerivativeV(): Vector3Dd {
            return this.secondDerivativeV;
        }

        public setSecondDerivativeV(value: Vector3Dd): void {
            this.secondDerivativeV = value;
        }

        public getMixedDerivativeUV(): Vector3Dd {
            return this.mixedDerivativeUV;
        }

        public setMixedDerivativeUV(value: Vector3Dd): void {
            this.mixedDerivativeUV = value;
        }

        public getThirdDerivativeU(): Vector3Dd {
            return this.thirdDerivativeU;
        }

        public setThirdDerivativeU(value: Vector3Dd): void {
            this.thirdDerivativeU = value;
        }

        public getThirdDerivativeV(): Vector3Dd {
            return this.thirdDerivativeV;
        }

        public setThirdDerivativeV(value: Vector3Dd): void {
            this.thirdDerivativeV = value;
        }

        public getMixedDerivativeUUV(): Vector3Dd {
            return this.mixedDerivativeUUV;
        }

        public setMixedDerivativeUUV(value: Vector3Dd): void {
            this.mixedDerivativeUUV = value;
        }

        public getMixedDerivativeUVV(): Vector3Dd {
            return this.mixedDerivativeUVV;
        }

        public setMixedDerivativeUVV(value: Vector3Dd): void {
            this.mixedDerivativeUVV = value;
        }
    }
}
