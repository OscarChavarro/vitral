import { IndexOutOfBoundsException } from "../../../../../../java/lang/IndexOutOfBoundsException.js";
import { Math as JavaMath } from "../../../../../../java/lang/Math.js";
import { RangedArray } from "../../../../common/dataStructures/RangedArray.js";
import { RangedArrayOfDoubles } from "../../../../common/dataStructures/RangedArrayOfDoubles.js";
import type { RangedArrayOfInts } from "../../../../common/dataStructures/RangedArrayOfInts.js";
import type { Matrix4x4d } from "../../../../mathCore/linealAlgebra/Matrix4x4d.js";
import type { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { BSplineBasis } from "../../../../mathCore/numericalAnalysis/bspline/BSplineBasis.js";
import { InvalidBSplineException } from "../../../../mathCore/numericalAnalysis/bspline/InvalidBSplineException.js";
import { UnitWeights } from "../../../../mathCore/numericalAnalysis/bspline/UnitWeights.js";
import { NurbsTolerances } from "./NurbsTolerances.js";

/**
 * What defines a NURBS curve, and nothing else: a basis, a pole for each function of the basis and a weight for each pole.
 *
 * The point of the curve at u is sum(Ni(u) * wi * Pi) / sum(Ni(u) * wi). When all the weights are equal the curve is not
 * rational, and the divisor is constant. This class only keeps the data consistent; _NurbsCurveEvaluation answers questions
 * about the curve, and _NurbsCurveModification changes its basis without changing its shape.
 *
 * The arrays start at 1.
 */
export class _NurbsCurveData {
    private readonly basis: BSplineBasis;
    private readonly poles: RangedArray<Vector3Dd>;
    /** All of them are 1, in memory of UnitWeights, if the curve is not rational. */
    private readonly weightsArray: RangedArrayOfDoubles;
    private rational = false;

    /** Without weights. Throws InvalidBSplineException if the data do not define a curve. */
    public constructor(
        poles: RangedArray<Vector3Dd>,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        degree: number,
        periodic: boolean,
    );

    /**
     * Throws InvalidBSplineException if the data do not define a curve.
     * @param checkRational if it is false, the curve is rational also when all the weights are equal
     */
    public constructor(
        poles: RangedArray<Vector3Dd>,
        weights: RangedArrayOfDoubles,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        degree: number,
        periodic: boolean,
        checkRational: boolean,
    );
    public constructor(other: _NurbsCurveData);
    public constructor(...args: unknown[]) {
        if (args.length === 1) {
            const [other] = args as [other: _NurbsCurveData];
            this.basis = new BSplineBasis(other.basis);
            this.poles = new RangedArray(other.poles);
            this.weightsArray = other.rational
                ? new RangedArrayOfDoubles(other.weightsArray)
                : UnitWeights.forCurve(other.poles.getLength());
            this.rational = other.rational;
            return;
        }

        const hasWeights = args.length === 7;
        const [poles, knots, multiplicities, degree, periodic] = (
            hasWeights ? [args[0], ...args.slice(2, 6)] : args
        ) as [
            poles: RangedArray<Vector3Dd>,
            knots: RangedArrayOfDoubles,
            multiplicities: RangedArrayOfInts,
            degree: number,
            periodic: boolean,
        ];
        this.basis = new BSplineBasis(knots, multiplicities, degree, periodic);
        this.weightsArray = UnitWeights.forCurve(poles.getLength());
        if (poles.getLength() < 2) {
            throw new InvalidBSplineException("BSpline curve: at least 2 poles required");
        }
        if (poles.getLength() !== this.basis.getNumberOfFunctions()) {
            throw new InvalidBSplineException("BSpline curve: # Poles and degree mismatch");
        }
        this.poles = new RangedArray(1, poles.getLength());
        this.poles.copyValues(poles);
        if (hasWeights) {
            const weights = args[1] as RangedArrayOfDoubles;
            const checkRational = args[6] as boolean;
            if (weights.getLength() !== poles.getLength()) {
                throw new InvalidBSplineException("NurbsCurve: Weights and Poles array size mismatch");
            }
            for (let weightIndex = weights.getLower(); weightIndex <= weights.getUpper(); weightIndex++) {
                if (weights.getValue(weightIndex) <= NurbsTolerances.RESOLUTION) {
                    throw new InvalidBSplineException("NurbsCurve: Weights values too small");
                }
            }
            this.rational = !checkRational || _NurbsCurveData.isRationalWeights(weights);
            if (this.rational) {
                const ownWeights = new RangedArrayOfDoubles(1, weights.getLength());
                ownWeights.copyValues(weights);
                this.weightsArray.move(ownWeights);
            }
        }
    }

    public getBasis(): BSplineBasis {
        return this.basis;
    }

    public getPoles(): RangedArray<Vector3Dd> {
        return this.poles;
    }

    public getNumberOfPoles(): number {
        return this.poles.getLength();
    }

    /** The array of weights, also when the curve is not rational: then all of them are 1. */
    public getWeightsArray(): RangedArrayOfDoubles {
        return this.weightsArray;
    }

    /** The array of weights, or null when the curve is not rational. */
    public getWeights(): RangedArrayOfDoubles | null {
        return this.rational ? this.weightsArray : null;
    }

    public isRational(): boolean {
        return this.rational;
    }

    /** Changes a pole. Throws IndexOutOfBoundsException. */
    public setPole(index: number, pole: Vector3Dd): void {
        if (index < 1 || index > this.poles.getLength()) {
            throw new IndexOutOfBoundsException("BSpline curve: SetPole: index and #pole mismatch");
        }
        this.poles.setValue(index, pole);
    }

    /** Takes as many poles as there were. */
    public setPoles(value: RangedArray<Vector3Dd>): void {
        this.poles.move(value);
    }

    /** Changes a weight. The curve can start or stop being rational. */
    public setWeight(index: number, weight: number): void {
        if (index < 1 || index > this.poles.getLength()) {
            throw new IndexOutOfBoundsException("BSpline curve: SetWeight: Index and #pole mismatch");
        }
        if (weight <= NurbsTolerances.RESOLUTION) {
            throw new InvalidBSplineException("BSpline curve: SetWeight: Weight too small");
        }

        if (!this.rational) {
            if (Math.abs(weight - 1) <= NurbsTolerances.RESOLUTION) {
                return;
            }
            // The weights of a curve that is not rational are in shared memory
            this.weightsArray.move(new RangedArrayOfDoubles(this.weightsArray));
            this.weightsArray.setValue(index, weight);
            this.rational = true;
            return;
        }

        this.weightsArray.setValue(index, weight);
        this.rational = _NurbsCurveData.isRationalWeights(this.weightsArray);
        if (!this.rational) {
            this.weightsArray.move(UnitWeights.forCurve(this.poles.getLength()));
        }
    }

    /** Takes the poles and, if the curve is rational, the weights; otherwise the weights are not used. */
    public setPolesAndWeights(newPoles: RangedArray<Vector3Dd>, newWeights: RangedArrayOfDoubles | null): void {
        this.poles.move(newPoles);
        if (this.rational) {
            this.weightsArray.move(newWeights!);
        } else {
            this.weightsArray.move(UnitWeights.forCurve(this.poles.getLength()));
        }
    }

    /** Multiplies the poles by the matrix. */
    public transform(matrix: Matrix4x4d): void {
        for (let poleIndex = 1; poleIndex <= this.poles.getLength(); poleIndex++) {
            this.poles.setValue(poleIndex, matrix.multiply(this.poles.getValue(poleIndex)));
        }
    }

    /** Tells if the basis, the poles and the weights are equal, the poles within the tolerance. */
    public isEqual(other: _NurbsCurveData, tolerance: number): boolean {
        const knots = this.basis.getKnots();
        const multiplicities = this.basis.getMultiplicities();
        const otherKnots = other.basis.getKnots();
        if (
            this.basis.getDegree() !== other.basis.getDegree() ||
            this.rational !== other.rational ||
            knots.getLength() !== otherKnots.getLength() ||
            this.poles.getLength() !== other.poles.getLength()
        ) {
            return false;
        }

        for (let poleIndex = 1; poleIndex <= this.poles.getLength(); poleIndex++) {
            const pole = this.poles.getValue(poleIndex);
            const otherPole = other.poles.getValue(poleIndex);
            if (
                Math.abs(pole.x() - otherPole.x()) > tolerance ||
                Math.abs(pole.y() - otherPole.y()) > tolerance ||
                Math.abs(pole.z() - otherPole.z()) > tolerance
            ) {
                return false;
            }
        }

        for (let knotIndex = 1; knotIndex <= knots.getLength(); knotIndex++) {
            if (
                Math.abs(knots.getValue(knotIndex) - otherKnots.getValue(knotIndex)) >
                    NurbsTolerances.getParametric(tolerance) ||
                multiplicities.getValue(knotIndex) !== other.basis.getMultiplicities().getValue(knotIndex)
            ) {
                return false;
            }
        }

        if (this.rational) {
            for (let weightIndex = 1; weightIndex <= this.weightsArray.getLength(); weightIndex++) {
                if (
                    Math.abs(this.weightsArray.getValue(weightIndex) - other.weightsArray.getValue(weightIndex)) >
                    JavaMath.ulp(this.weightsArray.getValue(weightIndex))
                ) {
                    return false;
                }
            }
        }
        return true;
    }

    /** Tells if there are different weights. */
    private static isRationalWeights(weights: RangedArrayOfDoubles): boolean {
        for (let weightIndex = weights.getLower(); weightIndex < weights.getUpper(); weightIndex++) {
            if (
                Math.abs(weights.getValue(weightIndex) - weights.getValue(weightIndex + 1)) > NurbsTolerances.RESOLUTION
            ) {
                return true;
            }
        }
        return false;
    }
}
