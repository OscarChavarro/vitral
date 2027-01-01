import type { RangedArrayOfDoubles } from "vsdk/toolkit/common/dataStructures/RangedArrayOfDoubles.js";
import type { NurbsCurve } from "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsCurve.js";
import type { NurbsSurface } from "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { NurbsTestDirection } from "./NurbsTestDirection.js";

/** Derivative of the homogeneous coordinates. */
interface Homogeneous {
    numerator: Vector3Dd;
    denominator: number;
}

/**
 * Points and derivatives of a NURBS curve or surface from their definition: the recursion of Cox and de Boor for the
 * functions of the basis, all of them summed, and the rule of the quotient. It is slow, and only shares the flat knots
 * with the code under test.
 */
export class NurbsTestReference {
    private static binomial(total: number, chosen: number): number {
        return chosen === 0 ? 1 : (this.binomial(total, chosen - 1) * (total - chosen + 1)) / chosen;
    }

    /**
     * Derivative of a function of the basis. The span is the flat knot where the only function of degree 0 that is not
     * zero starts.
     */
    public static basis(
        flatKnots: RangedArrayOfDoubles,
        functionIndex: number,
        degree: number,
        span: number,
        parameter: number,
        order: number,
    ): number {
        if (span < functionIndex || span > functionIndex + degree) {
            return 0;
        }
        if (degree === 0) {
            return order === 0 ? 1 : 0;
        }
        const firstLength = flatKnots.getValue(functionIndex + degree) - flatKnots.getValue(functionIndex);
        const secondLength = flatKnots.getValue(functionIndex + degree + 1) - flatKnots.getValue(functionIndex + 1);
        const lowerOrder = order > 0 ? order - 1 : 0;
        let result = 0;
        if (firstLength > 0) {
            const factor = order > 0 ? degree : parameter - flatKnots.getValue(functionIndex);
            result +=
                (factor / firstLength) * this.basis(flatKnots, functionIndex, degree - 1, span, parameter, lowerOrder);
        }
        if (secondLength > 0) {
            const factor = order > 0 ? -degree : flatKnots.getValue(functionIndex + degree + 1) - parameter;
            result +=
                (factor / secondLength) *
                this.basis(flatKnots, functionIndex + 1, degree - 1, span, parameter, lowerOrder);
        }
        return result;
    }

    /** Interval at the right of the parameter, or the last one of the domain. */
    public static findSpan(flatKnots: RangedArrayOfDoubles, degree: number, parameter: number): number {
        let result = degree + 1;
        for (let index = degree + 1; index < flatKnots.getUpper() - degree; index++) {
            if (
                flatKnots.getValue(index) < flatKnots.getValue(index + 1) &&
                (flatKnots.getValue(index) <= parameter || index === degree + 1)
            ) {
                result = index;
            }
        }
        return result;
    }

    /** Flat knot where the interval between a knot and the next one starts. */
    public static findSpanOfKnot(flatKnots: RangedArrayOfDoubles, knot: number): number {
        let result = 0;
        for (let index = flatKnots.getLower(); index < flatKnots.getUpper(); index++) {
            if (flatKnots.getValue(index) === knot && flatKnots.getValue(index + 1) > knot) {
                result = index;
            }
        }
        return result;
    }

    public static curveDerivativeInSpan(curve: NurbsCurve, span: number, parameter: number, order: number): Vector3Dd {
        const flatKnots = curve.getKnotSequence();
        const degree = curve.getDegree();
        const homogeneous: Homogeneous[] = [];
        for (let derivative = 0; derivative <= order; derivative++) {
            let numerator = new Vector3Dd(0, 0, 0);
            let denominator = 0;
            for (let functionIndex = span - degree; functionIndex <= span; functionIndex++) {
                const poleIndex = ((functionIndex - 1) % curve.getNumberOfPoles()) + 1;
                const value =
                    curve.getWeight(poleIndex) *
                    this.basis(flatKnots, functionIndex, degree, span, parameter, derivative);
                numerator = numerator.add(curve.getPole(poleIndex).multiply(value));
                denominator += value;
            }
            homogeneous.push({ numerator, denominator });
        }
        const result: Vector3Dd[] = [];
        for (let derivative = 0; derivative <= order; derivative++) {
            let value = homogeneous[derivative]!.numerator;
            for (let lower = 1; lower <= derivative; lower++) {
                value = value.subtract(
                    result[derivative - lower]!.multiply(
                        this.binomial(derivative, lower) * homogeneous[lower]!.denominator,
                    ),
                );
            }
            result.push(value.multiply(1 / homogeneous[0]!.denominator));
        }
        return result[order]!;
    }

    public static curveDerivative(curve: NurbsCurve, parameter: number, order: number): Vector3Dd {
        return this.curveDerivativeInSpan(
            curve,
            this.findSpan(curve.getKnotSequence(), curve.getDegree(), parameter),
            parameter,
            order,
        );
    }

    public static surfaceDerivativeInSpan(
        surface: NurbsSurface,
        uSpan: number,
        vSpan: number,
        uParameter: number,
        vParameter: number,
        uOrder: number,
        vOrder: number,
    ): Vector3Dd {
        const homogeneous: Homogeneous[][] = [];
        for (let uDerivative = 0; uDerivative <= uOrder; uDerivative++) {
            const row: Homogeneous[] = [];
            for (let vDerivative = 0; vDerivative <= vOrder; vDerivative++) {
                row.push(
                    this.homogeneousDerivative(surface, uSpan, vSpan, uParameter, vParameter, uDerivative, vDerivative),
                );
            }
            homogeneous.push(row);
        }
        const result: Vector3Dd[][] = [];
        for (let uDerivative = 0; uDerivative <= uOrder; uDerivative++) {
            result.push([]);
            for (let vDerivative = 0; vDerivative <= vOrder; vDerivative++) {
                let value = homogeneous[uDerivative]![vDerivative]!.numerator;
                for (let uLower = 0; uLower <= uDerivative; uLower++) {
                    for (let vLower = uLower === 0 ? 1 : 0; vLower <= vDerivative; vLower++) {
                        value = value.subtract(
                            result[uDerivative - uLower]![vDerivative - vLower]!.multiply(
                                this.binomial(uDerivative, uLower) *
                                    this.binomial(vDerivative, vLower) *
                                    homogeneous[uLower]![vLower]!.denominator,
                            ),
                        );
                    }
                }
                result[uDerivative]!.push(value.multiply(1 / homogeneous[0]![0]!.denominator));
            }
        }
        return result[uOrder]![vOrder]!;
    }

    private static homogeneousDerivative(
        surface: NurbsSurface,
        uSpan: number,
        vSpan: number,
        uParameter: number,
        vParameter: number,
        uDerivative: number,
        vDerivative: number,
    ): Homogeneous {
        const uDegree = surface.getUDegree();
        const vDegree = surface.getVDegree();
        let numerator = new Vector3Dd(0, 0, 0);
        let denominator = 0;
        const vValues: number[] = [];
        for (let vFunction = vSpan - vDegree; vFunction <= vSpan; vFunction++) {
            vValues.push(this.basis(surface.getVKnotSequence(), vFunction, vDegree, vSpan, vParameter, vDerivative));
        }
        for (let uFunction = uSpan - uDegree; uFunction <= uSpan; uFunction++) {
            const uValue = this.basis(surface.getUKnotSequence(), uFunction, uDegree, uSpan, uParameter, uDerivative);
            const row = ((uFunction - 1) % surface.getNumberOfUPoles()) + 1;
            for (let vFunction = vSpan - vDegree; vFunction <= vSpan; vFunction++) {
                const column = ((vFunction - 1) % surface.getNumberOfVPoles()) + 1;
                const value = surface.getWeight(row, column) * uValue * vValues[vFunction - vSpan + vDegree]!;
                numerator = numerator.add(surface.getPole(row, column).multiply(value));
                denominator += value;
            }
        }
        return { numerator, denominator };
    }

    public static surfaceDerivative(
        surface: NurbsSurface,
        uParameter: number,
        vParameter: number,
        uOrder: number,
        vOrder: number,
    ): Vector3Dd {
        return this.surfaceDerivativeInSpan(
            surface,
            this.findSpan(surface.getUKnotSequence(), surface.getUDegree(), uParameter),
            this.findSpan(surface.getVKnotSequence(), surface.getVDegree(), vParameter),
            uParameter,
            vParameter,
            uOrder,
            vOrder,
        );
    }

    /**
     * Directions of all kinds: one or several intervals, with and without full multiplicity at the ends, periodic, and
     * of high degree.
     */
    public static getNurbsTestDirections(): NurbsTestDirection[] {
        return [
            new NurbsTestDirection(1, [0, 1, 2, 3], [2, 1, 1, 2], false),
            new NurbsTestDirection(2, [0, 1], [3, 3], false),
            new NurbsTestDirection(3, [0, 1, 2.5, 3], [4, 1, 2, 4], false),
            new NurbsTestDirection(3, [0, 1, 2, 3, 4, 5, 6, 7, 8, 9], [1, 1, 1, 1, 1, 1, 1, 1, 1, 1], false),
            new NurbsTestDirection(5, [-1, 0.5, 2], [6, 3, 6], false),
            new NurbsTestDirection(8, [0, 2], [9, 9], false),
            new NurbsTestDirection(2, [0, 1, 3, 4], [1, 1, 1, 1], true),
            new NurbsTestDirection(3, [1, 2, 3, 5], [2, 1, 2, 2], true),
        ];
    }

    /** Parameters inside of the intervals between the knots of the domain, and at their starts. */
    public static getNurbsTestParameters(flatKnots: RangedArrayOfDoubles, degree: number): number[] {
        const result: number[] = [];
        for (let index = degree + 1; index < flatKnots.getUpper() - degree; index++) {
            const length = flatKnots.getValue(index + 1) - flatKnots.getValue(index);
            if (length > 0) {
                for (const share of [0, 0.3, 0.75]) {
                    result.push(flatKnots.getValue(index) + share * length);
                }
            }
        }
        return result;
    }
}
