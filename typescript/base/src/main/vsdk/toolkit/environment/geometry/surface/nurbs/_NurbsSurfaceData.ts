import { IndexOutOfBoundsException } from "../../../../../../java/lang/IndexOutOfBoundsException.js";
import { Math as JavaMath } from "../../../../../../java/lang/Math.js";
import type { RangedArray } from "../../../../common/dataStructures/RangedArray.js";
import { RangedArray2D } from "../../../../common/dataStructures/RangedArray2D.js";
import { RangedArray2DOfDoubles } from "../../../../common/dataStructures/RangedArray2DOfDoubles.js";
import type { RangedArrayOfDoubles } from "../../../../common/dataStructures/RangedArrayOfDoubles.js";
import type { RangedArrayOfInts } from "../../../../common/dataStructures/RangedArrayOfInts.js";
import type { Matrix4x4d } from "../../../../mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { BSplineBasis } from "../../../../mathCore/numericalAnalysis/bspline/BSplineBasis.js";
import { InvalidBSplineException } from "../../../../mathCore/numericalAnalysis/bspline/InvalidBSplineException.js";
import { UnitWeights } from "../../../../mathCore/numericalAnalysis/bspline/UnitWeights.js";
import { NurbsTolerances } from "../../curve/nurbs/NurbsTolerances.js";

/**
 * What defines a NURBS surface, and nothing else: a basis for each parameter, a grid of poles and a weight for each pole.
 *
 * The point of the surface at (u, v) is sum(Ni(u) * Nj(v) * wij * Pij) / sum(Ni(u) * Nj(v) * wij). The row of a pole is the
 * index of its function of u, and the column the one of its function of v. This class only keeps the data consistent;
 * _NurbsSurfaceEvaluation answers questions about the surface, and _NurbsSurfaceModification changes its bases.
 *
 * The arrays start at 1. Where a method works in one of the two directions, `inUDirection` chooses it.
 */
export class _NurbsSurfaceData {
    private uBasis: BSplineBasis;
    private vBasis: BSplineBasis;
    private readonly poles: RangedArray2D<Vector3Dd>;
    /** All of them are 1, in memory of UnitWeights, if the surface is not rational. */
    private readonly weightsArray: RangedArray2DOfDoubles;
    private uRational = false;
    private vRational = false;
    private prepareWeightChange(): void {
        if (!this.isRational()) {
            // The weights of a surface that is not rational are in shared memory
            this.weightsArray.move(new RangedArray2DOfDoubles(this.weightsArray));
        }
    }

    private updateRational(): void {
        this.uRational = false;
        this.vRational = false;
        for (let row = 1; row <= this.weightsArray.getUpperRow() && !(this.uRational && this.vRational); row++) {
            for (let column = 1; column <= this.weightsArray.getUpperCol(); column++) {
                this.uRational =
                    this.uRational ||
                    (column < this.weightsArray.getUpperCol() &&
                        _NurbsSurfaceData.isDifferentWeight(
                            this.weightsArray.getValue(row, column),
                            this.weightsArray.getValue(row, column + 1),
                        ));
                this.vRational =
                    this.vRational ||
                    (row < this.weightsArray.getUpperRow() &&
                        _NurbsSurfaceData.isDifferentWeight(
                            this.weightsArray.getValue(row, column),
                            this.weightsArray.getValue(row + 1, column),
                        ));
            }
        }
        if (!this.isRational()) {
            this.weightsArray.move(UnitWeights.forSurface(this.poles.getColLength(), this.poles.getRowLength()));
        }
    }

    /** Without weights. Throws InvalidBSplineException if the data do not define a surface. */
    public constructor(
        poles: RangedArray2D<Vector3Dd>,
        uKnots: RangedArrayOfDoubles,
        vKnots: RangedArrayOfDoubles,
        uMultiplicities: RangedArrayOfInts,
        vMultiplicities: RangedArrayOfInts,
        uDegree: number,
        vDegree: number,
        uPeriodic: boolean,
        vPeriodic: boolean,
    );

    /** Throws InvalidBSplineException if the data do not define a surface. */
    public constructor(
        poles: RangedArray2D<Vector3Dd>,
        weights: RangedArray2DOfDoubles,
        uKnots: RangedArrayOfDoubles,
        vKnots: RangedArrayOfDoubles,
        uMultiplicities: RangedArrayOfInts,
        vMultiplicities: RangedArrayOfInts,
        uDegree: number,
        vDegree: number,
        uPeriodic: boolean,
        vPeriodic: boolean,
    );
    public constructor(other: _NurbsSurfaceData);
    public constructor(...args: unknown[]) {
        if (args.length === 1) {
            const [other] = args as [other: _NurbsSurfaceData];
            this.uBasis = new BSplineBasis(other.uBasis);
            this.vBasis = new BSplineBasis(other.vBasis);
            this.poles = new RangedArray2D(other.poles);
            this.weightsArray = other.isRational()
                ? new RangedArray2DOfDoubles(other.weightsArray)
                : UnitWeights.forSurface(other.poles.getColLength(), other.poles.getRowLength());
            this.uRational = other.uRational;
            this.vRational = other.vRational;
            return;
        }

        const hasWeights = args.length === 10;
        const [poles, uKnots, vKnots, uMultiplicities, vMultiplicities, uDegree, vDegree, uPeriodic, vPeriodic] = (
            hasWeights ? [args[0], ...args.slice(2)] : args
        ) as [
            poles: RangedArray2D<Vector3Dd>,
            uKnots: RangedArrayOfDoubles,
            vKnots: RangedArrayOfDoubles,
            uMultiplicities: RangedArrayOfInts,
            vMultiplicities: RangedArrayOfInts,
            uDegree: number,
            vDegree: number,
            uPeriodic: boolean,
            vPeriodic: boolean,
        ];
        this.uBasis = new BSplineBasis(uKnots, uMultiplicities, uDegree, uPeriodic);
        this.vBasis = new BSplineBasis(vKnots, vMultiplicities, vDegree, vPeriodic);
        this.weightsArray = UnitWeights.forSurface(poles.getColLength(), poles.getRowLength());
        if (poles.getColLength() < 2 || poles.getRowLength() < 2) {
            throw new InvalidBSplineException("NurbsSurface: at least 2 poles required");
        }
        if (poles.getColLength() !== this.uBasis.getNumberOfFunctions()) {
            throw new InvalidBSplineException("NurbsSurface: # U Poles and degree mismatch");
        }
        if (poles.getRowLength() !== this.vBasis.getNumberOfFunctions()) {
            throw new InvalidBSplineException("NurbsSurface: # V Poles and degree mismatch");
        }
        this.poles = new RangedArray2D(1, poles.getColLength(), 1, poles.getRowLength());
        this.poles.copyValues(poles);
        if (hasWeights) {
            const weights = args[1] as RangedArray2DOfDoubles;
            if (weights.getColLength() !== poles.getColLength()) {
                throw new InvalidBSplineException("NurbsSurface: U Weights and Poles array size mismatch");
            }
            if (weights.getRowLength() !== poles.getRowLength()) {
                throw new InvalidBSplineException("NurbsSurface: V Weights and Poles array size mismatch");
            }
            for (let row = weights.getLowerRow(); row <= weights.getUpperRow(); row++) {
                for (let column = weights.getLowerCol(); column <= weights.getUpperCol(); column++) {
                    if (weights.getValue(row, column) <= NurbsTolerances.RESOLUTION) {
                        throw new InvalidBSplineException("NurbsSurface: Weights values too small");
                    }
                }
            }

            const ownWeights = new RangedArray2DOfDoubles(1, poles.getColLength(), 1, poles.getRowLength());
            ownWeights.copyValues(weights);
            this.weightsArray.move(ownWeights);
            this.updateRational();
        }
    }

    public getUBasis(): BSplineBasis {
        return this.uBasis;
    }

    public getVBasis(): BSplineBasis {
        return this.vBasis;
    }

    public getBasis(inUDirection: boolean): BSplineBasis {
        return inUDirection ? this.uBasis : this.vBasis;
    }

    public getPoles(): RangedArray2D<Vector3Dd> {
        return this.poles;
    }

    public getNumberOfUPoles(): number {
        return this.poles.getColLength();
    }

    public getNumberOfVPoles(): number {
        return this.poles.getRowLength();
    }

    public getNumberOfPoles(inUDirection: boolean): number {
        return inUDirection ? this.getNumberOfUPoles() : this.getNumberOfVPoles();
    }

    /** The grid of weights, also when the surface is not rational: then all of them are 1. */
    public getWeightsArray(): RangedArray2DOfDoubles {
        return this.weightsArray;
    }

    /** The grid of weights, or null when the surface is not rational. */
    public getWeights(): RangedArray2DOfDoubles | null {
        return this.isRational() ? this.weightsArray : null;
    }

    /** Tells if the weights change along the rows. */
    public isURational(): boolean {
        return this.uRational;
    }

    /** Tells if the weights change along the columns. */
    public isVRational(): boolean {
        return this.vRational;
    }

    public isRational(): boolean {
        return this.uRational || this.vRational;
    }

    public setPole(uIndex: number, vIndex: number, pole: Vector3Dd): void {
        if (uIndex < 1 || uIndex > this.poles.getColLength() || vIndex < 1 || vIndex > this.poles.getRowLength()) {
            throw new IndexOutOfBoundsException("NurbsSurface.setPole: Index and #pole mismatch");
        }
        this.poles.setValue(uIndex, vIndex, pole);
    }

    /** Changes poles of a row (the ones with the same index of u) or of a column, in the range of the array. */
    public setPoleLine(isRow: boolean, index: number, lineValues: RangedArray<Vector3Dd>): void {
        _NurbsSurfaceData.checkLine(
            index,
            this.getNumberOfPoles(isRow),
            lineValues.getLower(),
            lineValues.getUpper(),
            this.getNumberOfPoles(!isRow),
        );
        for (let lineIndex = lineValues.getLower(); lineIndex <= lineValues.getUpper(); lineIndex++) {
            this.poles.setValue(isRow ? index : lineIndex, isRow ? lineIndex : index, lineValues.getValue(lineIndex));
        }
    }

    /** Changes a weight. The surface can start or stop being rational. */
    public setWeight(uIndex: number, vIndex: number, weight: number): void {
        if (weight <= NurbsTolerances.RESOLUTION) {
            throw new InvalidBSplineException("NurbsSurface.setWeight: Weight too small");
        }
        if (uIndex < 1 || uIndex > this.poles.getColLength() || vIndex < 1 || vIndex > this.poles.getRowLength()) {
            throw new IndexOutOfBoundsException("NurbsSurface.setWeight: Index and #pole mismatch");
        }
        this.prepareWeightChange();
        this.weightsArray.setValue(uIndex, vIndex, weight);
        this.updateRational();
    }

    /** Changes weights of a row (the ones with the same index of u) or of a column, in the range of the array. */
    public setWeightLine(isRow: boolean, index: number, lineValues: RangedArrayOfDoubles): void {
        _NurbsSurfaceData.checkLine(
            index,
            this.getNumberOfPoles(isRow),
            lineValues.getLower(),
            lineValues.getUpper(),
            this.getNumberOfPoles(!isRow),
        );
        for (let lineIndex = lineValues.getLower(); lineIndex <= lineValues.getUpper(); lineIndex++) {
            if (lineValues.getValue(lineIndex) <= NurbsTolerances.RESOLUTION) {
                throw new InvalidBSplineException("NurbsSurface: Weight too small");
            }
        }
        this.prepareWeightChange();
        for (let lineIndex = lineValues.getLower(); lineIndex <= lineValues.getUpper(); lineIndex++) {
            this.weightsArray.setValue(
                isRow ? index : lineIndex,
                isRow ? lineIndex : index,
                lineValues.getValue(lineIndex),
            );
        }
        this.updateRational();
    }

    /** Takes as many poles as there were. */
    public setPoles(value: RangedArray2D<Vector3Dd>): void {
        this.poles.move(value);
    }

    /** Takes the poles and, if the surface is rational, the weights; otherwise the weights are not used. */
    public setPolesAndWeights(newPoles: RangedArray2D<Vector3Dd>, newWeights: RangedArray2DOfDoubles | null): void {
        this.poles.move(newPoles);
        if (this.isRational()) {
            this.weightsArray.move(newWeights!);
        } else {
            this.weightsArray.move(UnitWeights.forSurface(this.poles.getColLength(), this.poles.getRowLength()));
        }
    }

    /** The parameters u and v change their places. */
    public exchangeUV(): void {
        const numberOfUPoles = this.poles.getRowLength();
        const numberOfVPoles = this.poles.getColLength();
        const newPoles = RangedArray2D.filled(1, numberOfUPoles, 1, numberOfVPoles, new Vector3Dd());
        const newWeights = new RangedArray2DOfDoubles();
        if (this.isRational()) {
            newWeights.move(new RangedArray2DOfDoubles(1, numberOfUPoles, 1, numberOfVPoles));
        }
        for (let row = 1; row <= numberOfUPoles; row++) {
            for (let column = 1; column <= numberOfVPoles; column++) {
                newPoles.setValue(row, column, this.poles.getValue(column, row));
                if (this.isRational()) {
                    newWeights.setValue(row, column, this.weightsArray.getValue(column, row));
                }
            }
        }
        this.setPolesAndWeights(newPoles, newWeights);
        const oldURational = this.uRational;
        this.uRational = this.vRational;
        this.vRational = oldURational;
        const oldUBasis = this.uBasis;
        this.uBasis = this.vBasis;
        this.vBasis = oldUBasis;
    }

    /** Multiplies the poles by the matrix. */
    public transform(matrix: Matrix4x4d): void {
        for (let column = 1; column <= this.poles.getUpperCol(); column++) {
            for (let row = 1; row <= this.poles.getUpperRow(); row++) {
                this.poles.setValue(row, column, matrix.multiply(this.poles.getValue(row, column)));
            }
        }
    }

    /** Tells if two weights that are together in the grid are different. */
    private static isDifferentWeight(weight: number, next: number): boolean {
        return Math.abs(weight - next) > JavaMath.ulp(Math.abs(weight));
    }

    /** Throws the exceptions of a line of values that does not fit in the grid. */
    private static checkLine(
        index: number,
        numberOfLines: number,
        lowerIndex: number,
        upperIndex: number,
        length: number,
    ): void {
        if (index < 1 || index > numberOfLines) {
            throw new IndexOutOfBoundsException("NurbsSurface: Index and #pole mismatch");
        }
        if (lowerIndex < 1 || lowerIndex > length || upperIndex < 1 || upperIndex > length) {
            throw new InvalidBSplineException("NurbsSurface: invalid array dimension");
        }
    }
}
