import { IndexOutOfBoundsException } from "../../../../../../java/lang/IndexOutOfBoundsException.js";
import { Math as JavaMath } from "../../../../../../java/lang/Math.js";
import { RangedArray } from "../../../../common/dataStructures/RangedArray.js";
import { RangedArrayOfDoubles } from "../../../../common/dataStructures/RangedArrayOfDoubles.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { BSplineBasis } from "../../../../mathCore/numericalAnalysis/bspline/BSplineBasis.js";
import { BSplineKnotAlgorithms } from "../../../../mathCore/numericalAnalysis/bspline/BSplineKnotAlgorithms.js";
import { BSplineSurfaceAlgorithms } from "../../../../mathCore/numericalAnalysis/bspline/BSplineSurfaceAlgorithms.js";
import { BSplineSurfaceParametricTolerance } from "../../../../mathCore/numericalAnalysis/bspline/BSplineSurfaceParametricTolerance.js";
import { InvalidBSplineException } from "../../../../mathCore/numericalAnalysis/bspline/InvalidBSplineException.js";
import { NurbsTolerances } from "../../curve/nurbs/NurbsTolerances.js";
import { _NurbsCurveData } from "../../curve/nurbs/_NurbsCurveData.js";
import { DifferentiableSurface } from "./DifferentiableSurface.js";
import type { _NurbsSurfaceData } from "./_NurbsSurfaceData.js";

/**
 * Answers questions about a NURBS surface from its data: points, derivatives and curves of constant parameter. It does not change
 * the data.
 *
 * The functions named `local` use the polynomial of the rectangle between the given knots, also at its sides and outside of it.
 */
export class _NurbsSurfaceEvaluation {
    /** Adds to the parameter the periods that take it inside of the domain; nothing if the basis is not periodic. */
    public static normalizeParameter(basis: BSplineBasis, parameter: number): number {
        if (!basis.isPeriodic()) {
            return parameter;
        }
        const lastParameter = basis.getLastParameter();
        const firstParameter = basis.getFirstParameter();
        const period = lastParameter - firstParameter;
        if (period <= Math.abs(JavaMath.ulp(parameter))) {
            throw new IndexOutOfBoundsException("NurbsSurface.normalizeParameters: parameter is too great number");
        }

        const isLess = firstParameter - parameter > 0;
        const isGreater = parameter - lastParameter > 0;
        if (isLess || isGreater) {
            const ratio = (isLess ? lastParameter - parameter : firstParameter - parameter) / period;
            const numberOfPeriods = ratio < 0 ? Math.ceil(ratio) : Math.floor(ratio);
            parameter += numberOfPeriods * period;
        }
        return parameter;
    }

    public static evaluatePoint(surface: _NurbsSurfaceData, uParameter: number, vParameter: number): Vector3Dd {
        const uBasis = surface.getUBasis();
        const vBasis = surface.getVBasis();
        uParameter = _NurbsSurfaceEvaluation.normalizeParameter(uBasis, uParameter);
        vParameter = _NurbsSurfaceEvaluation.normalizeParameter(vBasis, vParameter);
        return BSplineSurfaceAlgorithms.computePoint(
            uParameter,
            vParameter,
            0,
            0,
            surface.getPoles(),
            surface.getWeights(),
            uBasis.getFlatKnots(),
            vBasis.getFlatKnots(),
            BSplineKnotAlgorithms.noMultiplicities(),
            BSplineKnotAlgorithms.noMultiplicities(),
            uBasis.getDegree(),
            vBasis.getDegree(),
            surface.isURational(),
            surface.isVRational(),
            uBasis.isPeriodic(),
            vBasis.isPeriodic(),
        );
    }

    public static evaluateUpToFirstDerivative(
        surface: _NurbsSurfaceData,
        uParameter: number,
        vParameter: number,
    ): DifferentiableSurface.ValuesUpToFirstDerivative {
        const locatedUParameter = Float64Array.of(uParameter);
        const locatedVParameter = Float64Array.of(vParameter);
        const uBasis = surface.getUBasis();
        const vBasis = surface.getVBasis();
        const uSpan = _NurbsSurfaceEvaluation.locateSpan(uBasis, locatedUParameter);
        const vSpan = _NurbsSurfaceEvaluation.locateSpan(vBasis, locatedVParameter);
        const result = new DifferentiableSurface.ValuesUpToFirstDerivative();
        const values: Vector3Dd[] = BSplineSurfaceAlgorithms.computeUpToFirstDerivative(
            locatedUParameter[0]!,
            locatedVParameter[0]!,
            uSpan,
            vSpan,
            surface.getPoles(),
            surface.getWeights(),
            uBasis.getFlatKnots(),
            vBasis.getFlatKnots(),
            BSplineKnotAlgorithms.noMultiplicities(),
            BSplineKnotAlgorithms.noMultiplicities(),
            uBasis.getDegree(),
            vBasis.getDegree(),
            surface.isURational(),
            surface.isVRational(),
            uBasis.isPeriodic(),
            vBasis.isPeriodic(),
        );
        result.setPoint(values[0]!);
        result.setFirstDerivativeU(values[1]!);
        result.setFirstDerivativeV(values[2]!);
        return result;
    }

    public static evaluateUpToSecondDerivative(
        surface: _NurbsSurfaceData,
        uParameter: number,
        vParameter: number,
    ): DifferentiableSurface.ValuesUpToSecondDerivative {
        const locatedUParameter = Float64Array.of(uParameter);
        const locatedVParameter = Float64Array.of(vParameter);
        const uBasis = surface.getUBasis();
        const vBasis = surface.getVBasis();
        const uSpan = _NurbsSurfaceEvaluation.locateSpan(uBasis, locatedUParameter);
        const vSpan = _NurbsSurfaceEvaluation.locateSpan(vBasis, locatedVParameter);
        const result = new DifferentiableSurface.ValuesUpToSecondDerivative();
        const values: Vector3Dd[] = BSplineSurfaceAlgorithms.computeUpToSecondDerivative(
            locatedUParameter[0]!,
            locatedVParameter[0]!,
            uSpan,
            vSpan,
            surface.getPoles(),
            surface.getWeights(),
            uBasis.getFlatKnots(),
            vBasis.getFlatKnots(),
            BSplineKnotAlgorithms.noMultiplicities(),
            BSplineKnotAlgorithms.noMultiplicities(),
            uBasis.getDegree(),
            vBasis.getDegree(),
            surface.isURational(),
            surface.isVRational(),
            uBasis.isPeriodic(),
            vBasis.isPeriodic(),
        );
        result.setPoint(values[0]!);
        result.setFirstDerivativeU(values[1]!);
        result.setFirstDerivativeV(values[2]!);
        result.setSecondDerivativeU(values[3]!);
        result.setSecondDerivativeV(values[4]!);
        result.setMixedDerivativeUV(values[5]!);
        return result;
    }

    public static evaluateUpToThirdDerivative(
        surface: _NurbsSurfaceData,
        uParameter: number,
        vParameter: number,
    ): DifferentiableSurface.ValuesUpToThirdDerivative {
        const uBasis = surface.getUBasis();
        const vBasis = surface.getVBasis();
        const result = new DifferentiableSurface.ValuesUpToThirdDerivative();
        const values: Vector3Dd[] = BSplineSurfaceAlgorithms.computeUpToThirdDerivative(
            uParameter,
            vParameter,
            0,
            0,
            surface.getPoles(),
            surface.getWeights(),
            uBasis.getFlatKnots(),
            vBasis.getFlatKnots(),
            BSplineKnotAlgorithms.noMultiplicities(),
            BSplineKnotAlgorithms.noMultiplicities(),
            uBasis.getDegree(),
            vBasis.getDegree(),
            surface.isURational(),
            surface.isVRational(),
            uBasis.isPeriodic(),
            vBasis.isPeriodic(),
        );
        result.setPoint(values[0]!);
        result.setFirstDerivativeU(values[1]!);
        result.setFirstDerivativeV(values[2]!);
        result.setSecondDerivativeU(values[3]!);
        result.setSecondDerivativeV(values[4]!);
        result.setMixedDerivativeUV(values[5]!);
        result.setThirdDerivativeU(values[6]!);
        result.setThirdDerivativeV(values[7]!);
        result.setMixedDerivativeUUV(values[8]!);
        result.setMixedDerivativeUVV(values[9]!);
        return result;
    }

    /** Derivative of order nu in u and nv in v. */
    public static evaluateDerivative(
        surface: _NurbsSurfaceData,
        uParameter: number,
        vParameter: number,
        uDerivativeOrder: number,
        vDerivativeOrder: number,
    ): Vector3Dd {
        const uBasis = surface.getUBasis();
        const vBasis = surface.getVBasis();
        return BSplineSurfaceAlgorithms.computeDerivative(
            uParameter,
            vParameter,
            uDerivativeOrder,
            vDerivativeOrder,
            0,
            0,
            surface.getPoles(),
            surface.getWeights(),
            uBasis.getFlatKnots(),
            vBasis.getFlatKnots(),
            BSplineKnotAlgorithms.noMultiplicities(),
            BSplineKnotAlgorithms.noMultiplicities(),
            uBasis.getDegree(),
            vBasis.getDegree(),
            surface.isURational(),
            surface.isVRational(),
            uBasis.isPeriodic(),
            vBasis.isPeriodic(),
        );
    }

    public static evaluateLocalPoint(
        surface: _NurbsSurfaceData,
        uParameter: number,
        vParameter: number,
        knots: _NurbsSurfaceEvaluation.KnotRectangle,
    ): Vector3Dd {
        const locatedUParameter = Float64Array.of(uParameter);
        const locatedVParameter = Float64Array.of(vParameter);
        const uBasis = surface.getUBasis();
        const vBasis = surface.getVBasis();
        const uSpan = _NurbsSurfaceEvaluation.locateLocalSpan(surface, true, locatedUParameter, knots);
        const vSpan = _NurbsSurfaceEvaluation.locateLocalSpan(surface, false, locatedVParameter, knots);
        return BSplineSurfaceAlgorithms.computePoint(
            locatedUParameter[0]!,
            locatedVParameter[0]!,
            uSpan,
            vSpan,
            surface.getPoles(),
            surface.getWeights(),
            uBasis.getKnots(),
            vBasis.getKnots(),
            uBasis.getMultiplicities(),
            vBasis.getMultiplicities(),
            uBasis.getDegree(),
            vBasis.getDegree(),
            surface.isURational(),
            surface.isVRational(),
            uBasis.isPeriodic(),
            vBasis.isPeriodic(),
        );
    }

    public static evaluateLocalUpToFirstDerivative(
        surface: _NurbsSurfaceData,
        uParameter: number,
        vParameter: number,
        knots: _NurbsSurfaceEvaluation.KnotRectangle,
    ): DifferentiableSurface.ValuesUpToFirstDerivative {
        const locatedUParameter = Float64Array.of(uParameter);
        const locatedVParameter = Float64Array.of(vParameter);
        const uBasis = surface.getUBasis();
        const vBasis = surface.getVBasis();
        const uSpan = _NurbsSurfaceEvaluation.locateLocalSpan(surface, true, locatedUParameter, knots);
        const vSpan = _NurbsSurfaceEvaluation.locateLocalSpan(surface, false, locatedVParameter, knots);
        const result = new DifferentiableSurface.ValuesUpToFirstDerivative();
        const values: Vector3Dd[] = BSplineSurfaceAlgorithms.computeUpToFirstDerivative(
            locatedUParameter[0]!,
            locatedVParameter[0]!,
            uSpan,
            vSpan,
            surface.getPoles(),
            surface.getWeights(),
            uBasis.getKnots(),
            vBasis.getKnots(),
            uBasis.getMultiplicities(),
            vBasis.getMultiplicities(),
            uBasis.getDegree(),
            vBasis.getDegree(),
            surface.isURational(),
            surface.isVRational(),
            uBasis.isPeriodic(),
            vBasis.isPeriodic(),
        );
        result.setPoint(values[0]!);
        result.setFirstDerivativeU(values[1]!);
        result.setFirstDerivativeV(values[2]!);
        return result;
    }

    public static evaluateLocalUpToSecondDerivative(
        surface: _NurbsSurfaceData,
        uParameter: number,
        vParameter: number,
        knots: _NurbsSurfaceEvaluation.KnotRectangle,
    ): DifferentiableSurface.ValuesUpToSecondDerivative {
        const locatedUParameter = Float64Array.of(uParameter);
        const locatedVParameter = Float64Array.of(vParameter);
        const uBasis = surface.getUBasis();
        const vBasis = surface.getVBasis();
        const uSpan = _NurbsSurfaceEvaluation.locateLocalSpan(surface, true, locatedUParameter, knots);
        const vSpan = _NurbsSurfaceEvaluation.locateLocalSpan(surface, false, locatedVParameter, knots);
        const result = new DifferentiableSurface.ValuesUpToSecondDerivative();
        const values: Vector3Dd[] = BSplineSurfaceAlgorithms.computeUpToSecondDerivative(
            locatedUParameter[0]!,
            locatedVParameter[0]!,
            uSpan,
            vSpan,
            surface.getPoles(),
            surface.getWeights(),
            uBasis.getKnots(),
            vBasis.getKnots(),
            uBasis.getMultiplicities(),
            vBasis.getMultiplicities(),
            uBasis.getDegree(),
            vBasis.getDegree(),
            surface.isURational(),
            surface.isVRational(),
            uBasis.isPeriodic(),
            vBasis.isPeriodic(),
        );
        result.setPoint(values[0]!);
        result.setFirstDerivativeU(values[1]!);
        result.setFirstDerivativeV(values[2]!);
        result.setSecondDerivativeU(values[3]!);
        result.setSecondDerivativeV(values[4]!);
        result.setMixedDerivativeUV(values[5]!);
        return result;
    }

    public static evaluateLocalUpToThirdDerivative(
        surface: _NurbsSurfaceData,
        uParameter: number,
        vParameter: number,
        knots: _NurbsSurfaceEvaluation.KnotRectangle,
    ): DifferentiableSurface.ValuesUpToThirdDerivative {
        const locatedUParameter = Float64Array.of(uParameter);
        const locatedVParameter = Float64Array.of(vParameter);
        const uBasis = surface.getUBasis();
        const vBasis = surface.getVBasis();
        const uSpan = _NurbsSurfaceEvaluation.locateLocalSpan(surface, true, locatedUParameter, knots);
        const vSpan = _NurbsSurfaceEvaluation.locateLocalSpan(surface, false, locatedVParameter, knots);
        const result = new DifferentiableSurface.ValuesUpToThirdDerivative();
        const values: Vector3Dd[] = BSplineSurfaceAlgorithms.computeUpToThirdDerivative(
            locatedUParameter[0]!,
            locatedVParameter[0]!,
            uSpan,
            vSpan,
            surface.getPoles(),
            surface.getWeights(),
            uBasis.getKnots(),
            vBasis.getKnots(),
            uBasis.getMultiplicities(),
            vBasis.getMultiplicities(),
            uBasis.getDegree(),
            vBasis.getDegree(),
            surface.isURational(),
            surface.isVRational(),
            uBasis.isPeriodic(),
            vBasis.isPeriodic(),
        );
        result.setPoint(values[0]!);
        result.setFirstDerivativeU(values[1]!);
        result.setFirstDerivativeV(values[2]!);
        result.setSecondDerivativeU(values[3]!);
        result.setSecondDerivativeV(values[4]!);
        result.setMixedDerivativeUV(values[5]!);
        result.setThirdDerivativeU(values[6]!);
        result.setThirdDerivativeV(values[7]!);
        result.setMixedDerivativeUUV(values[8]!);
        result.setMixedDerivativeUVV(values[9]!);
        return result;
    }

    public static evaluateLocalDerivative(
        surface: _NurbsSurfaceData,
        uParameter: number,
        vParameter: number,
        knots: _NurbsSurfaceEvaluation.KnotRectangle,
        uDerivativeOrder: number,
        vDerivativeOrder: number,
    ): Vector3Dd {
        const locatedUParameter = Float64Array.of(uParameter);
        const locatedVParameter = Float64Array.of(vParameter);
        const uBasis = surface.getUBasis();
        const vBasis = surface.getVBasis();
        const uSpan = _NurbsSurfaceEvaluation.locateLocalSpan(surface, true, locatedUParameter, knots);
        const vSpan = _NurbsSurfaceEvaluation.locateLocalSpan(surface, false, locatedVParameter, knots);
        return BSplineSurfaceAlgorithms.computeDerivative(
            locatedUParameter[0]!,
            locatedVParameter[0]!,
            uDerivativeOrder,
            vDerivativeOrder,
            uSpan,
            vSpan,
            surface.getPoles(),
            surface.getWeights(),
            uBasis.getKnots(),
            vBasis.getKnots(),
            uBasis.getMultiplicities(),
            vBasis.getMultiplicities(),
            uBasis.getDegree(),
            vBasis.getDegree(),
            surface.isURational(),
            surface.isVRational(),
            uBasis.isPeriodic(),
            vBasis.isPeriodic(),
        );
    }

    /**
     * The curve of the surface where u, or v, has a value. Its basis is the one of the other parameter.
     * @param checkRational if it is false, the curve of a rational surface is rational also when its weights are equal
     */
    public static extractIsoparametricCurve(
        surface: _NurbsSurfaceData,
        constantU: boolean,
        parameter: number,
        checkRational: boolean,
    ): _NurbsCurveData {
        const basis = surface.getBasis(constantU);
        const curveBasis = surface.getBasis(!constantU);
        const numberOfPoles = surface.getNumberOfPoles(!constantU);
        const poles = RangedArray.filled(1, numberOfPoles, new Vector3Dd());
        const weights = new RangedArrayOfDoubles(1, numberOfPoles);
        BSplineSurfaceAlgorithms.computeIsoparametricCurve(
            parameter,
            constantU,
            surface.getPoles(),
            surface.getWeights(),
            basis.getFlatKnots(),
            BSplineKnotAlgorithms.noMultiplicities(),
            basis.getDegree(),
            basis.isPeriodic(),
            poles,
            weights,
        );
        if (surface.isRational()) {
            return new _NurbsCurveData(
                poles,
                weights,
                curveBasis.getKnots(),
                curveBasis.getMultiplicities(),
                curveBasis.getDegree(),
                curveBasis.isPeriodic(),
                checkRational,
            );
        }
        return new _NurbsCurveData(
            poles,
            curveBasis.getKnots(),
            curveBasis.getMultiplicities(),
            curveBasis.getDegree(),
            curveBasis.isPeriodic(),
        );
    }

    /** Tells if the surface has the same curve at the start and at the end of a parameter. */
    public static isClosed(surface: _NurbsSurfaceData, inUDirection: boolean): boolean {
        const basis = surface.getBasis(inUDirection);
        return (
            basis.isPeriodic() ||
            _NurbsSurfaceEvaluation
                .extractIsoparametricCurve(surface, inUDirection, basis.getFirstParameter(), true)
                .isEqual(
                    _NurbsSurfaceEvaluation.extractIsoparametricCurve(
                        surface,
                        inUDirection,
                        basis.getLastParameter(),
                        true,
                    ),
                    NurbsTolerances.CONFUSION,
                )
        );
    }

    /**
     * Inverse of the maximum length of each derivative: a tolerance in the space, multiplied by it, is one in the parameter.
     */
    public static computeResolution(
        surface: _NurbsSurfaceData,
        uResolution: Float64Array,
        vResolution: Float64Array,
    ): void {
        const uBasis = surface.getUBasis();
        const vBasis = surface.getVBasis();
        BSplineSurfaceParametricTolerance.computeParametricTolerance(
            surface.getPoles(),
            surface.getWeights(),
            uBasis.getKnots(),
            vBasis.getKnots(),
            uBasis.getMultiplicities(),
            vBasis.getMultiplicities(),
            uBasis.getDegree(),
            vBasis.getDegree(),
            surface.isURational(),
            surface.isVRational(),
            uBasis.isPeriodic(),
            vBasis.isPeriodic(),
            1,
            uResolution,
            vResolution,
        );
    }

    /**
     * Index of the flat knot where the interval of the parameter starts. Takes the parameter inside of the domain. The flat knots
     * select the interval of the correct side near of repeated knots.
     */
    private static locateSpan(basis: BSplineBasis, parameter: Float64Array): number {
        const span = Int32Array.of(0);
        const original = parameter[0]!;
        parameter[0] = _NurbsSurfaceEvaluation.normalizeParameter(basis, parameter[0]!);
        BSplineKnotAlgorithms.locateParameter(
            basis.getDegree(),
            basis.getFlatKnots(),
            BSplineKnotAlgorithms.noMultiplicities(),
            original,
            basis.isPeriodic(),
            span,
            parameter,
        );
        return span[0]!;
    }

    /** Index of the knot, inside of the rectangle, where the interval of the parameter starts. */
    private static locateLocalSpan(
        surface: _NurbsSurfaceData,
        inUDirection: boolean,
        parameter: Float64Array,
        knots: _NurbsSurfaceEvaluation.KnotRectangle,
    ): number {
        if (knots.getFirst(inUDirection) === knots.getLast(inUDirection)) {
            throw new InvalidBSplineException("_NurbsSurfaceEvaluation: the interval of knots is empty");
        }
        const basis = surface.getBasis(inUDirection);
        const span = Int32Array.of(0);
        const original = parameter[0]!;
        BSplineKnotAlgorithms.locateParameter(
            basis.getDegree(),
            basis.getKnots(),
            basis.getMultiplicities(),
            original,
            basis.isPeriodic(),
            knots.getFirst(inUDirection),
            knots.getLast(inUDirection),
            span,
            parameter,
        );
        return span[0]!;
    }
}

export namespace _NurbsSurfaceEvaluation {
    /** Interval between two knots for each parameter. */
    export class KnotRectangle {
        private firstU: number;
        private lastU: number;
        private firstV: number;
        private lastV: number;
        public constructor(firstU: number, lastU: number, firstV: number, lastV: number) {
            this.firstU = firstU;
            this.lastU = lastU;
            this.firstV = firstV;
            this.lastV = lastV;
        }

        public getFirst(inUDirection: boolean): number {
            return inUDirection ? this.firstU : this.firstV;
        }

        public getLast(inUDirection: boolean): number {
            return inUDirection ? this.lastU : this.lastV;
        }
    }
}
