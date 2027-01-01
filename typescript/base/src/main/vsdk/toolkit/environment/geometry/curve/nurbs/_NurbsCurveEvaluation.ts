import { RangedArray } from "../../../../common/dataStructures/RangedArray.js";
import { RangedArrayOfDoubles } from "../../../../common/dataStructures/RangedArrayOfDoubles.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { BSplineBasis } from "../../../../mathCore/numericalAnalysis/bspline/BSplineBasis.js";
import { BSplineCurveAlgorithms } from "../../../../mathCore/numericalAnalysis/bspline/BSplineCurveAlgorithms.js";
import { BSplineCurveKnotModification } from "../../../../mathCore/numericalAnalysis/bspline/BSplineCurveKnotModification.js";
import { BSplineCurveParametricTolerance } from "../../../../mathCore/numericalAnalysis/bspline/BSplineCurveParametricTolerance.js";
import { BSplineKnotAlgorithms } from "../../../../mathCore/numericalAnalysis/bspline/BSplineKnotAlgorithms.js";
import { InvalidBSplineException } from "../../../../mathCore/numericalAnalysis/bspline/InvalidBSplineException.js";
import { PeriodicParameter } from "../../../../mathCore/numerics/PeriodicParameter.js";
import { DifferentiableCurve } from "./DifferentiableCurve.js";
import { NurbsTolerances } from "./NurbsTolerances.js";
import type { _NurbsCurveData } from "./_NurbsCurveData.js";

/**
 * Answers questions about a NURBS curve from its data: points, derivatives and continuity. It does not change the data.
 *
 * The functions named `local` use the polynomial of the interval between two given knots, also at its ends and outside of it:
 * at a knot, the derivatives of each side can be different.
 */
export class _NurbsCurveEvaluation {
    public static evaluatePoint(curve: _NurbsCurveData, parameter: number): Vector3Dd {
        const locatedParameter = Float64Array.of(parameter);
        const basis = curve.getBasis();
        const span = _NurbsCurveEvaluation.locateSpan(basis, locatedParameter);
        return BSplineCurveAlgorithms.computePoint(
            locatedParameter[0]!,
            span,
            basis.getDegree(),
            basis.isPeriodic(),
            curve.getPoles(),
            curve.getWeights(),
            basis.getFlatKnots(),
            BSplineKnotAlgorithms.noMultiplicities(),
        );
    }

    public static evaluateUpToFirstDerivative(
        curve: _NurbsCurveData,
        parameter: number,
    ): DifferentiableCurve.ValuesUpToFirstDerivative {
        const locatedParameter = Float64Array.of(parameter);
        const basis = curve.getBasis();
        const span = _NurbsCurveEvaluation.locateSpan(basis, locatedParameter);
        const result = new DifferentiableCurve.ValuesUpToFirstDerivative();
        const values: Vector3Dd[] = BSplineCurveAlgorithms.computeUpToFirstDerivative(
            locatedParameter[0]!,
            span,
            basis.getDegree(),
            basis.isPeriodic(),
            curve.getPoles(),
            curve.getWeights(),
            basis.getFlatKnots(),
            BSplineKnotAlgorithms.noMultiplicities(),
        );
        result.setPoint(values[0]!);
        result.setFirstDerivative(values[1]!);
        return result;
    }

    public static evaluateUpToSecondDerivative(
        curve: _NurbsCurveData,
        parameter: number,
    ): DifferentiableCurve.ValuesUpToSecondDerivative {
        const locatedParameter = Float64Array.of(parameter);
        const basis = curve.getBasis();
        const span = _NurbsCurveEvaluation.locateSpan(basis, locatedParameter);
        const result = new DifferentiableCurve.ValuesUpToSecondDerivative();
        const values: Vector3Dd[] = BSplineCurveAlgorithms.computeUpToSecondDerivative(
            locatedParameter[0]!,
            span,
            basis.getDegree(),
            basis.isPeriodic(),
            curve.getPoles(),
            curve.getWeights(),
            basis.getFlatKnots(),
            BSplineKnotAlgorithms.noMultiplicities(),
        );
        result.setPoint(values[0]!);
        result.setFirstDerivative(values[1]!);
        result.setSecondDerivative(values[2]!);
        return result;
    }

    public static evaluateUpToThirdDerivative(
        curve: _NurbsCurveData,
        parameter: number,
    ): DifferentiableCurve.ValuesUpToThirdDerivative {
        const locatedParameter = Float64Array.of(parameter);
        const basis = curve.getBasis();
        const span = _NurbsCurveEvaluation.locateSpan(basis, locatedParameter);
        const result = new DifferentiableCurve.ValuesUpToThirdDerivative();
        const values: Vector3Dd[] = BSplineCurveAlgorithms.computeUpToThirdDerivative(
            locatedParameter[0]!,
            span,
            basis.getDegree(),
            basis.isPeriodic(),
            curve.getPoles(),
            curve.getWeights(),
            basis.getFlatKnots(),
            BSplineKnotAlgorithms.noMultiplicities(),
        );
        result.setPoint(values[0]!);
        result.setFirstDerivative(values[1]!);
        result.setSecondDerivative(values[2]!);
        result.setThirdDerivative(values[3]!);
        return result;
    }

    /** Derivative of order n, that is 1 or more. */
    public static evaluateDerivative(curve: _NurbsCurveData, parameter: number, derivativeOrder: number): Vector3Dd {
        const basis = curve.getBasis();
        return BSplineCurveAlgorithms.computeDerivative(
            parameter,
            derivativeOrder,
            0,
            basis.getDegree(),
            basis.isPeriodic(),
            curve.getPoles(),
            curve.getWeights(),
            basis.getFlatKnots(),
            BSplineKnotAlgorithms.noMultiplicities(),
        );
    }

    public static evaluateLocalPoint(
        curve: _NurbsCurveData,
        parameter: number,
        firstKnot: number,
        lastKnot: number,
    ): Vector3Dd {
        const locatedParameter = Float64Array.of(parameter);
        const basis = curve.getBasis();
        const span = _NurbsCurveEvaluation.locateLocalSpan(basis, locatedParameter, firstKnot, lastKnot);
        return BSplineCurveAlgorithms.computePoint(
            locatedParameter[0]!,
            span,
            basis.getDegree(),
            basis.isPeriodic(),
            curve.getPoles(),
            curve.getWeights(),
            basis.getKnots(),
            basis.getMultiplicities(),
        );
    }

    public static evaluateLocalUpToFirstDerivative(
        curve: _NurbsCurveData,
        parameter: number,
        firstKnot: number,
        lastKnot: number,
    ): DifferentiableCurve.ValuesUpToFirstDerivative {
        const locatedParameter = Float64Array.of(parameter);
        const basis = curve.getBasis();
        const span = _NurbsCurveEvaluation.locateLocalSpan(basis, locatedParameter, firstKnot, lastKnot);
        const result = new DifferentiableCurve.ValuesUpToFirstDerivative();
        const values: Vector3Dd[] = BSplineCurveAlgorithms.computeUpToFirstDerivative(
            locatedParameter[0]!,
            span,
            basis.getDegree(),
            basis.isPeriodic(),
            curve.getPoles(),
            curve.getWeights(),
            basis.getKnots(),
            basis.getMultiplicities(),
        );
        result.setPoint(values[0]!);
        result.setFirstDerivative(values[1]!);
        return result;
    }

    public static evaluateLocalUpToSecondDerivative(
        curve: _NurbsCurveData,
        parameter: number,
        firstKnot: number,
        lastKnot: number,
    ): DifferentiableCurve.ValuesUpToSecondDerivative {
        const locatedParameter = Float64Array.of(parameter);
        const basis = curve.getBasis();
        const span = _NurbsCurveEvaluation.locateLocalSpan(basis, locatedParameter, firstKnot, lastKnot);
        const result = new DifferentiableCurve.ValuesUpToSecondDerivative();
        const values: Vector3Dd[] = BSplineCurveAlgorithms.computeUpToSecondDerivative(
            locatedParameter[0]!,
            span,
            basis.getDegree(),
            basis.isPeriodic(),
            curve.getPoles(),
            curve.getWeights(),
            basis.getKnots(),
            basis.getMultiplicities(),
        );
        result.setPoint(values[0]!);
        result.setFirstDerivative(values[1]!);
        result.setSecondDerivative(values[2]!);
        return result;
    }

    public static evaluateLocalUpToThirdDerivative(
        curve: _NurbsCurveData,
        parameter: number,
        firstKnot: number,
        lastKnot: number,
    ): DifferentiableCurve.ValuesUpToThirdDerivative {
        const locatedParameter = Float64Array.of(parameter);
        const basis = curve.getBasis();
        const span = _NurbsCurveEvaluation.locateLocalSpan(basis, locatedParameter, firstKnot, lastKnot);
        const result = new DifferentiableCurve.ValuesUpToThirdDerivative();
        const values: Vector3Dd[] = BSplineCurveAlgorithms.computeUpToThirdDerivative(
            locatedParameter[0]!,
            span,
            basis.getDegree(),
            basis.isPeriodic(),
            curve.getPoles(),
            curve.getWeights(),
            basis.getKnots(),
            basis.getMultiplicities(),
        );
        result.setPoint(values[0]!);
        result.setFirstDerivative(values[1]!);
        result.setSecondDerivative(values[2]!);
        result.setThirdDerivative(values[3]!);
        return result;
    }

    public static evaluateLocalDerivative(
        curve: _NurbsCurveData,
        parameter: number,
        firstKnot: number,
        lastKnot: number,
        derivativeOrder: number,
    ): Vector3Dd {
        const locatedParameter = Float64Array.of(parameter);
        const basis = curve.getBasis();
        const span = _NurbsCurveEvaluation.locateLocalSpan(basis, locatedParameter, firstKnot, lastKnot);
        return BSplineCurveAlgorithms.computeDerivative(
            locatedParameter[0]!,
            derivativeOrder,
            span,
            basis.getDegree(),
            basis.isPeriodic(),
            curve.getPoles(),
            curve.getWeights(),
            basis.getKnots(),
            basis.getMultiplicities(),
        );
    }

    /**
     * Tells if the direction of the tangent changes less than an angle at the knots between two parameters. The interval of a
     * periodic curve can cross its origin.
     */
    public static isTangentContinuous(
        curve: _NurbsCurveData,
        firstParameter: number,
        lastParameter: number,
        angularTolerance: number,
    ): boolean {
        const basis = curve.getBasis();
        if (basis.hasContinuityOrder(1)) {
            return true;
        }

        const domainFirst = basis.getFirstParameter();
        const domainLast = basis.getLastParameter();
        const periodic = basis.isPeriodic();
        const wholePeriod =
            periodic &&
            _NurbsCurveEvaluation.isDifferenceNotLess(lastParameter, firstParameter, domainLast, domainFirst);
        const normalizedFirstParameter = periodic
            ? PeriodicParameter.getInPeriod(firstParameter, domainFirst, domainLast)
            : firstParameter;
        const normalizedLastParameter = periodic
            ? PeriodicParameter.getInPeriod(lastParameter, domainFirst, domainLast)
            : lastParameter;
        const wrapped = periodic && normalizedFirstParameter > normalizedLastParameter;
        const firstKnot = basis.getFirstKnotIndex();
        const lastKnot = basis.getLastKnotIndex();

        for (let knotIndex = firstKnot + 1; knotIndex <= lastKnot - 1; knotIndex++) {
            const knot = basis.getKnots().getValue(knotIndex);

            // A translated periodic interval covers one arc or both sides of the seam.
            if (
                !wholePeriod &&
                (wrapped
                    ? knot < normalizedFirstParameter && knot > normalizedLastParameter
                    : knot < normalizedFirstParameter || knot > normalizedLastParameter)
            ) {
                continue;
            }
            if (
                basis.getMultiplicities().getValue(knotIndex) >= basis.getDegree() &&
                _NurbsCurveEvaluation.isTangentBreak(
                    _NurbsCurveEvaluation
                        .evaluateLocalUpToFirstDerivative(curve, knot, knotIndex - 1, knotIndex)
                        .getFirstDerivative(),
                    _NurbsCurveEvaluation
                        .evaluateLocalUpToFirstDerivative(curve, knot, knotIndex, knotIndex + 1)
                        .getFirstDerivative(),
                    angularTolerance,
                )
            ) {
                return false;
            }
        }

        if (
            !periodic ||
            (!wholePeriod &&
                !wrapped &&
                normalizedFirstParameter !== domainFirst &&
                normalizedLastParameter !== domainFirst &&
                normalizedFirstParameter !== domainLast &&
                normalizedLastParameter !== domainLast)
        ) {
            return true;
        }

        // Compare the actual one-sided derivatives at the periodic seam.
        return !_NurbsCurveEvaluation.isTangentBreak(
            _NurbsCurveEvaluation
                .evaluateLocalUpToFirstDerivative(curve, domainFirst, firstKnot, firstKnot + 1)
                .getFirstDerivative(),
            _NurbsCurveEvaluation
                .evaluateLocalUpToFirstDerivative(curve, domainLast, lastKnot - 1, lastKnot)
                .getFirstDerivative(),
            angularTolerance,
        );
    }

    /** Inverse of the maximum length of the derivative: a tolerance in the space, multiplied by it, is one in the parameter. */
    public static computeResolution(curve: _NurbsCurveData): number {
        const basis = curve.getBasis();
        const poles = curve.getPoles();
        if (!basis.isPeriodic()) {
            return BSplineCurveParametricTolerance.computeParametricTolerance(
                poles,
                curve.getWeights(),
                poles.getLength(),
                basis.getFlatKnots(),
                basis.getDegree(),
                1,
            );
        }

        const numberOfKnots = new Int32Array(1);
        const numberOfPoles = new Int32Array(1);
        BSplineCurveKnotModification.prepareUnperiodize(
            basis.getDegree(),
            basis.getMultiplicities(),
            numberOfKnots,
            numberOfPoles,
        );
        const newPoles = RangedArray.filled(1, numberOfPoles[0]!, new Vector3Dd());
        const newWeights = new RangedArrayOfDoubles(1, numberOfPoles[0]!);
        for (let poleIndex = 1; poleIndex <= numberOfPoles[0]!; poleIndex++) {
            const sourcePoleIndex = ((poleIndex - 1) % poles.getLength()) + 1;
            newPoles.setValue(poleIndex, poles.getValue(sourcePoleIndex));
            newWeights.setValue(poleIndex, curve.getWeightsArray().getValue(sourcePoleIndex));
        }
        return BSplineCurveParametricTolerance.computeParametricTolerance(
            newPoles,
            curve.isRational() ? newWeights : BSplineCurveAlgorithms.noWeights(),
            newPoles.getLength(),
            basis.getFlatKnots(),
            basis.getDegree(),
            1,
        );
    }

    /** Index of the flat knot where the interval of the parameter starts. Takes the parameter inside of the domain. */
    private static locateSpan(basis: BSplineBasis, parameter: Float64Array): number {
        const span = Int32Array.of(0);
        const original = parameter[0]!;
        parameter[0] = basis.normalizeParameter(parameter[0]!);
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

    /** Index of the knot, between the two given ones, where the interval of the parameter starts. */
    private static locateLocalSpan(
        basis: BSplineBasis,
        parameter: Float64Array,
        firstKnot: number,
        lastKnot: number,
    ): number {
        if (firstKnot === lastKnot) {
            throw new InvalidBSplineException("_NurbsCurveEvaluation: the interval of knots is empty");
        }
        const span = Int32Array.of(0);
        const original = parameter[0]!;
        BSplineKnotAlgorithms.locateParameter(
            basis.getDegree(),
            basis.getKnots(),
            basis.getMultiplicities(),
            original,
            basis.isPeriodic(),
            firstKnot,
            lastKnot,
            span,
            parameter,
        );
        return span[0]!;
    }

    /** Tells if a vector has no direction, or both have different ones. It is false when they have coordinates that are not numbers. */
    private static isTangentBreak(
        firstTangent: Vector3Dd,
        secondTangent: Vector3Dd,
        angularTolerance: number,
    ): boolean {
        return (
            firstTangent.lengthSquared() <= NurbsTolerances.RESOLUTION ||
            secondTangent.lengthSquared() <= NurbsTolerances.RESOLUTION ||
            Math.abs(firstTangent.angle(secondTangent)) > angularTolerance
        );
    }

    /** Tells if the exact value of (last - first) is not less than the one of (otherLast - otherFirst). */
    private static isDifferenceNotLess(last: number, first: number, otherLast: number, otherFirst: number): boolean {
        const difference = last - first;
        const otherDifference = otherLast - otherFirst;
        if (difference === otherDifference) {
            return (
                _NurbsCurveEvaluation.getSubtractionError(last, first, difference) >=
                _NurbsCurveEvaluation.getSubtractionError(otherLast, otherFirst, otherDifference)
            );
        }
        return difference > otherDifference;
    }

    /** What has to be added to the rounded difference to have the exact one. */
    private static getSubtractionError(minuend: number, subtrahend: number, difference: number): number {
        const roundedSubtrahend = minuend - difference;
        const roundedMinuend = difference + roundedSubtrahend;
        return minuend - roundedMinuend + (roundedSubtrahend - subtrahend);
    }
}
