import { Double } from "../../../../../../java/lang/Double.js";
import { IndexOutOfBoundsException } from "../../../../../../java/lang/IndexOutOfBoundsException.js";
import { Math as JavaMath } from "../../../../../../java/lang/Math.js";
import { NoSuchElementException } from "../../../../../../java/util/NoSuchElementException.js";
import { RangedArray } from "../../../../common/dataStructures/RangedArray.js";
import { RangedArrayOfDoubles } from "../../../../common/dataStructures/RangedArrayOfDoubles.js";
import { RangedArrayOfInts } from "../../../../common/dataStructures/RangedArrayOfInts.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { BSplineBasis } from "../../../../mathCore/numericalAnalysis/bspline/BSplineBasis.js";
import { BSplineCurveAlgorithms } from "../../../../mathCore/numericalAnalysis/bspline/BSplineCurveAlgorithms.js";
import { BSplineCurveDeformation } from "../../../../mathCore/numericalAnalysis/bspline/BSplineCurveDeformation.js";
import { BSplineCurveDegreeElevation } from "../../../../mathCore/numericalAnalysis/bspline/BSplineCurveDegreeElevation.js";
import { BSplineCurveKnotModification } from "../../../../mathCore/numericalAnalysis/bspline/BSplineCurveKnotModification.js";
import { BSplineKnotAlgorithms } from "../../../../mathCore/numericalAnalysis/bspline/BSplineKnotAlgorithms.js";
import { InvalidBSplineException } from "../../../../mathCore/numericalAnalysis/bspline/InvalidBSplineException.js";
import { InvalidNurbsSegmentException } from "./InvalidNurbsSegmentException.js";
import { NurbsTolerances } from "./NurbsTolerances.js";
import type { _NurbsCurveData } from "./_NurbsCurveData.js";

/**
 * Changes the data of a NURBS curve: other knots, other degree, another origin or a part of the curve, without changing the shape
 * of what remains; and moves poles so that the curve goes through a point.
 *
 * The functions that can leave the curve as it was return false in that case.
 */
export class _NurbsCurveModification {
    /** Throws InvalidBSplineException if the degree is lower than the one of the curve, or too high. */
    public static increaseDegree(curve: _NurbsCurveData, degree: number): boolean {
        const basis = curve.getBasis();
        const oldDegree = basis.getDegree();
        if (degree === oldDegree) {
            return false;
        }
        if (degree < oldDegree || degree > BSplineCurveAlgorithms.getMaximumDegree()) {
            throw new InvalidBSplineException("BSpline curve: IncreaseDegree: bad degree value");
        }

        const numberOfPoles =
            curve.getNumberOfPoles() + (degree - oldDegree) * (basis.getLastKnotIndex() - basis.getFirstKnotIndex());
        const numberOfKnots = BSplineCurveDegreeElevation.increaseDegreeCountKnots(
            oldDegree,
            degree,
            basis.isPeriodic(),
            basis.getMultiplicities(),
        );
        const poles = RangedArray.filled(1, numberOfPoles, new Vector3Dd());
        const weights = _NurbsCurveModification.weightsFor(curve, numberOfPoles);
        const knots = new RangedArrayOfDoubles(1, numberOfKnots);
        const multiplicities = new RangedArrayOfInts(1, numberOfKnots);
        BSplineCurveDegreeElevation.increaseDegree(
            oldDegree,
            degree,
            basis.isPeriodic(),
            curve.getPoles(),
            curve.getWeights(),
            basis.getKnots(),
            basis.getMultiplicities(),
            poles,
            _NurbsCurveModification.weightsArgument(curve, weights),
            knots,
            multiplicities,
        );

        curve.setPolesAndWeights(poles, weights);
        curve.getBasis().assign(knots, multiplicities, degree, basis.isPeriodic());
        return true;
    }

    /**
     * Inserts knots, or increases the multiplicity of the ones that the curve has within the tolerance.
     * @param addMultiplicities the multiplicities are added to the ones that the knots have; otherwise they are the final ones
     */
    public static insertKnots(
        curve: _NurbsCurveData,
        newKnots: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
        tolerance: number,
        addMultiplicities: boolean,
    ): boolean {
        const basis = curve.getBasis();
        const numberOfPoles = new Int32Array(1);
        const numberOfKnots = new Int32Array(1);
        if (
            !BSplineCurveKnotModification.prepareInsertKnots(
                basis.getDegree(),
                basis.isPeriodic(),
                basis.getKnots(),
                basis.getMultiplicities(),
                newKnots,
                newMultiplicities,
                numberOfPoles,
                numberOfKnots,
                tolerance,
                addMultiplicities,
            )
        ) {
            throw new InvalidBSplineException("NurbsCurve.insertKnots");
        }
        if (numberOfPoles[0]! === curve.getNumberOfPoles()) {
            return false;
        }

        const poles = RangedArray.filled(1, numberOfPoles[0]!, new Vector3Dd());
        const weights = _NurbsCurveModification.weightsFor(curve, numberOfPoles[0]!);
        const knots = new RangedArrayOfDoubles(1, numberOfKnots[0]!);
        const multiplicities = new RangedArrayOfInts(1, numberOfKnots[0]!);
        BSplineCurveKnotModification.insertKnots(
            basis.getDegree(),
            basis.isPeriodic(),
            curve.getPoles(),
            curve.getWeights(),
            basis.getKnots(),
            basis.getMultiplicities(),
            newKnots,
            newMultiplicities,
            poles,
            _NurbsCurveModification.weightsArgument(curve, weights),
            knots,
            multiplicities,
            tolerance,
            addMultiplicities,
        );

        curve.setPolesAndWeights(poles, weights);
        curve.getBasis().assign(knots, multiplicities, basis.getDegree(), basis.isPeriodic());
        return true;
    }

    /**
     * Reduces the multiplicity of a knot, and removes it if it is 0, when the curve moves less than the tolerance.
     * @param changed tells if the curve is another one
     * @return false if it was not possible
     */
    public static removeKnot(
        curve: _NurbsCurveData,
        knotIndex: number,
        multiplicity: number,
        tolerance: number,
        changed: boolean[],
    ): boolean {
        changed[0] = false;
        if (multiplicity < 0) {
            return true;
        }

        const basis = curve.getBasis();
        const firstKnot = basis.getFirstKnotIndex();
        const lastKnot = basis.getLastKnotIndex();
        if (
            basis.isPeriodic()
                ? knotIndex < firstKnot || knotIndex > lastKnot
                : knotIndex <= firstKnot || knotIndex >= lastKnot
        ) {
            throw new IndexOutOfBoundsException("BSpline curve: RemoveKnot: index out of range");
        }

        const numberOfRemovals = basis.getMultiplicities().getValue(knotIndex) - multiplicity;
        if (numberOfRemovals <= 0) {
            return true;
        }

        const numberOfPoles = curve.getNumberOfPoles() - numberOfRemovals;
        const numberOfKnots = basis.getKnots().getLength() - (multiplicity === 0 ? 1 : 0);
        const poles = RangedArray.filled(1, numberOfPoles, new Vector3Dd());
        const weights = _NurbsCurveModification.weightsFor(curve, numberOfPoles);
        const knots = new RangedArrayOfDoubles(1, numberOfKnots);
        const multiplicities = new RangedArrayOfInts(1, numberOfKnots);
        if (
            !BSplineCurveKnotModification.removeKnot(
                knotIndex,
                multiplicity,
                basis.getDegree(),
                basis.isPeriodic(),
                curve.getPoles(),
                curve.getWeights(),
                basis.getKnots(),
                basis.getMultiplicities(),
                poles,
                _NurbsCurveModification.weightsArgument(curve, weights),
                knots,
                multiplicities,
                tolerance,
            )
        ) {
            return false;
        }

        curve.setPolesAndWeights(poles, weights);
        curve.getBasis().assign(knots, multiplicities, basis.getDegree(), basis.isPeriodic());
        changed[0] = true;
        return true;
    }

    public static reverse(curve: _NurbsCurveData): void {
        const basis = curve.getBasis();
        const lastPole = basis.isPeriodic()
            ? basis.getFlatKnots().getUpper() - basis.getDegree() - 1
            : curve.getPoles().getUpper();
        const poles = new RangedArray<Vector3Dd>(curve.getPoles());
        BSplineCurveAlgorithms.reverse(poles, lastPole);
        const weights = new RangedArrayOfDoubles();
        if (curve.isRational()) {
            weights.assign(curve.getWeightsArray());
            BSplineCurveAlgorithms.reverse(weights, lastPole);
        }
        curve.setPolesAndWeights(poles, weights);
        curve.getBasis().reverse();
    }

    /** Leaves only the part of the curve between two parameters, not periodic. */
    public static segment(
        curve: _NurbsCurveData,
        firstParameter: number,
        lastParameter: number,
        tolerance: number,
    ): void {
        if (lastParameter < firstParameter) {
            throw new InvalidNurbsSegmentException("NurbsCurve.segment");
        }

        const basis = curve.getBasis();
        const degree = basis.getDegree();
        const wasPeriodic = basis.isPeriodic();

        // define param distance to keep (eap, Apr 18 2002, occ311)
        let length = 0;
        if (wasPeriodic) {
            const period = basis.getLastParameter() - basis.getFirstParameter();
            length = lastParameter - firstParameter;
            if (length - period > NurbsTolerances.PARAMETRIC_CONFUSION) {
                throw new InvalidNurbsSegmentException("NurbsCurve.segment");
            }
            length = Math.min(length, period);
        }

        let newFirstParameter = _NurbsCurveModification.normalize(basis, firstParameter);
        const originalNewLastParameter = _NurbsCurveModification.normalize(basis, lastParameter);
        let newLastParameter = originalNewLastParameter;

        const endParameters = new RangedArrayOfDoubles(1, 2);
        endParameters.setValue(1, Math.min(newFirstParameter, newLastParameter));
        endParameters.setValue(2, Math.max(newFirstParameter, newLastParameter));
        const maximumParameter = Math.max(
            Math.max(Math.abs(newFirstParameter), Math.abs(newLastParameter)),
            Math.max(Math.abs(basis.getFirstParameter()), Math.abs(basis.getLastParameter())),
        );
        const knotTolerance = Math.max(JavaMath.ulp(maximumParameter), tolerance);
        if (!wasPeriodic && Math.abs(basis.getKnots().getLast() - newFirstParameter) <= knotTolerance) {
            throw new InvalidNurbsSegmentException("NurbsCurve.segment: it starts at the end of the curve");
        }
        _NurbsCurveModification.insertKnots(
            curve,
            endParameters,
            RangedArrayOfInts.filled(1, 2, degree),
            knotTolerance,
            false,
        );

        if (wasPeriodic) {
            // set the origin at newFirstParameter
            _NurbsCurveModification.setOrigin(
                curve,
                _NurbsCurveModification.findKnot(basis, firstParameter, knotTolerance),
            );
            if (Math.abs(basis.getLastParameter() - newFirstParameter) <= knotTolerance) {
                // the same point at the end of the period
                newFirstParameter = basis.getFirstParameter();
            }
            _NurbsCurveModification.setNotPeriodic(curve);
            newLastParameter = newFirstParameter + length;
        }

        const firstKnot = _NurbsCurveModification.findKnot(basis, newFirstParameter, knotTolerance);
        const lastKnot = _NurbsCurveModification.findKnot(basis, newLastParameter, knotTolerance, firstKnot);
        _NurbsCurveModification.completeMultiplicity(curve, firstKnot);
        _NurbsCurveModification.completeMultiplicity(curve, lastKnot);

        // The knots of a periodic curve return to the period of firstParameter
        const shift = length > 0 ? newFirstParameter - firstParameter : length;
        const numberOfKnots = lastKnot - firstKnot + 1;
        const knots = new RangedArrayOfDoubles(1, numberOfKnots);
        const multiplicities = new RangedArrayOfInts(1, numberOfKnots);
        for (let knotIndex = 1; knotIndex <= numberOfKnots; knotIndex++) {
            knots.setValue(knotIndex, basis.getKnots().getValue(firstKnot + knotIndex - 1) - shift);
            multiplicities.setValue(knotIndex, basis.getMultiplicities().getValue(firstKnot + knotIndex - 1));
        }
        multiplicities.setValue(1, degree + 1);
        multiplicities.setValue(numberOfKnots, degree + 1);
        if (wasPeriodic) {
            knots.setValue(1, firstParameter);
            if (originalNewLastParameter < lastParameter) {
                knots.setValue(numberOfKnots, firstParameter + length);
            }
        }

        const firstPole =
            BSplineKnotAlgorithms.getPoleIndex(degree, firstKnot, basis.isPeriodic(), basis.getMultiplicities()) + 1;
        const lastPole = Math.min(
            BSplineKnotAlgorithms.getPoleIndex(degree, lastKnot, basis.isPeriodic(), basis.getMultiplicities()) + 1,
            curve.getNumberOfPoles(),
        );
        const numberOfPoles = lastPole - firstPole + 1;
        const poles = RangedArray.filled(1, numberOfPoles, new Vector3Dd());
        const weights = _NurbsCurveModification.weightsFor(curve, numberOfPoles);
        for (let poleIndex = 1; poleIndex <= numberOfPoles; poleIndex++) {
            poles.setValue(poleIndex, curve.getPoles().getValue(firstPole + poleIndex - 1));
            if (curve.isRational()) {
                weights.setValue(poleIndex, curve.getWeightsArray().getValue(firstPole + poleIndex - 1));
            }
        }

        curve.setPolesAndWeights(poles, weights);
        curve.getBasis().assign(knots, multiplicities, degree, basis.isPeriodic());
    }

    public static setPeriodic(curve: _NurbsCurveData): void {
        curve.getBasis().makePeriodic();
        const numberOfPoles = curve.getBasis().getNumberOfFunctions();
        const poles = new RangedArray<Vector3Dd>(curve.getPoles());
        poles.resize(1, numberOfPoles, true);
        const weights = new RangedArrayOfDoubles();
        if (curve.isRational()) {
            weights.assign(curve.getWeightsArray());
            weights.resize(1, numberOfPoles, true);
        }
        curve.setPolesAndWeights(poles, weights);
    }

    public static setNotPeriodic(curve: _NurbsCurveData): boolean {
        const basis = curve.getBasis();
        if (!basis.isPeriodic()) {
            return false;
        }

        const numberOfKnots = new Int32Array(1);
        const numberOfPoles = new Int32Array(1);
        BSplineCurveKnotModification.prepareUnperiodize(
            basis.getDegree(),
            basis.getMultiplicities(),
            numberOfKnots,
            numberOfPoles,
        );
        const poles = RangedArray.filled(1, numberOfPoles[0]!, new Vector3Dd());
        const weights = _NurbsCurveModification.weightsFor(curve, numberOfPoles[0]!);
        const knots = new RangedArrayOfDoubles(1, numberOfKnots[0]!);
        const multiplicities = new RangedArrayOfInts(1, numberOfKnots[0]!);
        BSplineCurveKnotModification.unperiodize(
            basis.getDegree(),
            basis.getMultiplicities(),
            basis.getKnots(),
            curve.getPoles(),
            curve.getWeights(),
            multiplicities,
            knots,
            poles,
            _NurbsCurveModification.weightsArgument(curve, weights),
        );

        curve.setPolesAndWeights(poles, weights);
        curve.getBasis().assign(knots, multiplicities, basis.getDegree(), false);
        return true;
    }

    /** Makes a periodic curve start at another one of its knots. */
    public static setOrigin(curve: _NurbsCurveData, knotIndex: number): void;

    /** Makes a periodic curve start at a parameter, where it inserts a knot if there is none within the tolerance. */
    public static setOrigin(curve: _NurbsCurveData, parameter: number, tolerance: number): boolean;
    public static setOrigin(...args: unknown[]): void | boolean {
        if (args.length === 2) {
            return _NurbsCurveModification.setOriginOfKnot(...(args as [curve: _NurbsCurveData, knotIndex: number]));
        }
        return _NurbsCurveModification.setOriginOfParameter(
            ...(args as [curve: _NurbsCurveData, parameter: number, tolerance: number]),
        );
    }

    private static setOriginOfKnot(curve: _NurbsCurveData, knotIndex: number): void {
        const firstPole = curve.getBasis().moveOrigin(knotIndex);
        const numberOfPoles = curve.getNumberOfPoles();
        const poles = RangedArray.filled(1, numberOfPoles, new Vector3Dd());
        const weights = _NurbsCurveModification.weightsFor(curve, numberOfPoles);
        for (let newPoleIndex = 1; newPoleIndex <= numberOfPoles; newPoleIndex++) {
            const poleIndex = ((firstPole + newPoleIndex - 2) % numberOfPoles) + 1;
            poles.setValue(newPoleIndex, curve.getPoles().getValue(poleIndex));
            if (curve.isRational()) {
                weights.setValue(newPoleIndex, curve.getWeightsArray().getValue(poleIndex));
            }
        }
        curve.setPolesAndWeights(poles, weights);
    }

    private static setOriginOfParameter(curve: _NurbsCurveData, parameter: number, tolerance: number): boolean {
        const basis = curve.getBasis();
        if (!basis.isPeriodic()) {
            throw new NoSuchElementException("NurbsCurve.setOrigin");
        }

        let firstParameter = basis.getFirstParameter();
        let lastParameter = basis.getLastParameter();
        const period = lastParameter - firstParameter;
        let parameterInPeriod = parameter;
        while (tolerance < firstParameter - parameterInPeriod) {
            parameterInPeriod += period;
        }
        while (tolerance > lastParameter - parameterInPeriod) {
            parameterInPeriod -= period;
        }

        let changed = false;
        if (Math.abs(parameter - parameterInPeriod) > tolerance) {
            // Reparametrize the curve
            const delta = parameter - parameterInPeriod;
            firstParameter += delta;
            lastParameter += delta;
            curve.getBasis().translate(delta);
            changed = true;
        }
        // For periodic curve, first and last represent the same point
        if (Math.abs(parameter - firstParameter) < tolerance || Math.abs(parameter - lastParameter) < tolerance) {
            return changed;
        }

        let nearestKnot = 0;
        let nearestDistance = Double.MAX_VALUE;
        for (let knotIndex = 1; knotIndex <= basis.getKnots().getLength(); knotIndex++) {
            const knotDistance = basis.getKnots().getValue(knotIndex) - parameter;
            if (Math.abs(knotDistance) < Math.abs(nearestDistance)) {
                nearestKnot = knotIndex;
                nearestDistance = knotDistance;
            }
        }
        if (Math.abs(nearestDistance) > tolerance) {
            _NurbsCurveModification.insertKnots(
                curve,
                RangedArrayOfDoubles.filled(1, 1, parameter),
                RangedArrayOfInts.filled(1, 1, 1),
                0.0,
                true,
            );
            if (nearestDistance < 0) {
                nearestKnot++;
            }
        }
        _NurbsCurveModification.setOrigin(curve, nearestKnot);
        return true;
    }

    /**
     * Moves the point at u by a displacement, changing only the poles between two of them. The indices of the first and the last
     * poles that change are 0 if it was not possible.
     */
    public static movePoint(
        curve: _NurbsCurveData,
        parameter: number,
        displacement: Vector3Dd,
        firstPole: number,
        lastPole: number,
        firstModifiedPole: Int32Array,
        lastModifiedPole: Int32Array,
    ): boolean {
        const numberOfPoles = curve.getNumberOfPoles();
        if (
            firstPole < 1 ||
            firstPole > numberOfPoles ||
            lastPole < 1 ||
            lastPole > numberOfPoles ||
            firstPole > lastPole
        ) {
            throw new IndexOutOfBoundsException("BSpline curve: MovePoint: Index and #pole mismatch");
        }
        const basis = curve.getBasis();
        let normalizedParameter = parameter;
        normalizedParameter = basis.normalizeParameter(normalizedParameter);
        const poles = RangedArray.filled(1, numberOfPoles, new Vector3Dd());
        BSplineCurveDeformation.movePoint(
            normalizedParameter,
            displacement,
            firstPole,
            lastPole,
            basis.getDegree(),
            curve.getPoles(),
            curve.getWeights(),
            basis.getFlatKnots(),
            firstModifiedPole,
            lastModifiedPole,
            poles,
        );
        if (firstModifiedPole[0]! === 0) {
            return false;
        }
        curve.setPoles(poles);
        return true;
    }

    /**
     * Moves the point at u by a displacement, and changes the derivative there. The conditions are the number of derivatives that
     * do not change at each end, from -1.
     */
    public static movePointAndTangent(
        curve: _NurbsCurveData,
        parameter: number,
        displacement: Vector3Dd,
        derivativeChange: Vector3Dd,
        tolerance: number,
        startingCondition: number,
        endingCondition: number,
        errorStatus: Int32Array,
    ): boolean {
        const basis = curve.getBasis();
        const poles = RangedArray.filled(1, curve.getNumberOfPoles(), new Vector3Dd());
        errorStatus[0] = BSplineCurveDeformation.movePointAndTangent(
            parameter,
            displacement,
            derivativeChange,
            tolerance,
            basis.getDegree(),
            startingCondition,
            endingCondition,
            curve.getPoles(),
            curve.getWeights(),
            basis.getFlatKnots(),
            poles,
        );
        if (errorStatus[0]! !== 0) {
            return false;
        }
        curve.setPoles(poles);
        return true;
    }

    /** Array for the weights of the poles that an algorithm computes; empty if the curve is not rational. */
    private static weightsFor(curve: _NurbsCurveData, numberOfPoles: number): RangedArrayOfDoubles {
        return curve.isRational() ? new RangedArrayOfDoubles(1, numberOfPoles) : new RangedArrayOfDoubles();
    }

    /** The argument of the algorithms for an array made by weightsFor. */
    private static weightsArgument(curve: _NurbsCurveData, weights: RangedArrayOfDoubles): RangedArrayOfDoubles | null {
        return curve.isRational() ? weights : BSplineCurveAlgorithms.noWeights();
    }

    /** Knot where the interval of the parameter starts, or the next one if it is equal within the tolerance. It is always after the taken one. */
    private static findKnot(basis: BSplineBasis, parameter: number, tolerance: number, takenKnot = -1): number {
        const knots = basis.getKnots();
        const knotIndex = Int32Array.of(0);
        const newParameter = new Float64Array(1);
        BSplineKnotAlgorithms.locateParameter(
            basis.getDegree(),
            knots,
            basis.getMultiplicities(),
            parameter,
            basis.isPeriodic(),
            knots.getLower(),
            knots.getUpper(),
            knotIndex,
            newParameter,
        );
        return Math.max(
            Math.abs(knots.getValue(knotIndex[0]! + 1) - newParameter[0]!) <= tolerance
                ? knotIndex[0]! + 1
                : knotIndex[0]!,
            takenKnot + 1,
        );
    }

    /** The parameter inside of the domain, or at the knot that it touches. */
    private static normalize(basis: BSplineBasis, parameter: number): number {
        const knots = basis.getKnots();
        const knotIndex = Int32Array.of(0);
        const newParameter = new Float64Array(1);
        BSplineKnotAlgorithms.locateParameter(
            basis.getDegree(),
            knots,
            basis.getMultiplicities(),
            parameter,
            basis.isPeriodic(),
            knots.getLower(),
            knots.getUpper(),
            knotIndex,
            newParameter,
        );
        return newParameter[0]!;
    }

    /** Makes the multiplicity of a knot equal to the degree, if it is lower. */
    private static completeMultiplicity(curve: _NurbsCurveData, knotIndex: number): void {
        const basis = curve.getBasis();
        const missing = basis.getDegree() - basis.getMultiplicities().getValue(knotIndex);
        if (missing > 0) {
            _NurbsCurveModification.insertKnots(
                curve,
                RangedArrayOfDoubles.filled(1, 1, basis.getKnots().getValue(knotIndex)),
                RangedArrayOfInts.filled(1, 1, missing),
                JavaMath.ulp(1),
                true,
            );
        }
    }
}
