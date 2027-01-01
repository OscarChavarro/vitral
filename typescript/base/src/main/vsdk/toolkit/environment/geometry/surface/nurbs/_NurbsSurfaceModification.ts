import { IndexOutOfBoundsException } from "../../../../../../java/lang/IndexOutOfBoundsException.js";
import { Math as JavaMath } from "../../../../../../java/lang/Math.js";
import { RangedArray2D } from "../../../../common/dataStructures/RangedArray2D.js";
import { RangedArray2DOfDoubles } from "../../../../common/dataStructures/RangedArray2DOfDoubles.js";
import { RangedArrayOfDoubles } from "../../../../common/dataStructures/RangedArrayOfDoubles.js";
import { RangedArrayOfInts } from "../../../../common/dataStructures/RangedArrayOfInts.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { BSplineBasis } from "../../../../mathCore/numericalAnalysis/bspline/BSplineBasis.js";
import { BSplineCurveAlgorithms } from "../../../../mathCore/numericalAnalysis/bspline/BSplineCurveAlgorithms.js";
import { BSplineCurveDegreeElevation } from "../../../../mathCore/numericalAnalysis/bspline/BSplineCurveDegreeElevation.js";
import { BSplineCurveKnotModification } from "../../../../mathCore/numericalAnalysis/bspline/BSplineCurveKnotModification.js";
import { BSplineKnotAlgorithms } from "../../../../mathCore/numericalAnalysis/bspline/BSplineKnotAlgorithms.js";
import { BSplineSurfaceAlgorithms } from "../../../../mathCore/numericalAnalysis/bspline/BSplineSurfaceAlgorithms.js";
import { BSplineSurfaceDeformation } from "../../../../mathCore/numericalAnalysis/bspline/BSplineSurfaceDeformation.js";
import { BSplineSurfaceKnotModification } from "../../../../mathCore/numericalAnalysis/bspline/BSplineSurfaceKnotModification.js";
import { InvalidBSplineException } from "../../../../mathCore/numericalAnalysis/bspline/InvalidBSplineException.js";
import { InvalidNurbsSegmentException } from "../../curve/nurbs/InvalidNurbsSegmentException.js";
import { NurbsTolerances } from "../../curve/nurbs/NurbsTolerances.js";
import type { _NurbsSurfaceData } from "./_NurbsSurfaceData.js";

/** Poles and weights that an algorithm computes, for a surface with another number of poles in one of the parameters. */
class NewPoles {
    private readonly poles: RangedArray2D<Vector3Dd>;
    /** Empty if the surface is not rational. */
    private weights: RangedArray2DOfDoubles = new RangedArray2DOfDoubles();
    private readonly rational: boolean;
    public constructor(surface: _NurbsSurfaceData, numberOfUPoles: number, numberOfVPoles: number);
    public constructor(surface: _NurbsSurfaceData, inUDirection: boolean, numberOfPoles: number);
    public constructor(surface: _NurbsSurfaceData, second: number | boolean, third: number) {
        let numberOfUPoles = third;
        let numberOfVPoles = third;
        if (typeof second === "number") {
            numberOfUPoles = second;
        } else if (second) {
            numberOfVPoles = surface.getNumberOfVPoles();
        } else {
            numberOfUPoles = surface.getNumberOfUPoles();
        }
        this.poles = RangedArray2D.filled(1, numberOfUPoles, 1, numberOfVPoles, new Vector3Dd());
        this.rational = surface.isRational();
        if (this.rational) {
            this.weights = new RangedArray2DOfDoubles(1, numberOfUPoles, 1, numberOfVPoles);
        }
    }

    public getPoles(): RangedArray2D<Vector3Dd> {
        return this.poles;
    }

    /** The argument of the algorithms: null if the surface is not rational. */
    public getWeights(): RangedArray2DOfDoubles | null {
        return this.rational ? this.weights : BSplineSurfaceAlgorithms.noWeights();
    }

    /** Takes a pole of the surface, with its weight. */
    public copy(
        row: number,
        column: number,
        surface: _NurbsSurfaceData,
        sourceRow: number,
        sourceColumn: number,
    ): void {
        this.poles.setValue(row, column, surface.getPoles().getValue(sourceRow, sourceColumn));
        if (this.rational) {
            this.weights.setValue(row, column, surface.getWeightsArray().getValue(sourceRow, sourceColumn));
        }
    }

    public moveTo(surface: _NurbsSurfaceData): void {
        surface.setPolesAndWeights(this.poles, this.weights);
    }
}

/** Cut of a surface in one of its parameters, by steps, because the ones of u and v alternate. */
class DirectionCut {
    private readonly surface: _NurbsSurfaceData;
    private readonly inUDirection: boolean;
    private readonly interval: _NurbsSurfaceModification.Interval;
    /** 0 if the direction is not periodic. */
    private period = 0.0;
    private length: number;
    /** Start of the interval, inside of the domain. */
    private start = 0.0;
    private firstKnot = 0;
    private lastKnot = 0;
    private getPoleIndex(knotIndex: number): number {
        const basis = this.surface.getBasis(this.inUDirection);
        return (
            BSplineKnotAlgorithms.getPoleIndex(
                basis.getDegree(),
                knotIndex,
                basis.isPeriodic(),
                basis.getMultiplicities(),
            ) + 1
        );
    }

    public constructor(
        surface: _NurbsSurfaceData,
        inUDirection: boolean,
        interval: _NurbsSurfaceModification.Interval,
    ) {
        this.surface = surface;
        this.inUDirection = inUDirection;
        this.interval = interval;
        this.length = interval.getLast() - interval.getFirst();
        const basis = surface.getBasis(inUDirection);
        if (basis.isPeriodic()) {
            this.period = basis.getKnots().getLast() - basis.getKnots().getFirst();
            if (this.length - this.period > NurbsTolerances.PARAMETRIC_CONFUSION) {
                throw new InvalidNurbsSegmentException("NurbsSurface.segment");
            }
            this.length = Math.min(this.length, this.period);
        } else if (
            interval.isCut() &&
            Math.abs(basis.getKnots().getLast() - _NurbsSurfaceModification.normalize(basis, interval.getFirst())) <=
                interval.getTolerance()
        ) {
            throw new InvalidNurbsSegmentException("NurbsSurface.segment: it starts at the end of the surface");
        }
    }

    /** Inserts the ends of the interval in the knots. */
    public insertEnds(): void {
        const basis = this.surface.getBasis(this.inUDirection);
        this.start = _NurbsSurfaceModification.normalize(basis, this.interval.getFirst());
        const endParameter = _NurbsSurfaceModification.normalize(basis, this.interval.getLast());
        if (this.interval.isCut()) {
            const endParameters = new RangedArrayOfDoubles(1, 2);
            endParameters.setValue(1, Math.min(this.start, endParameter));
            endParameters.setValue(2, Math.max(this.start, endParameter));
            _NurbsSurfaceModification.insertKnots(
                this.surface,
                this.inUDirection,
                endParameters,
                RangedArrayOfInts.filled(1, 2, basis.getDegree()),
                this.interval.getTolerance(),
                true,
            );
        }
    }

    /** Finds the knots of the interval, in a surface that starts at it and is not periodic. */
    public findKnots(): void {
        const basis = this.surface.getBasis(this.inUDirection);
        const tolerance = this.interval.getTolerance();
        if (basis.isPeriodic() && this.interval.isCut()) {
            _NurbsSurfaceModification.setOrigin(
                this.surface,
                this.inUDirection,
                _NurbsSurfaceModification.findKnot(basis, this.interval.getFirst(), tolerance),
            );
            if (Math.abs(basis.getLastParameter() - this.start) <= tolerance) {
                // the same iso at the end of the period
                this.start = basis.getFirstParameter();
            }
            _NurbsSurfaceModification.setNotPeriodic(this.surface, this.inUDirection);
        }
        if (!this.interval.isCut()) {
            this.firstKnot = 1;
            this.lastKnot = basis.getKnots().getLength();
            return;
        }
        this.firstKnot = _NurbsSurfaceModification.findKnot(basis, this.start, tolerance);
        this.lastKnot = _NurbsSurfaceModification.findKnot(basis, this.start + this.length, tolerance, this.firstKnot);
        _NurbsSurfaceModification.completeMultiplicity(this.surface, this.inUDirection, this.firstKnot);
        _NurbsSurfaceModification.completeMultiplicity(this.surface, this.inUDirection, this.lastKnot);
    }

    public getFirstPole(): number {
        return this.interval.isCut() ? this.getPoleIndex(this.firstKnot) : 1;
    }

    public getLastPole(): number {
        const numberOfPoles = this.surface.getNumberOfPoles(this.inUDirection);
        return this.interval.isCut() ? Math.min(this.getPoleIndex(this.lastKnot), numberOfPoles) : numberOfPoles;
    }

    /** Leaves only the knots of the interval. The ones of a periodic direction return to the period where it starts. */
    public cutBasis(): void {
        const basis = this.surface.getBasis(this.inUDirection);
        const degree = basis.getDegree();
        const numberOfKnots = this.lastKnot - this.firstKnot + 1;
        const knots = new RangedArrayOfDoubles(1, numberOfKnots);
        const multiplicities = new RangedArrayOfInts(1, numberOfKnots);
        for (let knotIndex = 1; knotIndex <= numberOfKnots; knotIndex++) {
            knots.setValue(knotIndex, basis.getKnots().getValue(this.firstKnot + knotIndex - 1));
            multiplicities.setValue(knotIndex, basis.getMultiplicities().getValue(this.firstKnot + knotIndex - 1));
        }
        if (this.interval.isCut()) {
            multiplicities.setValue(1, degree + 1);
            multiplicities.setValue(numberOfKnots, degree + 1);
        }
        const shift = this.start - this.interval.getFirst();
        // a start that only moved to a knot that it touches is in its period
        if (this.period > 0 && this.interval.isCut() && this.length > 0 && Math.abs(shift) > this.period / 2) {
            for (let knotIndex = 2; knotIndex < numberOfKnots; knotIndex++) {
                knots.setValue(knotIndex, knots.getValue(knotIndex) - shift);
            }
            knots.setValue(1, this.interval.getFirst());
            knots.setValue(numberOfKnots, this.interval.getFirst() + this.length);
        }
        this.surface.getBasis(this.inUDirection).assign(knots, multiplicities, degree, basis.isPeriodic());
    }
}

/**
 * Changes the data of a NURBS surface: other knots, other degree, another origin or a part of the surface, without changing the
 * shape of what remains; and moves poles so that the surface goes through a point.
 *
 * Each operation works in one of the two parameters, that `inUDirection` chooses. The functions that can leave the surface as it was
 * return false in that case.
 */
export class _NurbsSurfaceModification {
    /** Throws InvalidBSplineException if the degree is lower than the one of the surface, or too high. */
    public static increaseDegree(surface: _NurbsSurfaceData, inUDirection: boolean, degree: number): boolean {
        const basis = surface.getBasis(inUDirection);
        const oldDegree = basis.getDegree();
        if (degree === oldDegree) {
            return false;
        }
        if (degree < oldDegree || degree > BSplineCurveAlgorithms.getMaximumDegree()) {
            throw new InvalidBSplineException("NurbsSurface.increaseDegree: bad degree value");
        }

        const newPoles = new NewPoles(
            surface,
            inUDirection,
            surface.getNumberOfPoles(inUDirection) +
                (degree - oldDegree) * (basis.getLastKnotIndex() - basis.getFirstKnotIndex()),
        );
        const numberOfKnots = BSplineCurveDegreeElevation.increaseDegreeCountKnots(
            oldDegree,
            degree,
            basis.isPeriodic(),
            basis.getMultiplicities(),
        );
        const knots = new RangedArrayOfDoubles(1, numberOfKnots);
        const multiplicities = new RangedArrayOfInts(1, numberOfKnots);
        BSplineSurfaceKnotModification.increaseDegree(
            inUDirection,
            oldDegree,
            degree,
            basis.isPeriodic(),
            surface.getPoles(),
            surface.getWeights(),
            basis.getKnots(),
            basis.getMultiplicities(),
            newPoles.getPoles(),
            newPoles.getWeights(),
            knots,
            multiplicities,
        );

        newPoles.moveTo(surface);
        surface.getBasis(inUDirection).assign(knots, multiplicities, degree, basis.isPeriodic());
        return true;
    }

    /**
     * Inserts knots, or increases the multiplicity of the ones that the surface has within the tolerance.
     * @param addMultiplicities the multiplicities are added to the ones that the knots have; otherwise they are the final ones
     */
    public static insertKnots(
        surface: _NurbsSurfaceData,
        inUDirection: boolean,
        newKnots: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
        tolerance: number,
        addMultiplicities: boolean,
    ): boolean {
        const basis = surface.getBasis(inUDirection);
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
            throw new InvalidBSplineException("NurbsSurface.insertKnots");
        }
        if (numberOfPoles[0]! === surface.getNumberOfPoles(inUDirection)) {
            return false;
        }

        const newPoles = new NewPoles(surface, inUDirection, numberOfPoles[0]!);
        const knots = new RangedArrayOfDoubles(1, numberOfKnots[0]!);
        const multiplicities = new RangedArrayOfInts(1, numberOfKnots[0]!);
        BSplineSurfaceKnotModification.insertKnots(
            inUDirection,
            basis.getDegree(),
            basis.isPeriodic(),
            surface.getPoles(),
            surface.getWeights(),
            basis.getKnots(),
            basis.getMultiplicities(),
            newKnots,
            newMultiplicities,
            newPoles.getPoles(),
            newPoles.getWeights(),
            knots,
            multiplicities,
            tolerance,
            addMultiplicities,
        );

        newPoles.moveTo(surface);
        surface.getBasis(inUDirection).assign(knots, multiplicities, basis.getDegree(), basis.isPeriodic());
        return true;
    }

    /**
     * Reduces the multiplicity of a knot, and removes it if it is 0, when the surface moves less than the tolerance.
     * @param changed tells if the surface is another one
     * @return false if it was not possible
     */
    public static removeKnot(
        surface: _NurbsSurfaceData,
        inUDirection: boolean,
        knotIndex: number,
        multiplicity: number,
        tolerance: number,
        changed: boolean[],
    ): boolean {
        changed[0] = false;
        if (multiplicity < 0) {
            return true;
        }

        const basis = surface.getBasis(inUDirection);
        const firstKnot = basis.getFirstKnotIndex();
        const lastKnot = basis.getLastKnotIndex();
        if (
            basis.isPeriodic()
                ? knotIndex < firstKnot || knotIndex > lastKnot
                : knotIndex <= firstKnot || knotIndex >= lastKnot
        ) {
            throw new IndexOutOfBoundsException("NurbsSurface.removeKnot: invalid Index");
        }

        const numberOfRemovals = basis.getMultiplicities().getValue(knotIndex) - multiplicity;
        if (numberOfRemovals <= 0) {
            return true;
        }

        const numberOfKnots = basis.getKnots().getLength() - (multiplicity === 0 ? 1 : 0);
        const newPoles = new NewPoles(surface, inUDirection, surface.getNumberOfPoles(inUDirection) - numberOfRemovals);
        const knots = new RangedArrayOfDoubles(1, numberOfKnots);
        const multiplicities = new RangedArrayOfInts(1, numberOfKnots);
        if (
            !BSplineSurfaceKnotModification.removeKnot(
                inUDirection,
                knotIndex,
                multiplicity,
                basis.getDegree(),
                basis.isPeriodic(),
                surface.getPoles(),
                surface.getWeights(),
                basis.getKnots(),
                basis.getMultiplicities(),
                newPoles.getPoles(),
                newPoles.getWeights(),
                knots,
                multiplicities,
                tolerance,
            )
        ) {
            return false;
        }

        newPoles.moveTo(surface);
        surface.getBasis(inUDirection).assign(knots, multiplicities, basis.getDegree(), basis.isPeriodic());
        changed[0] = true;
        return true;
    }

    public static reverse(surface: _NurbsSurfaceData, inUDirection: boolean): void {
        const basis = surface.getBasis(inUDirection);
        const lastPole = basis.isPeriodic()
            ? basis.getFlatKnots().getUpper() - basis.getDegree() - 1
            : surface.getNumberOfPoles(inUDirection);
        const poles = new RangedArray2D<Vector3Dd>(surface.getPoles());
        BSplineSurfaceKnotModification.reverse(poles, lastPole, inUDirection);
        const weights = new RangedArray2DOfDoubles();
        if (surface.isRational()) {
            weights.assign(surface.getWeightsArray());
            BSplineSurfaceKnotModification.reverse(weights, lastPole, inUDirection);
        }
        surface.setPolesAndWeights(poles, weights);
        surface.getBasis(inUDirection).reverse();
    }

    /** Leaves only the part of the surface in two intervals; it is not periodic in the parameters that are cut. */
    public static segment(
        surface: _NurbsSurfaceData,
        uInterval: _NurbsSurfaceModification.Interval,
        vInterval: _NurbsSurfaceModification.Interval,
    ): void {
        const uCut = new DirectionCut(surface, true, uInterval);
        const vCut = new DirectionCut(surface, false, vInterval);
        uCut.insertEnds();
        vCut.insertEnds();
        uCut.findKnots();
        vCut.findKnots();

        const uFirstPole = uCut.getFirstPole();
        const vFirstPole = vCut.getFirstPole();
        const numberOfUPoles = uCut.getLastPole() - uFirstPole + 1;
        const numberOfVPoles = vCut.getLastPole() - vFirstPole + 1;
        const newPoles = new NewPoles(surface, numberOfUPoles, numberOfVPoles);
        for (let row = 1; row <= numberOfUPoles; row++) {
            for (let column = 1; column <= numberOfVPoles; column++) {
                newPoles.copy(row, column, surface, uFirstPole + row - 1, vFirstPole + column - 1);
            }
        }

        newPoles.moveTo(surface);
        uCut.cutBasis();
        vCut.cutBasis();
    }

    public static setPeriodic(surface: _NurbsSurfaceData, inUDirection: boolean): void {
        surface.getBasis(inUDirection).makePeriodic();
        const numberOfUPoles = inUDirection ? surface.getUBasis().getNumberOfFunctions() : surface.getNumberOfUPoles();
        const numberOfVPoles = inUDirection ? surface.getNumberOfVPoles() : surface.getVBasis().getNumberOfFunctions();
        const poles = new RangedArray2D<Vector3Dd>(surface.getPoles());
        poles.resizeWithTrim(1, numberOfUPoles, 1, numberOfVPoles, true);
        const weights = new RangedArray2DOfDoubles();
        if (surface.isRational()) {
            weights.assign(surface.getWeightsArray());
            weights.resizeWithTrim(1, numberOfUPoles, 1, numberOfVPoles, true);
        }
        surface.setPolesAndWeights(poles, weights);
    }

    public static setNotPeriodic(surface: _NurbsSurfaceData, inUDirection: boolean): boolean {
        const basis = surface.getBasis(inUDirection);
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
        const newPoles = new NewPoles(surface, inUDirection, numberOfPoles[0]!);
        const knots = new RangedArrayOfDoubles(1, numberOfKnots[0]!);
        const multiplicities = new RangedArrayOfInts(1, numberOfKnots[0]!);
        BSplineSurfaceKnotModification.unperiodize(
            inUDirection,
            basis.getDegree(),
            basis.getMultiplicities(),
            basis.getKnots(),
            surface.getPoles(),
            surface.getWeights(),
            multiplicities,
            knots,
            newPoles.getPoles(),
            newPoles.getWeights(),
        );

        newPoles.moveTo(surface);
        surface.getBasis(inUDirection).assign(knots, multiplicities, basis.getDegree(), false);
        return true;
    }

    /** Makes a periodic surface start at another one of its knots. */
    public static setOrigin(surface: _NurbsSurfaceData, inUDirection: boolean, knotIndex: number): void {
        const offset = surface.getBasis(inUDirection).moveOrigin(knotIndex) - 1;
        const numberOfUPoles = surface.getNumberOfUPoles();
        const numberOfVPoles = surface.getNumberOfVPoles();
        const newPoles = new NewPoles(surface, numberOfUPoles, numberOfVPoles);
        for (let row = 1; row <= numberOfUPoles; row++) {
            for (let column = 1; column <= numberOfVPoles; column++) {
                newPoles.copy(
                    row,
                    column,
                    surface,
                    inUDirection ? ((row - 1 + offset) % numberOfUPoles) + 1 : row,
                    inUDirection ? column : ((column - 1 + offset) % numberOfVPoles) + 1,
                );
            }
        }
        newPoles.moveTo(surface);
    }

    /**
     * Moves the point at (u, v) by a displacement, changing only the poles of a rectangle of the grid. The indices of the poles
     * that change are 0 if it was not possible.
     */
    public static movePoint(
        surface: _NurbsSurfaceData,
        uParameter: number,
        vParameter: number,
        displacement: Vector3Dd,
        uFirstPole: number,
        uLastPole: number,
        vFirstPole: number,
        vLastPole: number,
        uFirstModifiedPole: Int32Array,
        uLastModifiedPole: Int32Array,
        vFirstModifiedPole: Int32Array,
        vLastModifiedPole: Int32Array,
    ): boolean {
        const numberOfUPoles = surface.getNumberOfUPoles();
        const numberOfVPoles = surface.getNumberOfVPoles();
        if (
            uFirstPole < 1 ||
            uLastPole > numberOfUPoles ||
            uFirstPole > uLastPole ||
            vFirstPole < 1 ||
            vLastPole > numberOfVPoles ||
            vFirstPole > vLastPole
        ) {
            throw new IndexOutOfBoundsException("NurbsSurface.movePoint: Index and #pole mismatch");
        }

        const uBasis = surface.getUBasis();
        const vBasis = surface.getVBasis();
        const uNormalizedParameter = uBasis.normalizeParameter(uParameter);
        const vNormalizedParameter = vBasis.normalizeParameter(vParameter);
        const poles = RangedArray2D.filled(1, numberOfUPoles, 1, numberOfVPoles, new Vector3Dd());
        BSplineSurfaceDeformation.movePoint(
            uNormalizedParameter,
            vNormalizedParameter,
            displacement,
            uFirstPole,
            uLastPole,
            vFirstPole,
            vLastPole,
            uBasis.getDegree(),
            vBasis.getDegree(),
            surface.isRational(),
            surface.getPoles(),
            surface.getWeightsArray(),
            uBasis.getFlatKnots(),
            vBasis.getFlatKnots(),
            uFirstModifiedPole,
            uLastModifiedPole,
            vFirstModifiedPole,
            vLastModifiedPole,
            poles,
        );
        if (uFirstModifiedPole[0]! === 0) {
            return false;
        }
        surface.setPoles(poles);
        return true;
    }

    /** The parameter inside of the domain, or at the knot that it touches. */
    public static normalize(basis: BSplineBasis, parameter: number): number {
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

    /** Knot where the interval of the parameter starts, or the next one if it is equal within the tolerance. It is always after the taken one. */
    public static findKnot(basis: BSplineBasis, parameter: number, tolerance: number, takenKnot = -1): number {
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

    /** Makes the multiplicity of a knot equal to the degree, if it is lower. */
    public static completeMultiplicity(surface: _NurbsSurfaceData, inUDirection: boolean, knotIndex: number): void {
        const basis = surface.getBasis(inUDirection);
        const missing = basis.getDegree() - basis.getMultiplicities().getValue(knotIndex);
        if (missing > 0) {
            _NurbsSurfaceModification.insertKnots(
                surface,
                inUDirection,
                RangedArrayOfDoubles.filled(1, 1, basis.getKnots().getValue(knotIndex)),
                RangedArrayOfInts.filled(1, 1, missing),
                JavaMath.ulp(1),
                true,
            );
        }
    }
}

export namespace _NurbsSurfaceModification {
    /** Part of the domain of one parameter that remains after segment. */
    export class Interval {
        private first: number;
        private last: number;
        private tolerance: number;
        private cut: boolean;

        /** @param cut if it is false, the interval is the whole domain, and the basis keeps its knots */
        public constructor(first: number, last: number, tolerance: number, cut: boolean) {
            this.first = first;
            this.last = last;
            this.tolerance = tolerance;
            this.cut = cut;
        }

        public getFirst(): number {
            return this.first;
        }

        public getLast(): number {
            return this.last;
        }

        public getTolerance(): number {
            return this.tolerance;
        }

        public isCut(): boolean {
            return this.cut;
        }
    }
}
