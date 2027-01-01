import { IndexOutOfBoundsException } from "../../../../../java/lang/IndexOutOfBoundsException.js";
import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import type { RangedArray } from "../../../common/dataStructures/RangedArray.js";
import { RangedArrayOfDoubles } from "../../../common/dataStructures/RangedArrayOfDoubles.js";
import { RangedArrayOfInts } from "../../../common/dataStructures/RangedArrayOfInts.js";
import type { Vector3Dd } from "../../linealAlgebra/Vector3Dd.js";
import { PolynomialAlgorithms } from "../polynomial/PolynomialAlgorithms.js";
import { BSplineKnotAlgorithms } from "./BSplineKnotAlgorithms.js";
import { _BSplineCurveTraits } from "./_BSplineCurveTraits.js";

/** Result sizes and the deferred periodic insertion from one traversal. */
class KnotInsertionCounts {
    private numberOfPoles: number; // Number of result poles.
    private numberOfKnots: number; // Number of distinct result knots.
    private firstMultiplicity: number; // Deferred multiplicity increase at the periodic seam.
    public constructor(numberOfPoles: number, numberOfKnots: number, firstMultiplicity: number) {
        this.numberOfPoles = numberOfPoles;
        this.numberOfKnots = numberOfKnots;
        this.firstMultiplicity = firstMultiplicity;
    }

    public getNumberOfPoles(): number {
        return this.numberOfPoles;
    }

    public setNumberOfPoles(value: number): void {
        this.numberOfPoles = value;
    }

    public getNumberOfKnots(): number {
        return this.numberOfKnots;
    }

    public setNumberOfKnots(value: number): void {
        this.numberOfKnots = value;
    }

    public getFirstMultiplicity(): number {
        return this.firstMultiplicity;
    }

    public setFirstMultiplicity(value: number): void {
        this.firstMultiplicity = value;
    }
}

/** What the traversal does with each group of inserted knots. */
type KnotInsertion = (oldKnotIndex: number, knot: number, isSameKnot: boolean, length: number, depth: number) => void;

/** Current state of the curve while the knots are inserted in it. */
class KnotInserter {
    private readonly degree: number;
    private readonly periodic: boolean;
    private readonly dimension: number;
    private readonly poles: RangedArrayOfDoubles;
    private readonly knots: RangedArrayOfDoubles;
    private readonly multiplicities: RangedArrayOfInts;
    private readonly newPoles: RangedArrayOfDoubles;
    private readonly newKnots: RangedArrayOfDoubles;
    private readonly newMultiplicities: RangedArrayOfInts;
    private readonly localKnots: Float64Array;
    private readonly localPoles: Float64Array;
    private firstPoleIndex: number;
    private currentKnotIndex: number; // current position in knots
    private currentNewKnotIndex: number; // current position in newKnots
    private currentPoleIndex: number; // current position in poles
    private currentNewPoleIndex: number; // current position in newPoles
    public constructor(
        degree: number,
        periodic: boolean,
        dimension: number,
        poles: RangedArrayOfDoubles,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        newPoles: RangedArrayOfDoubles,
        newKnots: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
    ) {
        this.degree = degree;
        this.periodic = periodic;
        this.dimension = dimension;
        this.poles = poles;
        this.knots = knots;
        this.multiplicities = multiplicities;
        this.newPoles = newPoles;
        this.newKnots = newKnots;
        this.newMultiplicities = newMultiplicities;
        this.localKnots = new Float64Array(2 * degree);
        this.localPoles = new Float64Array((2 * degree + 1) * dimension);

        this.currentKnotIndex = knots.getLower() - 1;
        this.currentNewKnotIndex = newKnots.getLower() - 1;
        this.currentPoleIndex = poles.getLower();
        this.currentNewPoleIndex = newPoles.getLower();

        // newKnots, newMultiplicities, newPoles contains the current state of the curve
        // firstPoleIndex is the first pole of the current curve for insertion schema
        if (periodic) {
            this.firstPoleIndex = -multiplicities.getValue(multiplicities.getLower());
        } else {
            this.firstPoleIndex = -degree - 1;
        }
    }

    public insert(oldKnotIndex: number, knot: number, isSameKnot: boolean, length: number, depth: number): void {
        // find the position in the old knots
        // and copy to the new knots
        while (this.currentKnotIndex < oldKnotIndex) {
            this.currentKnotIndex++;
            this.currentNewKnotIndex++;
            this.newKnots.setValue(this.currentNewKnotIndex, this.knots.getValue(this.currentKnotIndex));
            const multiplicity = this.multiplicities.getValue(this.currentKnotIndex);
            this.newMultiplicities.setValue(this.currentNewKnotIndex, multiplicity);
            this.firstPoleIndex += multiplicity;
        }

        // Slice the knots and the multiplicities
        // to the current size of the new curve
        let newKnotIndex = this.currentNewKnotIndex + this.knots.getUpper() - this.currentKnotIndex;
        const currentKnots = new RangedArrayOfDoubles(
            this.newKnots.getData(),
            this.newKnots.getPosition(this.newKnots.getLower()),
            this.newKnots.getLower(),
            newKnotIndex,
        );
        const currentMultiplicities = new RangedArrayOfInts(
            this.newMultiplicities.getData(),
            this.newMultiplicities.getPosition(this.newMultiplicities.getLower()),
            this.newMultiplicities.getLower(),
            newKnotIndex,
        );

        // copy enough knots
        // to compute the insertion schema
        let knotIndex = this.currentKnotIndex;
        newKnotIndex = this.currentNewKnotIndex;
        let multiplicitySum = 0;

        while (multiplicitySum < this.degree && knotIndex < this.knots.getUpper()) {
            knotIndex++;
            newKnotIndex++;
            currentKnots.setValue(newKnotIndex, this.knots.getValue(knotIndex));
            currentMultiplicities.setValue(newKnotIndex, this.multiplicities.getValue(knotIndex));
            multiplicitySum += this.multiplicities.getValue(knotIndex);
        }

        // copy knots at the end for periodic curve
        if (this.periodic) {
            multiplicitySum = 0;
            knotIndex = this.knots.getUpper();
            newKnotIndex = currentKnots.getUpper();

            while (multiplicitySum < this.degree && newKnotIndex > this.currentNewKnotIndex) {
                currentKnots.setValue(newKnotIndex, this.knots.getValue(knotIndex));
                currentMultiplicities.setValue(newKnotIndex, this.multiplicities.getValue(knotIndex));
                multiplicitySum += this.multiplicities.getValue(knotIndex);
                knotIndex--;
                newKnotIndex--;
            }
            currentMultiplicities.setValue(
                currentMultiplicities.getUpper(),
                currentMultiplicities.getValue(currentMultiplicities.getLower()),
            );
        }

        // do the boor scheme on the new curve
        // to insert the new knot
        if (depth <= 0) {
            return;
        }

        BSplineKnotAlgorithms.buildKnots(
            this.degree,
            this.currentNewKnotIndex,
            this.periodic,
            currentKnots,
            currentMultiplicities,
            this.localKnots,
            0,
        );

        // copy the poles
        let numberOfCopiedCoordinates =
            this.newPoles.getLower() + (this.firstPoleIndex + length + 1) * this.dimension - this.currentNewPoleIndex;
        numberOfCopiedCoordinates = Math.min(
            numberOfCopiedCoordinates,
            this.poles.getUpper() - this.currentPoleIndex + 1,
        );

        BSplineCurveKnotModification.copy(
            numberOfCopiedCoordinates,
            Int32Array.of(this.currentPoleIndex),
            this.poles,
            Int32Array.of(this.currentNewPoleIndex),
            this.newPoles,
        );
        this.currentPoleIndex += numberOfCopiedCoordinates;
        this.currentNewPoleIndex += numberOfCopiedCoordinates;

        // slice the poles to the current number of poles in case of periodic
        const currentPoles = new RangedArrayOfDoubles(
            this.newPoles.getData(),
            this.newPoles.getPosition(this.newPoles.getLower()),
            this.newPoles.getLower(),
            this.currentNewPoleIndex - 1,
        );

        BSplineCurveKnotModification.buildDeBoorPoles(
            this.firstPoleIndex,
            length,
            this.dimension,
            currentPoles,
            this.localPoles,
            0,
        );
        BSplineCurveKnotModification.applyDeBoorScheme(
            knot,
            this.degree,
            this.localKnots,
            0,
            this.dimension,
            this.localPoles,
            0,
            depth,
            length,
        );

        // copy the new poles
        this.currentNewPoleIndex += depth * this.dimension; // number of poles is increased by depth
        const enlargedPoles = new RangedArrayOfDoubles(
            this.newPoles.getData(),
            this.newPoles.getPosition(this.newPoles.getLower()),
            this.newPoles.getLower(),
            this.currentNewPoleIndex - 1,
        );
        let targetPoleIndex = this.newPoles.getLower() + (this.firstPoleIndex + 1) * this.dimension;

        for (let schemeIndex = 1; schemeIndex <= length + depth; schemeIndex++) {
            targetPoleIndex = BSplineCurveKnotModification.copyPole(
                schemeIndex,
                length,
                depth,
                this.dimension,
                this.localPoles,
                0,
                targetPoleIndex,
                enlargedPoles,
            );
        }

        // insert the knot
        this.firstPoleIndex += depth;
        if (isSameKnot) {
            this.newMultiplicities.setValue(
                this.currentNewKnotIndex,
                this.newMultiplicities.getValue(this.currentNewKnotIndex) + depth,
            );
        } else {
            this.currentNewKnotIndex++;
            this.newKnots.setValue(this.currentNewKnotIndex, knot);
            this.newMultiplicities.setValue(this.currentNewKnotIndex, depth);
        }
    }

    /** Copies the poles and the knots that are after the last inserted knot. */
    public copyLastPolesAndKnots(): void {
        BSplineCurveKnotModification.copy(
            this.poles.getUpper() - this.currentPoleIndex + 1,
            Int32Array.of(this.currentPoleIndex),
            this.poles,
            Int32Array.of(this.currentNewPoleIndex),
            this.newPoles,
        );

        while (this.currentKnotIndex < this.knots.getUpper()) {
            this.currentKnotIndex++;
            this.currentNewKnotIndex++;
            this.newKnots.setValue(this.currentNewKnotIndex, this.knots.getValue(this.currentKnotIndex));
            this.newMultiplicities.setValue(
                this.currentNewKnotIndex,
                this.multiplicities.getValue(this.currentKnotIndex),
            );
        }
    }

    public getLocalKnots(): Float64Array {
        return this.localKnots;
    }

    public getLocalPoles(): Float64Array {
        return this.localPoles;
    }
}

/**
 * Changes the knots of a B-spline curve, and computes the poles that correspond to the new knots.
 *
 * Inserting knots and making a periodic curve not periodic do not change the shape. Removing a knot changes it by no more than a tolerance,
 * and trimming keeps a part of it. The scheme of de Boor, in both directions, is the common tool.
 *
 * It was part of the `BSplCLib` of OCCT.
 */
export class BSplineCurveKnotModification {
    /**
     * Computes the pole and knot counts after inserting insertedKnots with the given multiplicities.
     * Requests are grouped relative to the first knot in each group using epsilon,
     * with machine precision as the minimum tolerance.
     * add selects the sum of matching multiplicities when true and their maximum otherwise.
     * Returns false if insertedKnots is out of order or outside the knot range beyond epsilon.
     */
    public static prepareInsertKnots(
        degree: number,
        periodic: boolean,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        insertedKnots: RangedArrayOfDoubles,
        insertedMultiplicities: RangedArrayOfInts | null,
        numberOfPoles: Int32Array,
        numberOfKnots: Int32Array,
        tolerance: number,
        addMultiplicities = true,
    ): boolean {
        let firstKnotIndex: number;
        let lastKnotIndex: number;
        if (periodic) {
            firstKnotIndex = knots.getLower();
            lastKnotIndex = knots.getUpper();
        } else {
            firstKnotIndex = BSplineKnotAlgorithms.getFirstUKnotIndex(degree, multiplicities);
            lastKnotIndex = BSplineKnotAlgorithms.getLastUKnotIndex(degree, multiplicities);
        }
        const startExcess = knots.getValue(firstKnotIndex) - insertedKnots.getValue(insertedKnots.getLower());
        const endExcess = insertedKnots.getValue(insertedKnots.getUpper()) - knots.getValue(lastKnotIndex);
        if (startExcess > tolerance) {
            return false;
        }
        if (endExcess > tolerance) {
            return false;
        }

        // Check every request, including requests inside one tolerance group.
        for (let offset = 1; offset < insertedKnots.size(); ++offset) {
            if (insertedKnots.at(offset) < insertedKnots.at(offset - 1)) {
                return false;
            }
        }

        const counts = BSplineCurveKnotModification.traverseKnotInsertions(
            degree,
            periodic,
            knots,
            multiplicities,
            insertedKnots,
            insertedMultiplicities,
            tolerance,
            addMultiplicities,
            () => {},
        );
        numberOfKnots[0] = counts.getNumberOfKnots();
        numberOfPoles[0] = counts.getNumberOfPoles();

        return true;
    }

    public static insertKnots(
        degree: number,
        periodic: boolean,
        dimension: number,
        poles: RangedArrayOfDoubles,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        insertedKnots: RangedArrayOfDoubles,
        insertedMultiplicities: RangedArrayOfInts | null,
        newPoles: RangedArrayOfDoubles,
        newKnots: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
        tolerance: number,
        addMultiplicities?: boolean,
    ): void;
    public static insertKnots<Point>(
        degree: number,
        periodic: boolean,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        insertedKnots: RangedArrayOfDoubles,
        insertedMultiplicities: RangedArrayOfInts | null,
        newPoles: RangedArray<Point>,
        newWeights: RangedArrayOfDoubles | null,
        newKnots: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
        tolerance: number,
        addMultiplicities?: boolean,
    ): void;
    public static insertKnots(...args: unknown[]): void {
        if (typeof args[2] === "number") {
            BSplineCurveKnotModification.insertKnotsOfCoordinates(
                ...(args as [
                    degree: number,
                    periodic: boolean,
                    dimension: number,
                    poles: RangedArrayOfDoubles,
                    knots: RangedArrayOfDoubles,
                    multiplicities: RangedArrayOfInts,
                    insertedKnots: RangedArrayOfDoubles,
                    insertedMultiplicities: RangedArrayOfInts | null,
                    newPoles: RangedArrayOfDoubles,
                    newKnots: RangedArrayOfDoubles,
                    newMultiplicities: RangedArrayOfInts,
                    tolerance: number,
                    addMultiplicities?: boolean,
                ]),
            );
            return;
        }
        BSplineCurveKnotModification.insertKnotsOfRangedPoles(
            ...(args as [
                degree: number,
                periodic: boolean,
                poles: RangedArray<Vector3Dd>,
                weights: RangedArrayOfDoubles | null,
                knots: RangedArrayOfDoubles,
                multiplicities: RangedArrayOfInts,
                insertedKnots: RangedArrayOfDoubles,
                insertedMultiplicities: RangedArrayOfInts | null,
                newPoles: RangedArray<Vector3Dd>,
                newWeights: RangedArrayOfDoubles | null,
                newKnots: RangedArrayOfDoubles,
                newMultiplicities: RangedArrayOfInts,
                tolerance: number,
                addMultiplicities?: boolean,
            ]),
        );
    }

    private static insertKnotsOfCoordinates(
        degree: number,
        periodic: boolean,
        dimension: number,
        poles: RangedArrayOfDoubles,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        insertedKnots: RangedArrayOfDoubles,
        insertedMultiplicities: RangedArrayOfInts | null,
        newPoles: RangedArrayOfDoubles,
        newKnots: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
        tolerance: number,
        addMultiplicities = true,
    ): void {
        const inserter = new KnotInserter(
            degree,
            periodic,
            dimension,
            poles,
            knots,
            multiplicities,
            newPoles,
            newKnots,
            newMultiplicities,
        );
        const counts = BSplineCurveKnotModification.traverseKnotInsertions(
            degree,
            periodic,
            knots,
            multiplicities,
            insertedKnots,
            insertedMultiplicities,
            tolerance,
            addMultiplicities,
            (oldKnotIndex, knot, isSameKnot, length, depth) =>
                inserter.insert(oldKnotIndex, knot, isSameKnot, length, depth),
        );
        let seamMultiplicity = counts.getFirstMultiplicity();

        // copy the last poles and knots
        inserter.copyLastPolesAndKnots();

        // process the first-last knot
        // on periodic curves
        if (seamMultiplicity > 0) {
            const currentNewKnotIndex = newKnots.getLower();
            if (newMultiplicities.getValue(currentNewKnotIndex) + seamMultiplicity > degree) {
                seamMultiplicity = degree - newMultiplicities.getValue(currentNewKnotIndex);
            }
            if (seamMultiplicity > 0) {
                const length = degree - newMultiplicities.getValue(currentNewKnotIndex);
                const depth = seamMultiplicity;
                const localKnots = inserter.getLocalKnots();
                const localPoles = inserter.getLocalPoles();

                BSplineKnotAlgorithms.buildKnots(
                    degree,
                    currentNewKnotIndex,
                    periodic,
                    newKnots,
                    newMultiplicities,
                    localKnots,
                    0,
                );
                const currentPoles = new RangedArrayOfDoubles(
                    newPoles.getData(),
                    newPoles.getPosition(newPoles.getLower()),
                    newPoles.getLower(),
                    newPoles.getUpper() - depth * dimension,
                );
                BSplineCurveKnotModification.buildDeBoorPoles(0, length, dimension, currentPoles, localPoles, 0);
                BSplineCurveKnotModification.applyDeBoorScheme(
                    newKnots.getValue(currentNewKnotIndex),
                    degree,
                    localKnots,
                    0,
                    dimension,
                    localPoles,
                    0,
                    depth,
                    length,
                );

                // copy the new poles
                // but rotate them with depth
                let targetPoleIndex = newPoles.getLower();

                for (let schemeIndex = depth; schemeIndex < length + depth; schemeIndex++) {
                    targetPoleIndex = BSplineCurveKnotModification.copyPole(
                        schemeIndex,
                        length,
                        depth,
                        dimension,
                        localPoles,
                        0,
                        targetPoleIndex,
                        newPoles,
                    );
                }

                targetPoleIndex = newPoles.getUpper() - depth * dimension + 1;

                for (let schemeIndex = 0; schemeIndex < depth; schemeIndex++) {
                    targetPoleIndex = BSplineCurveKnotModification.copyPole(
                        schemeIndex,
                        length,
                        depth,
                        dimension,
                        localPoles,
                        0,
                        targetPoleIndex,
                        newPoles,
                    );
                }

                newMultiplicities.setValue(
                    newMultiplicities.getLower(),
                    newMultiplicities.getValue(newMultiplicities.getLower()) + depth,
                );
                newMultiplicities.setValue(
                    newMultiplicities.getUpper(),
                    newMultiplicities.getValue(newMultiplicities.getUpper()) + depth,
                );
            }
        }
    }

    private static insertKnotsOfRangedPoles<Point>(
        degree: number,
        periodic: boolean,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        insertedKnots: RangedArrayOfDoubles,
        insertedMultiplicities: RangedArrayOfInts | null,
        newPoles: RangedArray<Point>,
        newWeights: RangedArrayOfDoubles | null,
        newKnots: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
        tolerance: number,
        addMultiplicities = true,
    ): void {
        BSplineCurveKnotModification.insertKnotsOfPoints(
            degree,
            periodic,
            poles,
            weights,
            knots,
            multiplicities,
            insertedKnots,
            insertedMultiplicities,
            newPoles,
            newWeights,
            newKnots,
            newMultiplicities,
            tolerance,
            addMultiplicities,
        );
    }

    public static removeKnot(
        index: number,
        multiplicity: number,
        degree: number,
        periodic: boolean,
        dimension: number,
        poles: RangedArrayOfDoubles,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        newPoles: RangedArrayOfDoubles,
        newKnots: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
        tolerance: number,
    ): boolean;
    public static removeKnot<Point>(
        index: number,
        multiplicity: number,
        degree: number,
        periodic: boolean,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        newPoles: RangedArray<Point>,
        newWeights: RangedArrayOfDoubles | null,
        newKnots: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
        tolerance: number,
    ): boolean;
    public static removeKnot(...args: unknown[]): boolean {
        if (typeof args[4] === "number") {
            return BSplineCurveKnotModification.removeKnotOfCoordinates(
                ...(args as [
                    index: number,
                    multiplicity: number,
                    degree: number,
                    periodic: boolean,
                    dimension: number,
                    poles: RangedArrayOfDoubles,
                    knots: RangedArrayOfDoubles,
                    multiplicities: RangedArrayOfInts,
                    newPoles: RangedArrayOfDoubles,
                    newKnots: RangedArrayOfDoubles,
                    newMultiplicities: RangedArrayOfInts,
                    tolerance: number,
                ]),
            );
        }
        return BSplineCurveKnotModification.removeKnotOfRangedPoles(
            ...(args as [
                index: number,
                multiplicity: number,
                degree: number,
                periodic: boolean,
                poles: RangedArray<Vector3Dd>,
                weights: RangedArrayOfDoubles | null,
                knots: RangedArrayOfDoubles,
                multiplicities: RangedArrayOfInts,
                newPoles: RangedArray<Vector3Dd>,
                newWeights: RangedArrayOfDoubles | null,
                newKnots: RangedArrayOfDoubles,
                newMultiplicities: RangedArrayOfInts,
                tolerance: number,
            ]),
        );
    }

    private static removeKnotOfCoordinates(
        index: number,
        multiplicity: number,
        degree: number,
        periodic: boolean,
        dimension: number,
        poles: RangedArrayOfDoubles,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        newPoles: RangedArrayOfDoubles,
        newKnots: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
        tolerance: number,
    ): boolean {
        let numberOfCopiedCoordinates: number;

        let removedKnotIndex = index;

        // protection
        let firstKnotIndex: number;
        let lastKnotIndex: number;
        if (periodic) {
            firstKnotIndex = knots.getLower();
            lastKnotIndex = knots.getUpper();
        } else {
            firstKnotIndex = BSplineKnotAlgorithms.getFirstUKnotIndex(degree, multiplicities) + 1;
            lastKnotIndex = BSplineKnotAlgorithms.getLastUKnotIndex(degree, multiplicities) - 1;
        }
        if (index < firstKnotIndex) {
            return false;
        }
        if (index > lastKnotIndex) {
            return false;
        }

        if (periodic && index === firstKnotIndex) {
            removedKnotIndex = lastKnotIndex;
        }

        const depth = multiplicities.getValue(removedKnotIndex) - multiplicity;
        const length = degree - multiplicity;

        if (periodic) {
            // the knots that stay must be enough for the degree
            const isLastKnot = removedKnotIndex === lastKnotIndex;
            let sumOfMultiplicities = -depth;
            for (let knotIndex = firstKnotIndex; knotIndex < lastKnotIndex; knotIndex++) {
                sumOfMultiplicities += multiplicities.getValue(knotIndex);
            }
            const endMultiplicity = !isLastKnot
                ? multiplicities.getValue(firstKnotIndex)
                : multiplicity > 0
                  ? multiplicity
                  : multiplicities.getValue(firstKnotIndex + 1);
            if (
                sumOfMultiplicities <= 0 ||
                sumOfMultiplicities + endMultiplicity <= degree ||
                (multiplicity === 0 && lastKnotIndex - firstKnotIndex < 2)
            ) {
                return false;
            }
        }

        const numberOfKnots = 4 * degree;
        const localKnots = new Float64Array(numberOfKnots);
        const numberOfCoordinates = (2 * degree + 1) * dimension;
        const localPoles = new Float64Array(numberOfCoordinates);

        // build the knots for inverse De Boor scheme
        // the new sequence of knots
        // is obtained from the knots at index-1 and index
        BSplineKnotAlgorithms.buildKnots(degree, removedKnotIndex - 1, periodic, knots, multiplicities, localKnots, 0);
        let firstPoleIndex = BSplineKnotAlgorithms.getPoleIndex(degree, removedKnotIndex - 1, periodic, multiplicities);
        BSplineKnotAlgorithms.buildKnots(
            degree,
            removedKnotIndex,
            periodic,
            knots,
            multiplicities,
            localKnots,
            2 * degree,
        );

        firstPoleIndex += multiplicity;

        for (let localKnotIndex = 0; localKnotIndex < degree - multiplicity; localKnotIndex++) {
            localKnots[localKnotIndex] = localKnots[localKnotIndex + multiplicity]!;
        }

        for (let localKnotIndex = degree - multiplicity; localKnotIndex < 2 * degree; localKnotIndex++) {
            localKnots[localKnotIndex] = localKnots[2 * degree + localKnotIndex]!;
        }

        // build the poles for inverse De Boor scheme
        const sourcePoleIndex = Int32Array.of(poles.getLower() + firstPoleIndex * dimension);

        for (let schemeIndex = 0; schemeIndex <= length + depth; schemeIndex++) {
            const localPoleIndex = dimension * BSplineCurveKnotModification.getDeBoorIndex(schemeIndex, length, depth);

            for (let coordinate = 0; coordinate < dimension; coordinate++) {
                localPoles[localPoleIndex + coordinate] = poles.getValue(sourcePoleIndex[0]! + coordinate);
            }
            sourcePoleIndex[0]! += dimension;
            if (sourcePoleIndex[0]! > poles.getUpper()) {
                sourcePoleIndex[0] = poles.getLower();
            }
        }

        // Inverse De Boor scheme
        const isRemoved = BSplineCurveKnotModification.applyInverseDeBoorScheme(
            knots.getValue(removedKnotIndex),
            degree,
            localKnots,
            0,
            dimension,
            localPoles,
            0,
            depth,
            length,
            tolerance,
        );

        // copy the results
        if (isRemoved) {
            // poles
            sourcePoleIndex[0] = poles.getLower();
            const targetPoleIndex = Int32Array.of(newPoles.getLower());

            // unmodified poles before
            BSplineCurveKnotModification.copy(
                (firstPoleIndex + 1) * dimension,
                sourcePoleIndex,
                poles,
                targetPoleIndex,
                newPoles,
            );

            // modified
            for (let schemeIndex = 1; schemeIndex <= length; schemeIndex++) {
                targetPoleIndex[0] = BSplineCurveKnotModification.copyPole(
                    schemeIndex,
                    length,
                    0,
                    dimension,
                    localPoles,
                    0,
                    targetPoleIndex[0]!,
                    newPoles,
                );
            }
            sourcePoleIndex[0]! += (length + depth) * dimension;

            // unmodified poles after
            if (sourcePoleIndex[0]! !== poles.getLower()) {
                numberOfCopiedCoordinates = poles.getUpper() - sourcePoleIndex[0]! + 1;
                BSplineCurveKnotModification.copy(
                    numberOfCopiedCoordinates,
                    sourcePoleIndex,
                    poles,
                    targetPoleIndex,
                    newPoles,
                );
            }

            // knots and multiplicities
            if (multiplicity > 0) {
                newKnots.assign(knots);
                newMultiplicities.assign(multiplicities);
                newMultiplicities.setValue(removedKnotIndex, multiplicity);
                if (periodic) {
                    if (removedKnotIndex === firstKnotIndex) {
                        newMultiplicities.setValue(lastKnotIndex, multiplicity);
                    }
                    if (removedKnotIndex === lastKnotIndex) {
                        newMultiplicities.setValue(firstKnotIndex, multiplicity);
                    }
                }
            } else {
                if (!periodic || (removedKnotIndex !== firstKnotIndex && removedKnotIndex !== lastKnotIndex)) {
                    for (let knotIndex = knots.getLower(); knotIndex < removedKnotIndex; knotIndex++) {
                        newKnots.setValue(knotIndex, knots.getValue(knotIndex));
                        newMultiplicities.setValue(knotIndex, multiplicities.getValue(knotIndex));
                    }

                    for (let knotIndex = removedKnotIndex + 1; knotIndex <= knots.getUpper(); knotIndex++) {
                        newKnots.setValue(knotIndex - 1, knots.getValue(knotIndex));
                        newMultiplicities.setValue(knotIndex - 1, multiplicities.getValue(knotIndex));
                    }
                } else {
                    // The interesting case of a periodic curve
                    // where the first and last knot is removed.
                    for (let knotIndex = firstKnotIndex; knotIndex < lastKnotIndex - 1; knotIndex++) {
                        newKnots.setValue(knotIndex, knots.getValue(knotIndex + 1));
                        newMultiplicities.setValue(knotIndex, multiplicities.getValue(knotIndex + 1));
                    }
                    newKnots.setValue(
                        lastKnotIndex - 1,
                        newKnots.getValue(firstKnotIndex) +
                            knots.getValue(lastKnotIndex) -
                            knots.getValue(firstKnotIndex),
                    );
                    newMultiplicities.setValue(lastKnotIndex - 1, newMultiplicities.getValue(firstKnotIndex));
                }
            }
        }

        return isRemoved;
    }

    private static removeKnotOfRangedPoles<Point>(
        index: number,
        multiplicity: number,
        degree: number,
        periodic: boolean,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        newPoles: RangedArray<Point>,
        newWeights: RangedArrayOfDoubles | null,
        newKnots: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
        tolerance: number,
    ): boolean {
        return BSplineCurveKnotModification.removeKnotOfPoints(
            index,
            multiplicity,
            degree,
            periodic,
            poles,
            weights,
            knots,
            multiplicities,
            newPoles,
            newWeights,
            newKnots,
            newMultiplicities,
            tolerance,
        );
    }

    /**
     * Set in <numberOfKnots> and <numberOfPoles> the number of Knots and
     * Poles of the NotPeriodic Curve identical at the
     * periodic curve with a degree <degree>, a
     * knots-distribution with Multiplicities <multiplicities>.
     */
    public static prepareUnperiodize(
        degree: number,
        multiplicities: RangedArrayOfInts,
        numberOfKnots: Int32Array,
        numberOfPoles: Int32Array,
    ): void {
        // initialize numberOfKnots and numberOfPoles
        numberOfKnots[0] = multiplicities.getLength();
        numberOfPoles[0] = -degree - 1;

        for (let knotIndex = multiplicities.getLower(); knotIndex <= multiplicities.getUpper(); knotIndex++) {
            numberOfPoles[0]! += multiplicities.getValue(knotIndex);
        }

        // Add knots at the beginning of the curve to raise Multiplicities
        // to Degre + 1;
        let multiplicitySum = multiplicities.getValue(multiplicities.getLower());
        let wrappedKnotIndex = multiplicities.getUpper() - 1;

        while (multiplicitySum < degree + 1) {
            multiplicitySum += multiplicities.getValue(wrappedKnotIndex);
            numberOfPoles[0]! += multiplicities.getValue(wrappedKnotIndex);
            wrappedKnotIndex--;
            numberOfKnots[0]!++;
        }
        // We must add exactly until degree + 1 ->
        //    Suppress the excedent.
        if (multiplicitySum > degree + 1) {
            numberOfPoles[0]! -= multiplicitySum - degree - 1;
        }

        // Add knots at the end of the curve to raise Multiplicities
        // to Degre + 1;
        multiplicitySum = multiplicities.getValue(multiplicities.getUpper());
        wrappedKnotIndex = multiplicities.getLower() + 1;

        while (multiplicitySum < degree + 1) {
            multiplicitySum += multiplicities.getValue(wrappedKnotIndex);
            numberOfPoles[0]! += multiplicities.getValue(wrappedKnotIndex);
            wrappedKnotIndex++;
            numberOfKnots[0]!++;
        }
        // We must add exactly until degree + 1 ->
        //    Suppress the excedent.
        if (multiplicitySum > degree + 1) {
            numberOfPoles[0]! -= multiplicitySum - degree - 1;
        }
    }

    public static unperiodize(
        degree: number,
        dimension: number,
        multiplicities: RangedArrayOfInts,
        knots: RangedArrayOfDoubles,
        poles: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
        newKnots: RangedArrayOfDoubles,
        newPoles: RangedArrayOfDoubles,
    ): void;
    public static unperiodize<Point>(
        degree: number,
        multiplicities: RangedArrayOfInts,
        knots: RangedArrayOfDoubles,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        newMultiplicities: RangedArrayOfInts,
        newKnots: RangedArrayOfDoubles,
        newPoles: RangedArray<Point>,
        newWeights: RangedArrayOfDoubles | null,
    ): void;
    public static unperiodize(...args: unknown[]): void {
        if (typeof args[1] === "number") {
            BSplineCurveKnotModification.unperiodizeOfCoordinates(
                ...(args as [
                    degree: number,
                    dimension: number,
                    multiplicities: RangedArrayOfInts,
                    knots: RangedArrayOfDoubles,
                    poles: RangedArrayOfDoubles,
                    newMultiplicities: RangedArrayOfInts,
                    newKnots: RangedArrayOfDoubles,
                    newPoles: RangedArrayOfDoubles,
                ]),
            );
            return;
        }
        BSplineCurveKnotModification.unperiodizeOfRangedPoles(
            ...(args as [
                degree: number,
                multiplicities: RangedArrayOfInts,
                knots: RangedArrayOfDoubles,
                poles: RangedArray<Vector3Dd>,
                weights: RangedArrayOfDoubles | null,
                newMultiplicities: RangedArrayOfInts,
                newKnots: RangedArrayOfDoubles,
                newPoles: RangedArray<Vector3Dd>,
                newWeights: RangedArrayOfDoubles,
            ]),
        );
    }

    private static unperiodizeOfCoordinates(
        degree: number,
        dimension: number,
        multiplicities: RangedArrayOfInts,
        knots: RangedArrayOfDoubles,
        poles: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
        newKnots: RangedArrayOfDoubles,
        newPoles: RangedArrayOfDoubles,
    ): void {
        let numberOfStartKnots = 0;
        // evaluation of index : number of knots to insert before knot(1) to
        // raise sum of multiplicities to <degree + 1>
        let multiplicitySum = multiplicities.getValue(multiplicities.getLower());
        let wrappedKnotIndex = multiplicities.getUpper() - 1;

        while (multiplicitySum < degree + 1) {
            multiplicitySum += multiplicities.getValue(wrappedKnotIndex);
            wrappedKnotIndex--;
            numberOfStartKnots++;
        }

        const period = knots.getValue(knots.getUpper()) - knots.getValue(knots.getLower());

        // set the 'interior' knots;
        for (let knotIndex = 1; knotIndex <= knots.getLength(); knotIndex++) {
            newKnots.setValue(knotIndex + numberOfStartKnots, knots.getValue(knotIndex));
            newMultiplicities.setValue(knotIndex + numberOfStartKnots, multiplicities.getValue(knotIndex));
        }

        // set the 'starting' knots;
        for (let knotIndex = 1; knotIndex <= numberOfStartKnots; knotIndex++) {
            newKnots.setValue(knotIndex, newKnots.getValue(knotIndex + knots.getLength() - 1) - period);
            newMultiplicities.setValue(knotIndex, newMultiplicities.getValue(knotIndex + knots.getLength() - 1));
        }
        newMultiplicities.setValue(1, newMultiplicities.getValue(1) - (multiplicitySum - degree - 1));

        // set the 'ending' knots;
        multiplicitySum = newMultiplicities.getValue(numberOfStartKnots + knots.getLength());

        for (
            let knotIndex = knots.getLength() + numberOfStartKnots + 1;
            knotIndex <= newKnots.getLength();
            knotIndex++
        ) {
            newKnots.setValue(knotIndex, newKnots.getValue(knotIndex - knots.getLength() + 1) + period);
            newMultiplicities.setValue(knotIndex, newMultiplicities.getValue(knotIndex - knots.getLength() + 1));
            multiplicitySum += newMultiplicities.getValue(knotIndex - knots.getLength() + 1);
        }
        newMultiplicities.setValue(
            newMultiplicities.getLength(),
            newMultiplicities.getValue(newMultiplicities.getLength()) - (multiplicitySum - degree - 1),
        );

        for (let coordinateIndex = 1; coordinateIndex <= newPoles.getLength(); coordinateIndex++) {
            newPoles.setValue(coordinateIndex, poles.getValue(((coordinateIndex - 1) % poles.getLength()) + 1));
        }
    }

    private static unperiodizeOfRangedPoles<Point>(
        degree: number,
        multiplicities: RangedArrayOfInts,
        knots: RangedArrayOfDoubles,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        newMultiplicities: RangedArrayOfInts,
        newKnots: RangedArrayOfDoubles,
        newPoles: RangedArray<Point>,
        newWeights: RangedArrayOfDoubles | null,
    ): void {
        BSplineCurveKnotModification.unperiodizePoints(
            degree,
            multiplicities,
            knots,
            poles,
            weights,
            newMultiplicities,
            newKnots,
            newPoles,
            newWeights,
        );
    }

    public static trim(
        degree: number,
        periodic: boolean,
        dimension: number,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        poles: RangedArrayOfDoubles,
        firstParameter: number,
        lastParameter: number,
        newKnots: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
        newPoles: RangedArrayOfDoubles,
    ): void;
    public static trim<Point>(
        degree: number,
        periodic: boolean,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        firstParameter: number,
        lastParameter: number,
        newKnots: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
        newPoles: RangedArray<Point>,
        newWeights: RangedArrayOfDoubles | null,
    ): void;
    public static trim(...args: unknown[]): void {
        if (typeof args[2] === "number") {
            BSplineCurveKnotModification.trimOfCoordinates(
                ...(args as [
                    degree: number,
                    periodic: boolean,
                    dimension: number,
                    knots: RangedArrayOfDoubles,
                    multiplicities: RangedArrayOfInts,
                    poles: RangedArrayOfDoubles,
                    firstParameter: number,
                    lastParameter: number,
                    newKnots: RangedArrayOfDoubles,
                    newMultiplicities: RangedArrayOfInts,
                    newPoles: RangedArrayOfDoubles,
                ]),
            );
            return;
        }
        BSplineCurveKnotModification.trimOfRangedPoles(
            ...(args as [
                degree: number,
                periodic: boolean,
                knots: RangedArrayOfDoubles,
                multiplicities: RangedArrayOfInts,
                poles: RangedArray<Vector3Dd>,
                weights: RangedArrayOfDoubles | null,
                firstParameter: number,
                lastParameter: number,
                newKnots: RangedArrayOfDoubles,
                newMultiplicities: RangedArrayOfInts,
                newPoles: RangedArray<Vector3Dd>,
                newWeights: RangedArrayOfDoubles,
            ]),
        );
    }

    private static trimOfCoordinates(
        degree: number,
        periodic: boolean,
        dimension: number,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        poles: RangedArrayOfDoubles,
        firstParameter: number,
        lastParameter: number,
        newKnots: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
        newPoles: RangedArrayOfDoubles,
    ): void {
        const numberOfPoles = Int32Array.of(0);
        const numberOfKnots = Int32Array.of(0);
        const trimKnotArray = Float64Array.of(firstParameter, lastParameter);
        const trimMultiplicityArray = Int32Array.of(degree, degree);
        const trimKnots = new RangedArrayOfDoubles(trimKnotArray, 0, 1, 2);
        const trimMultiplicities = new RangedArrayOfInts(trimMultiplicityArray, 0, 1, 2);
        if (
            !BSplineCurveKnotModification.prepareInsertKnots(
                degree,
                periodic,
                knots,
                multiplicities,
                trimKnots,
                trimMultiplicities,
                numberOfPoles,
                numberOfKnots,
                JavaMath.ulp(firstParameter),
                false,
            )
        ) {
            throw new IndexOutOfBoundsException();
        }

        const refinedPoles = new RangedArrayOfDoubles(1, numberOfPoles[0]! * dimension);
        const refinedKnots = new RangedArrayOfDoubles(1, numberOfKnots[0]!);
        const refinedMultiplicities = new RangedArrayOfInts(1, numberOfKnots[0]!);

        //
        // do not allow the multiplicities to Add : they must be less than degree
        //
        BSplineCurveKnotModification.insertKnots(
            degree,
            periodic,
            dimension,
            poles,
            knots,
            multiplicities,
            trimKnots,
            trimMultiplicities,
            refinedPoles,
            refinedKnots,
            refinedMultiplicities,
            JavaMath.ulp(firstParameter),
            false,
        );

        // find in refinedPoles the index of the pole corresponding to U1
        const firstKnotIndex = Int32Array.of(0);
        const newFirstParameter = new Float64Array(1);
        BSplineKnotAlgorithms.locateParameter(
            degree,
            refinedKnots,
            refinedMultiplicities,
            firstParameter,
            periodic,
            refinedKnots.getLower(),
            refinedKnots.getUpper(),
            firstKnotIndex,
            newFirstParameter,
        );
        let firstCoordinateIndex = BSplineKnotAlgorithms.getPoleIndex(
            degree,
            firstKnotIndex[0]!,
            periodic,
            refinedMultiplicities,
        );
        firstCoordinateIndex *= dimension;

        for (let coordinateIndex = 1; coordinateIndex <= newPoles.getLength(); coordinateIndex++) {
            newPoles.setValue(coordinateIndex, refinedPoles.getValue(firstCoordinateIndex + coordinateIndex));
        }

        for (let knotIndex = 1; knotIndex <= newKnots.getLength(); knotIndex++) {
            newKnots.setValue(knotIndex, refinedKnots.getValue(firstKnotIndex[0]! + knotIndex - 1));
            newMultiplicities.setValue(knotIndex, refinedMultiplicities.getValue(firstKnotIndex[0]! + knotIndex - 1));
        }
        newMultiplicities.setValue(1, Math.min(degree, newMultiplicities.getValue(1)) + 1);
        newMultiplicities.setValue(
            newMultiplicities.getLength(),
            Math.min(degree, newMultiplicities.getValue(newMultiplicities.getLength())) + 1,
        );
    }

    private static trimOfRangedPoles<Point>(
        degree: number,
        periodic: boolean,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        firstParameter: number,
        lastParameter: number,
        newKnots: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
        newPoles: RangedArray<Point>,
        newWeights: RangedArrayOfDoubles | null,
    ): void {
        BSplineCurveKnotModification.trimPoints(
            degree,
            periodic,
            knots,
            multiplicities,
            poles,
            weights,
            firstParameter,
            lastParameter,
            newKnots,
            newMultiplicities,
            newPoles,
            newWeights,
        );
    }

    /**
     * Performs the De Boor algorithm at parameter <U> with
     * the given <degree> and the array of <knots> on the
     * poles <poles> of dimension <dimension>. The schema
     * is computed until level <depth> on a basis of
     * <length+1> poles.
     *
     * * knots is an array of reals of length:
     *
     * <length> + <degree>
     *
     * * poles is an array of reals of length:
     *
     * (2 * <length> + 1) * <dimension>
     *
     * The poles values must be set in the array at the
     * positions.
     *
     * 0..dimension,
     *
     * 2 * dimension ..
     * 3 * dimension
     *
     * 4 * dimension ..
     * 5 * dimension
     *
     * ...
     *
     * The results are found in the array poles depending
     * on the depth. (See the method copyPole).
     */
    public static applyDeBoorScheme(
        parameter: number,
        degree: number,
        knots: Float64Array,
        knotsOffset: number,
        dimension: number,
        poles: Float64Array,
        polesOffset: number,
        depth: number,
        length: number,
    ): void {
        //
        // Compute the values
        //
        //  P(i,j) (U).
        //
        // for i = 0 to depth,
        // j = 0 to length - i
        //
        //  The De Boor scheme is :
        //
        //  P(0,j) = pole(j)
        //  P(i,j) = x * P(i-1,j) + (1-x) * P(i-1,j+1)
        //
        //    where x = (knot(i+j+degree) - U) / (knot(i+j+degree) - knot(i+j))
        //
        //
        //  The values are stored in the array poles
        //  They are alternatively written if the odd and even positions.
        //
        //  The successives contents of the array are
        //   ***** means uninitialised, l = degree + length
        //
        //  P(0,0) ****** P(0,1) ...... P(0,l-1) ******** P(0,l)
        //  P(0,0) P(1,0) P(0,1) ...... P(0,l-1) P(1,l-1) P(0,l)
        //  P(0,0) P(1,0) P(2,0) ...... P(2,l-1) P(1,l-1) P(0,l)
        //
        const knotArray = knots;
        const knotArrayOffset = knotsOffset;
        const rowStart = poles;
        let rowStartOffset = polesOffset - 2 * dimension;
        // the steps of recursion
        for (let step = 0; step < depth; step++) {
            rowStartOffset += dimension;
            const pole = rowStart;
            let poleOffset = rowStartOffset;
            // compute the new row of poles
            for (let column = step; column < length; column++) {
                poleOffset += 2 * dimension;
                // coefficient
                const leftWeight =
                    (knotArray[knotArrayOffset + column + degree - step]! - parameter) /
                    (knotArray[knotArrayOffset + column + degree - step]! - knotArray[knotArrayOffset + column]!);
                const rightWeight = 1 - leftWeight;
                // Value
                // P(i,j) = X * P(i-1,j) + (1-X) * P(i-1,j+1)
                for (let coordinate = 0; coordinate < dimension; coordinate++) {
                    pole[poleOffset + coordinate] =
                        leftWeight * pole[poleOffset + coordinate - dimension]! +
                        rightWeight * pole[poleOffset + coordinate + dimension]!;
                }
            }
        }
    }

    /**
     * Compute the content of Pole before the applyDeBoorScheme.
     * This method is used to remove poles.
     *
     * U is the poles to remove, knots should contains the
     * knots of the curve after knot removal.
     *
     * The first and last poles do not change, the other
     * poles are computed by averaging two possible values.
     * The distance between the two possible poles is
     * computed, if it is higher than <tolerance> False is
     * returned.
     */
    private static applyInverseDeBoorScheme(
        parameter: number,
        degree: number,
        knots: Float64Array,
        knotsOffset: number,
        dimension: number,
        poles: Float64Array,
        polesOffset: number,
        depth: number,
        length: number,
        tolerance: number,
    ): boolean {
        // do the De Boor scheme reverted.
        const knotArray = knots;
        const knotArrayOffset = knotsOffset;
        let rebuiltCoordinate: number;
        let leftWeight: number;
        let rightWeight: number;
        const rowStart = poles;
        let rowStartOffset = polesOffset + (depth - 1) * dimension;

        // Test the special case length = 1
        // only verification of the central point
        if (length === 1) {
            leftWeight =
                (knotArray[knotArrayOffset + degree]! - parameter) /
                (knotArray[knotArrayOffset + degree]! - knotArray[knotArrayOffset]!);
            rightWeight = 1 - leftWeight;

            for (let coordinate = 0; coordinate < dimension; coordinate++) {
                rebuiltCoordinate =
                    leftWeight * rowStart[rowStartOffset + coordinate]! +
                    rightWeight * rowStart[rowStartOffset + coordinate + 2 * dimension]!;
                if (Math.abs(rebuiltCoordinate - rowStart[rowStartOffset + coordinate + dimension]!) > tolerance) {
                    return false;
                }
            }
            return true;
        }

        // General case
        // the steps of recursion
        for (let step = depth - 1; step >= 0; step--) {
            rowStartOffset -= dimension;
            const pole = rowStart;
            let poleOffset = rowStartOffset;

            // first step from left to right
            for (let column = step; column < length - 1; column++) {
                poleOffset += 2 * dimension;

                leftWeight =
                    (knotArray[knotArrayOffset + column + degree - step]! - parameter) /
                    (knotArray[knotArrayOffset + column + degree - step]! - knotArray[knotArrayOffset + column]!);
                rightWeight = 1 - leftWeight;

                for (let coordinate = 0; coordinate < dimension; coordinate++) {
                    pole[poleOffset + coordinate + dimension] =
                        (pole[poleOffset + coordinate]! - leftWeight * pole[poleOffset + coordinate - dimension]!) /
                        rightWeight;
                }
            }

            // second step from right to left
            poleOffset += 4 * dimension;
            const halfLength = Math.trunc((length - 1 + step) / 2);
            //
            // only do half of the way from right to left
            // otherwise it start degenerating because of
            // overflows
            //
            for (let column = length - 1; column > halfLength; column--) {
                poleOffset -= 2 * dimension;

                // coefficient
                leftWeight =
                    (knotArray[knotArrayOffset + column + degree - step]! - parameter) /
                    (knotArray[knotArrayOffset + column + degree - step]! - knotArray[knotArrayOffset + column]!);
                rightWeight = 1 - leftWeight;

                for (let coordinate = 0; coordinate < dimension; coordinate++) {
                    rebuiltCoordinate =
                        (pole[poleOffset + coordinate]! - rightWeight * pole[poleOffset + coordinate + dimension]!) /
                        leftWeight;
                    if (Math.abs(rebuiltCoordinate - pole[poleOffset + coordinate - dimension]!) > tolerance) {
                        return false;
                    }
                    pole[poleOffset + coordinate - dimension]! += rebuiltCoordinate;
                    pole[poleOffset + coordinate - dimension]! /= 2;
                }
            }
        }
        return true;
    }

    /**
     * Copy in <localPoles> poles for the De Boor scheme of <dimension>.
     * Starting from <index> * <dimension>, copy
     * <length+1> poles.
     */
    public static buildDeBoorPoles(
        index: number,
        length: number,
        dimension: number,
        poles: RangedArrayOfDoubles,
        localPoles: Float64Array,
        localPolesOffset: number,
    ): void {
        const localPole = localPoles;
        let localPoleOffset = localPolesOffset;
        let sourceIndex = poles.getLower() + index * dimension;

        for (let poleIndex = 0; poleIndex < length + 1; poleIndex++) {
            for (let coordinate = 0; coordinate < dimension; coordinate++) {
                localPole[localPoleOffset + coordinate] = poles.getValue(sourceIndex);
                sourceIndex++;
                if (sourceIndex > poles.getUpper()) {
                    sourceIndex = poles.getLower();
                }
            }
            localPoleOffset += 2 * dimension;
        }
    }

    /**
     * Returns the index in the De Boor result array of the
     * poles <index>. If the De Boor algorithm was perform
     * with <length> and <depth>.
     */
    private static getDeBoorIndex(index: number, length: number, depth: number): number {
        if (index <= depth) {
            return index;
        }
        if (index <= length) {
            return 2 * index - depth;
        }
        return length + index - depth;
    }

    /**
     * Copy the pole at position <index> in the De Boor
     * scheme of dimension <dimension> to <position> in
     * the array <poles>. <position> is updated.
     */
    public static copyPole(
        index: number,
        length: number,
        depth: number,
        dimension: number,
        localPoles: Float64Array,
        localPolesOffset: number,
        targetIndex: number,
        poles: RangedArrayOfDoubles,
    ): number {
        const pole = localPoles;
        const poleOffset =
            localPolesOffset + BSplineCurveKnotModification.getDeBoorIndex(index, length, depth) * dimension;

        for (let coordinate = 0; coordinate < dimension; coordinate++) {
            poles.setValue(targetIndex, pole[poleOffset + coordinate]!);
            targetIndex++;
        }
        if (targetIndex > poles.getUpper()) {
            targetIndex = poles.getLower();
        }
        return targetIndex;
    }

    /**
     * Sizing and insertion must group the same knots. Compare each request with the first
     * knot in its group because equality within a tolerance is not transitive.
     */
    private static traverseKnotInsertions(
        degree: number,
        periodic: boolean,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        insertedKnots: RangedArrayOfDoubles,
        insertedMultiplicities: RangedArrayOfInts | null,
        tolerance: number,
        addMultiplicities: boolean,
        insertion: KnotInsertion,
    ): KnotInsertionCounts {
        const counts = new KnotInsertionCounts(
            BSplineKnotAlgorithms.getNumberOfPoles(degree, periodic, multiplicities),
            knots.getLength(),
            0,
        );
        let oldKnotIndex = knots.getLower() - 1;
        let lastKnot = 0.0;
        let lastMultiplicity = 0;
        let hasLastKnot = false;
        let isOldKnot = false;
        for (let insertedIndex = insertedKnots.getLower(); insertedIndex <= insertedKnots.getUpper(); ++insertedIndex) {
            const knot = insertedKnots.getValue(insertedIndex);
            const knotTolerance = Math.max(tolerance, JavaMath.ulp(knot));
            let multiplicity = BSplineCurveKnotModification.getRequestedMultiplicity(
                insertedMultiplicities,
                insertedIndex,
                degree,
            );
            while (
                insertedIndex < insertedKnots.getUpper() &&
                Math.abs(knot - insertedKnots.getValue(insertedIndex + 1)) <= knotTolerance
            ) {
                ++insertedIndex;
                const nextMultiplicity = BSplineCurveKnotModification.getRequestedMultiplicity(
                    insertedMultiplicities,
                    insertedIndex,
                    degree,
                );
                multiplicity = addMultiplicities
                    ? multiplicity + Math.min(degree - multiplicity, nextMultiplicity)
                    : Math.max(multiplicity, nextMultiplicity);
            }

            while (oldKnotIndex < knots.getUpper() && knots.getValue(oldKnotIndex + 1) - knot <= knotTolerance) {
                ++oldKnotIndex;
                lastKnot = knots.getValue(oldKnotIndex);
                lastMultiplicity = multiplicities.getValue(oldKnotIndex);
                hasLastKnot = true;
                isOldKnot = true;
            }
            const isSameKnot = hasLastKnot && Math.abs(knot - lastKnot) <= knotTolerance;
            let length = degree;
            let depth = multiplicity;
            if (isSameKnot) {
                length = Math.max(0, degree - lastMultiplicity);
                depth = addMultiplicities
                    ? Math.min(multiplicity, length)
                    : Math.max(0, multiplicity - lastMultiplicity);
            }
            if (
                isSameKnot &&
                isOldKnot &&
                periodic &&
                (oldKnotIndex === knots.getLower() || oldKnotIndex === knots.getUpper())
            ) {
                // Both ends represent the same periodic knot. Insert it once after the traversal.
                if (counts.getFirstMultiplicity() === 0) {
                    counts.setFirstMultiplicity(depth);
                }
                depth = 0;
            }

            insertion(oldKnotIndex, knot, isSameKnot, length, depth);
            if (depth === 0) {
                continue;
            }
            counts.setNumberOfPoles(counts.getNumberOfPoles() + depth);
            if (isSameKnot) {
                lastMultiplicity += depth;
            } else {
                counts.setNumberOfKnots(counts.getNumberOfKnots() + 1);
                lastKnot = knot;
                lastMultiplicity = depth;
                hasLastKnot = true;
                isOldKnot = false;
            }
        }
        counts.setNumberOfPoles(counts.getNumberOfPoles() + counts.getFirstMultiplicity());
        return counts;
    }

    private static getRequestedMultiplicity(
        insertedMultiplicities: RangedArrayOfInts | null,
        index: number,
        degree: number,
    ): number {
        return Math.max(
            0,
            Math.min(insertedMultiplicities !== null ? insertedMultiplicities.getValue(index) : 1, degree),
        );
    }

    public static copy(
        numberOfElements: number,
        oldIndex: Int32Array,
        oldPoles: RangedArrayOfDoubles,
        newIndex: Int32Array,
        newPoles: RangedArrayOfDoubles,
    ): void {
        // reset the index in the range for periodicity
        oldIndex[0] =
            oldPoles.getLower() +
            ((oldIndex[0]! - oldPoles.getLower()) % (oldPoles.getUpper() - oldPoles.getLower() + 1));

        newIndex[0] =
            newPoles.getLower() +
            ((newIndex[0]! - newPoles.getLower()) % (newPoles.getUpper() - newPoles.getLower() + 1));

        // copy
        for (let step = 1; step <= numberOfElements; step++) {
            newPoles.setValue(newIndex[0]!, oldPoles.getValue(oldIndex[0]!));
            oldIndex[0]!++;
            if (oldIndex[0]! > oldPoles.getUpper()) {
                oldIndex[0] = oldPoles.getLower();
            }
            newIndex[0]!++;
            if (newIndex[0]! > newPoles.getUpper()) {
                newIndex[0] = newPoles.getLower();
            }
        }
    }

    /**
     * Removes a knot from the B-spline curve
     * @param index index of the knot to remove
     * @param multiplicity multiplicity of the knot
     * @param degree degree of the B-spline
     * @param periodic whether the curve is periodic
     * @param poles original poles
     * @param weights optional weights for rational curves
     * @param knots knot sequence
     * @param multiplicities multiplicities
     * @param newPoles resulting poles after knot removal
     * @param newWeights resulting weights
     * @param newKnots resulting knot sequence
     * @param newMultiplicities resulting multiplicities
     * @param tolerance tolerance for knot removal
     * @returns true if knot removal was successful
     */
    private static removeKnotOfPoints<Point>(
        index: number,
        multiplicity: number,
        degree: number,
        periodic: boolean,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        newPoles: RangedArray<Point>,
        newWeights: RangedArrayOfDoubles | null,
        newKnots: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
        tolerance: number,
    ): boolean {
        const rational = weights !== null;
        let dimension = _BSplineCurveTraits.of(poles).getDimension();
        if (rational) {
            dimension++;
        }

        const poleCoordinates = new RangedArrayOfDoubles(1, dimension * poles.getLength());
        const newPoleCoordinates = new RangedArrayOfDoubles(1, dimension * newPoles.getLength());

        if (rational) {
            PolynomialAlgorithms.copyPolesToCoordinates(poles, weights, poleCoordinates);
        } else {
            PolynomialAlgorithms.copyPolesToCoordinates(poles, poleCoordinates);
        }

        if (
            !BSplineCurveKnotModification.removeKnot(
                index,
                multiplicity,
                degree,
                periodic,
                dimension,
                poleCoordinates,
                knots,
                multiplicities,
                newPoleCoordinates,
                newKnots,
                newMultiplicities,
                tolerance,
            )
        ) {
            return false;
        }

        if (rational) {
            PolynomialAlgorithms.copyCoordinatesToPoles(newPoleCoordinates, newPoles, newWeights);
        } else {
            PolynomialAlgorithms.copyCoordinatesToPoles(newPoleCoordinates, newPoles);
        }
        return true;
    }

    /**
     * Inserts an array of knots and multiplicities into the B-spline curve
     * @param degree degree of the B-spline
     * @param periodic whether the curve is periodic
     * @param poles original poles
     * @param weights optional weights for rational curves
     * @param knots original knot sequence
     * @param multiplicities original multiplicities
     * @param insertedKnots knots to be inserted
     * @param insertedMultiplicities multiplicities of knots to be inserted
     * @param newPoles resulting poles
     * @param newWeights resulting weights
     * @param newKnots resulting knot sequence
     * @param newMultiplicities resulting multiplicities
     * @param tolerance tolerance for knot comparison
     * @param addMultiplicities whether to add or replace knots
     */
    private static insertKnotsOfPoints<Point>(
        degree: number,
        periodic: boolean,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        insertedKnots: RangedArrayOfDoubles,
        insertedMultiplicities: RangedArrayOfInts | null,
        newPoles: RangedArray<Point>,
        newWeights: RangedArrayOfDoubles | null,
        newKnots: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
        tolerance: number,
        addMultiplicities: boolean,
    ): void {
        const rational = weights !== null;
        let dimension = _BSplineCurveTraits.of(poles).getDimension();
        if (rational) {
            dimension++;
        }

        const poleCoordinates = new RangedArrayOfDoubles(1, dimension * poles.getLength());
        const newPoleCoordinates = new RangedArrayOfDoubles(1, dimension * newPoles.getLength());

        if (rational) {
            PolynomialAlgorithms.copyPolesToCoordinates(poles, weights, poleCoordinates);
        } else {
            PolynomialAlgorithms.copyPolesToCoordinates(poles, poleCoordinates);
        }

        BSplineCurveKnotModification.insertKnots(
            degree,
            periodic,
            dimension,
            poleCoordinates,
            knots,
            multiplicities,
            insertedKnots,
            insertedMultiplicities,
            newPoleCoordinates,
            newKnots,
            newMultiplicities,
            tolerance,
            addMultiplicities,
        );

        if (rational) {
            PolynomialAlgorithms.copyCoordinatesToPoles(newPoleCoordinates, newPoles, newWeights);
        } else {
            PolynomialAlgorithms.copyCoordinatesToPoles(newPoleCoordinates, newPoles);
        }
    }

    /**
     * Converts a periodic B-spline curve to non-periodic
     * @param degree degree of the B-spline
     * @param multiplicities original multiplicities
     * @param knots original knot sequence
     * @param poles original poles
     * @param weights optional weights for rational curves
     * @param newMultiplicities resulting multiplicities
     * @param newKnots resulting knot sequence
     * @param newPoles resulting poles
     * @param newWeights resulting weights
     */
    private static unperiodizePoints<Point>(
        degree: number,
        multiplicities: RangedArrayOfInts,
        knots: RangedArrayOfDoubles,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        newMultiplicities: RangedArrayOfInts,
        newKnots: RangedArrayOfDoubles,
        newPoles: RangedArray<Point>,
        newWeights: RangedArrayOfDoubles | null,
    ): void {
        const rational = weights !== null;
        let dimension = _BSplineCurveTraits.of(poles).getDimension();
        if (rational) {
            dimension++;
        }

        const poleCoordinates = new RangedArrayOfDoubles(1, dimension * poles.getLength());
        const newPoleCoordinates = new RangedArrayOfDoubles(1, dimension * newPoles.getLength());

        if (rational) {
            PolynomialAlgorithms.copyPolesToCoordinates(poles, weights, poleCoordinates);
        } else {
            PolynomialAlgorithms.copyPolesToCoordinates(poles, poleCoordinates);
        }

        BSplineCurveKnotModification.unperiodize(
            degree,
            dimension,
            multiplicities,
            knots,
            poleCoordinates,
            newMultiplicities,
            newKnots,
            newPoleCoordinates,
        );

        if (rational) {
            PolynomialAlgorithms.copyCoordinatesToPoles(newPoleCoordinates, newPoles, newWeights);
        } else {
            PolynomialAlgorithms.copyCoordinatesToPoles(newPoleCoordinates, newPoles);
        }
    }

    /**
     * Trims the B-spline curve to a parameter range
     * @param degree degree of the B-spline
     * @param periodic whether the curve is periodic
     * @param knots original knot sequence
     * @param multiplicities original multiplicities
     * @param poles original poles
     * @param weights optional weights for rational curves
     * @param firstParameter start parameter for trimming
     * @param lastParameter end parameter for trimming
     * @param newKnots resulting knot sequence
     * @param newMultiplicities resulting multiplicities
     * @param newPoles resulting poles
     * @param newWeights resulting weights
     */
    private static trimPoints<Point>(
        degree: number,
        periodic: boolean,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        firstParameter: number,
        lastParameter: number,
        newKnots: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
        newPoles: RangedArray<Point>,
        newWeights: RangedArrayOfDoubles | null,
    ): void {
        const rational = weights !== null;
        let dimension = _BSplineCurveTraits.of(poles).getDimension();
        if (rational) {
            dimension++;
        }

        const poleCoordinates = new RangedArrayOfDoubles(1, dimension * poles.getLength());
        const newPoleCoordinates = new RangedArrayOfDoubles(1, dimension * newPoles.getLength());

        if (rational) {
            PolynomialAlgorithms.copyPolesToCoordinates(poles, weights, poleCoordinates);
        } else {
            PolynomialAlgorithms.copyPolesToCoordinates(poles, poleCoordinates);
        }

        BSplineCurveKnotModification.trim(
            degree,
            periodic,
            dimension,
            knots,
            multiplicities,
            poleCoordinates,
            firstParameter,
            lastParameter,
            newKnots,
            newMultiplicities,
            newPoleCoordinates,
        );

        if (rational) {
            PolynomialAlgorithms.copyCoordinatesToPoles(newPoleCoordinates, newPoles, newWeights);
        } else {
            PolynomialAlgorithms.copyCoordinatesToPoles(newPoleCoordinates, newPoles);
        }
    }
}
