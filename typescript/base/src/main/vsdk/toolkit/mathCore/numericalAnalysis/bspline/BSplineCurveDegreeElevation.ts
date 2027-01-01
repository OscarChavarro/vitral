import type { RangedArray } from "../../../common/dataStructures/RangedArray.js";
import { RangedArrayOfDoubles } from "../../../common/dataStructures/RangedArrayOfDoubles.js";
import { RangedArrayOfInts } from "../../../common/dataStructures/RangedArrayOfInts.js";
import type { Vector3Dd } from "../../linealAlgebra/Vector3Dd.js";
import { PolynomialAlgorithms } from "../polynomial/PolynomialAlgorithms.js";
import { BSplineCurveKnotModification } from "./BSplineCurveKnotModification.js";
import { BSplineKnotAlgorithms } from "./BSplineKnotAlgorithms.js";
import { _BSplineCurveKnotArrays } from "./_BSplineCurveKnotArrays.js";
import { _BSplineCurveTraits } from "./_BSplineCurveTraits.js";

/**
 * Raises the degree of a B-spline or Bezier curve without changing its shape.
 *
 * It was part of the `BSplCLib` of OCCT.
 */
export class BSplineCurveDegreeElevation {
    /**
     * Returns the number of knots of a curve with
     * multiplicities <multiplicities> after elevating the degree from
     * <degree> to <newDegree>. See the increaseDegree method
     * for more comments.
     */
    public static increaseDegreeCountKnots(
        degree: number,
        newDegree: number,
        periodic: boolean,
        multiplicities: RangedArrayOfInts,
    ): number {
        if (periodic) {
            return multiplicities.getLength();
        }
        const firstKnotIndex = BSplineKnotAlgorithms.getFirstUKnotIndex(degree, multiplicities);
        const lastKnotIndex = BSplineKnotAlgorithms.getLastUKnotIndex(degree, multiplicities);
        let numberOfRemovedKnots = 0;
        const degreeIncrement = newDegree - degree;

        let knotIndex = multiplicities.getLower();
        let multiplicity = degree + (firstKnotIndex - knotIndex + 1) * degreeIncrement + 1;

        while (multiplicity > newDegree + 1) {
            numberOfRemovedKnots++;
            multiplicity -= multiplicities.getValue(knotIndex) + degreeIncrement;
            knotIndex++;
        }
        if (multiplicity < newDegree + 1) {
            numberOfRemovedKnots--;
        }

        knotIndex = multiplicities.getUpper();
        multiplicity = degree + (knotIndex - lastKnotIndex + 1) * degreeIncrement + 1;

        while (multiplicity > newDegree + 1) {
            numberOfRemovedKnots++;
            multiplicity -= multiplicities.getValue(knotIndex) + degreeIncrement;
            knotIndex--;
        }
        if (multiplicity < newDegree + 1) {
            numberOfRemovedKnots--;
        }

        return multiplicities.getLength() - numberOfRemovedKnots;
    }

    public static increaseDegree(
        degree: number,
        newDegree: number,
        periodic: boolean,
        dimension: number,
        poles: RangedArrayOfDoubles,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        newPoles: RangedArrayOfDoubles,
        newKnots: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
    ): void;
    public static increaseDegree<Point>(
        degree: number,
        newDegree: number,
        periodic: boolean,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        newPoles: RangedArray<Point>,
        newWeights: RangedArrayOfDoubles | null,
        newKnots: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
    ): void;
    public static increaseDegree<Point>(
        newDegree: number,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        newPoles: RangedArray<Point>,
        newWeights: RangedArrayOfDoubles | null,
    ): void;
    public static increaseDegree(...args: unknown[]): void {
        if (typeof args[2] === "boolean" && typeof args[3] === "number") {
            BSplineCurveDegreeElevation.increaseDegreeOfCoordinates(
                ...(args as [
                    degree: number,
                    newDegree: number,
                    periodic: boolean,
                    dimension: number,
                    poles: RangedArrayOfDoubles,
                    knots: RangedArrayOfDoubles,
                    multiplicities: RangedArrayOfInts,
                    newPoles: RangedArrayOfDoubles,
                    newKnots: RangedArrayOfDoubles,
                    newMultiplicities: RangedArrayOfInts,
                ]),
            );
            return;
        }
        if (typeof args[2] === "boolean") {
            BSplineCurveDegreeElevation.increaseDegreeOfRangedPoles(
                ...(args as [
                    degree: number,
                    newDegree: number,
                    periodic: boolean,
                    poles: RangedArray<Vector3Dd>,
                    weights: RangedArrayOfDoubles | null,
                    knots: RangedArrayOfDoubles,
                    multiplicities: RangedArrayOfInts,
                    newPoles: RangedArray<Vector3Dd>,
                    newWeights: RangedArrayOfDoubles | null,
                    newKnots: RangedArrayOfDoubles,
                    newMultiplicities: RangedArrayOfInts,
                ]),
            );
            return;
        }
        BSplineCurveDegreeElevation.increaseDegreeOfBezier(
            ...(args as [
                newDegree: number,
                poles: RangedArray<Vector3Dd>,
                weights: RangedArrayOfDoubles | null,
                newPoles: RangedArray<Vector3Dd>,
                newWeights: RangedArrayOfDoubles,
            ]),
        );
    }

    private static increaseDegreeOfCoordinates(
        degree: number,
        newDegree: number,
        periodic: boolean,
        dimension: number,
        poles: RangedArrayOfDoubles,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        newPoles: RangedArrayOfDoubles,
        newKnots: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
    ): void {
        // degree elevation of a BSpline Curve
        // This algorithms loops on degree incrementation from degree to newDegree.
        // The variable currentDegree is the current degree to increment.
        // Before degree incrementations a "working curve" is created.
        // It has the same knot, poles and multiplicities.
        // If the curve is periodic knots are added on the working curve before
        // and after the existing knots to make it a non-periodic curves.
        // The poles are also copied.
        // The first and last multiplicity of the working curve are set to degree+1,
        // poles are added if necessary.
        // Then the degree is incremented on the working curve.
        // The knots are unchanged but all multiplicities will be incremented.
        // Each degree incrementation is achieved by averaging currentDegree+1 curves.
        // See [PRAU1984] Prautzsch, H. "Degree elevation of B-spline curves".
        //     Computer Aided Geometric Design 1(2), 1984, pp. 193-198.
        // The working curve is clamped because the usual algorithms need it: see section 2 of
        //     [HUAN2005] Huang, Q.-X., Hu, S.-M., Martin, R. R. "Fast degree elevation and knot insertion for
        //     B-spline curves". Computer Aided Geometric Design 22, 2005, pp. 183-197.
        //     Its section 3.2 raises the degree of an unclamped curve in the same steps, with another algorithm.
        // create the working curve
        let workingIndex: number;
        let sourceIndex: number;
        let firstNewKnot: number;

        let polesBefore = 0; // number of poles added at beginning
        let polesAfter = 0; // number of poles added at end

        let numberOfWorkingKnots = knots.getLength();
        const firstKnotIndex = BSplineKnotAlgorithms.getFirstUKnotIndex(degree, multiplicities);
        const lastKnotIndex = BSplineKnotAlgorithms.getLastUKnotIndex(degree, multiplicities);

        if (periodic) {
            // periodic curves are transformed in non-periodic curves:
            // the last knots are repeated before the curve, and the first ones after it
            numberOfWorkingKnots += firstKnotIndex - multiplicities.getLower();

            polesBefore = -degree - 1;

            for (let knotIndex = lastKnotIndex; knotIndex <= multiplicities.getUpper(); knotIndex++) {
                polesBefore += multiplicities.getValue(knotIndex);
            }

            numberOfWorkingKnots += multiplicities.getUpper() - lastKnotIndex;

            polesAfter = -degree - 1;

            for (let knotIndex = multiplicities.getLower(); knotIndex <= firstKnotIndex; knotIndex++) {
                polesAfter += multiplicities.getValue(knotIndex);
            }
        }

        // copy the knots and multiplicities
        const workingKnots = new RangedArrayOfDoubles(1, numberOfWorkingKnots);
        const workingMultiplicities = new RangedArrayOfInts(1, numberOfWorkingKnots);
        if (!periodic) {
            workingKnots.assign(knots);
            workingMultiplicities.assign(multiplicities);
        } else {
            // copy the knots for a periodic curve
            const period = knots.getValue(knots.getUpper()) - knots.getValue(knots.getLower());
            workingIndex = 0;

            for (let knotIndex = lastKnotIndex; knotIndex < knots.getUpper(); knotIndex++) {
                workingIndex++;
                workingKnots.setValue(workingIndex, knots.getValue(knotIndex) - period);
                workingMultiplicities.setValue(workingIndex, multiplicities.getValue(knotIndex));
            }

            for (let knotIndex = knots.getLower(); knotIndex <= knots.getUpper(); knotIndex++) {
                workingIndex++;
                workingKnots.setValue(workingIndex, knots.getValue(knotIndex));
                workingMultiplicities.setValue(workingIndex, multiplicities.getValue(knotIndex));
            }

            for (let knotIndex = knots.getLower() + 1; knotIndex <= firstKnotIndex; knotIndex++) {
                workingIndex++;
                workingKnots.setValue(workingIndex, knots.getValue(knotIndex) + period);
                workingMultiplicities.setValue(workingIndex, multiplicities.getValue(knotIndex));
            }
        }

        // set the first and last multiplicities to degree+1
        // and add null poles
        polesBefore += degree + 1 - workingMultiplicities.getValue(1);
        workingMultiplicities.setValue(1, degree + 1);
        polesAfter += degree + 1 - workingMultiplicities.getValue(numberOfWorkingKnots);
        workingMultiplicities.setValue(numberOfWorkingKnots, degree + 1);

        // poles of the working curve
        let numberOfWorkingPoles = 0;

        for (let knotIndex = 1; knotIndex <= numberOfWorkingKnots; knotIndex++) {
            numberOfWorkingPoles += workingMultiplicities.getValue(knotIndex);
        }
        numberOfWorkingPoles -= degree + 1;

        // we provide space for degree elevation
        const workingPoles = new RangedArrayOfDoubles(
            1,
            (numberOfWorkingPoles + (numberOfWorkingKnots - 1) * (newDegree - degree)) * dimension,
        );

        // the ones added to a non periodic curve repeat its ends: a null weight has no pole
        for (let coordinateIndex = 1; coordinateIndex <= polesBefore * dimension; coordinateIndex++) {
            workingPoles.setValue(
                coordinateIndex,
                periodic ? 0 : poles.getValue(poles.getLower() + ((coordinateIndex - 1) % dimension)),
            );
        }

        sourceIndex = poles.getLower();

        for (
            let coordinateIndex = polesBefore * dimension + 1;
            coordinateIndex <= (numberOfWorkingPoles - polesAfter) * dimension;
            coordinateIndex++
        ) {
            workingPoles.setValue(coordinateIndex, poles.getValue(sourceIndex));
            sourceIndex++;
            if (sourceIndex > poles.getUpper()) {
                sourceIndex = poles.getLower();
            }
        }

        for (
            let coordinateIndex = (numberOfWorkingPoles - polesAfter) * dimension + 1;
            coordinateIndex <= numberOfWorkingPoles * dimension;
            coordinateIndex++
        ) {
            workingPoles.setValue(
                coordinateIndex,
                periodic ? 0 : poles.getValue(poles.getUpper() - dimension + 1 + ((coordinateIndex - 1) % dimension)),
            );
        }

        // Declare the temporary arrays used in degree incrementation
        // Maximum number of poles after all degree elevations
        const maximumNumberOfPoles = numberOfWorkingPoles + (numberOfWorkingKnots - 1) * (newDegree - degree);
        // Arrays for storing the temporary curves
        const duplicatedPoles = new RangedArrayOfDoubles(1, maximumNumberOfPoles * dimension);
        const refinedPoles = new RangedArrayOfDoubles(1, maximumNumberOfPoles * dimension);

        // Array for storing the knots to insert
        const knotsToInsert = new RangedArrayOfDoubles(1, numberOfWorkingKnots);

        // Arrays for receiving the knots after insertion
        const refinedKnots = new RangedArrayOfDoubles(1, numberOfWorkingKnots);

        // Pre-allocate nwpoles with maximum size to avoid repeated heap allocations in loop
        const averagedPoles = new RangedArrayOfDoubles(1, maximumNumberOfPoles * dimension);

        // Loop on degree incrementation
        let currentNumberOfPoles = numberOfWorkingPoles;
        let nextNumberOfPoles = currentNumberOfPoles;

        for (let currentDegree = degree; currentDegree < newDegree; currentDegree++) {
            currentNumberOfPoles = nextNumberOfPoles; // current number of poles
            nextNumberOfPoles = currentNumberOfPoles + numberOfWorkingKnots - 1; // new number of poles

            // Initialize the portion of nwpoles that will be used this iteration
            for (let coordinateIndex = 1; coordinateIndex <= nextNumberOfPoles * dimension; coordinateIndex++) {
                averagedPoles.setValue(coordinateIndex, 0.0);
            }

            for (let step = 0; step <= currentDegree; step++) {
                // Compute the bspline of rank step.
                // if not the first time, decrement the multiplicities back
                if (step !== 0) {
                    for (let knotIndex = 1; knotIndex <= numberOfWorkingKnots; knotIndex++) {
                        workingMultiplicities.setValue(knotIndex, workingMultiplicities.getValue(knotIndex) - 1);
                    }
                }

                // poles are the current poles
                // but the poles congruent to step are duplicated.
                let offset = 0;

                for (let poleIndex = 0; poleIndex < currentNumberOfPoles; poleIndex++) {
                    offset++;

                    for (let coordinate = 0; coordinate < dimension; coordinate++) {
                        duplicatedPoles.setValue(
                            (offset - 1) * dimension + coordinate + 1,
                            workingPoles.getValue(newPoles.getLower() + poleIndex * dimension + coordinate),
                        );
                    }
                    if (poleIndex % (currentDegree + 1) === step) {
                        offset++;

                        for (let coordinate = 0; coordinate < dimension; coordinate++) {
                            duplicatedPoles.setValue(
                                (offset - 1) * dimension + coordinate + 1,
                                workingPoles.getValue(newPoles.getLower() + poleIndex * dimension + coordinate),
                            );
                        }
                    }
                }

                // knots multiplicities are increased
                // For each knot where the sum of multiplicities is congruent to step
                let multiplicityThreshold = step + 1;
                let numberOfInsertedKnots = 0;
                let multiplicitySum = 0;

                for (let knotIndex = 1; knotIndex <= numberOfWorkingKnots; knotIndex++) {
                    multiplicitySum += workingMultiplicities.getValue(knotIndex);
                    if (multiplicitySum >= multiplicityThreshold) {
                        // this knot is increased
                        multiplicityThreshold += currentDegree + 1;
                        workingMultiplicities.setValue(knotIndex, workingMultiplicities.getValue(knotIndex) + 1);
                    } else {
                        // this knot is inserted
                        numberOfInsertedKnots++;
                        knotsToInsert.setValue(numberOfInsertedKnots, workingKnots.getValue(knotIndex));
                    }
                }

                // the curve is obtained by inserting the knots
                // to raise the multiplicities
                // we build "slices" of the arrays to set the correct size
                if (numberOfInsertedKnots > 0) {
                    const insertedKnots = new RangedArrayOfDoubles(
                        knotsToInsert.getData(),
                        knotsToInsert.getPosition(1),
                        1,
                        numberOfInsertedKnots,
                    );
                    const curve = new RangedArrayOfDoubles(
                        duplicatedPoles.getData(),
                        duplicatedPoles.getPosition(1),
                        1,
                        offset * dimension,
                    );
                    const refinedCurve = new RangedArrayOfDoubles(
                        refinedPoles.getData(),
                        refinedPoles.getPosition(1),
                        1,
                        nextNumberOfPoles * dimension,
                    );

                    BSplineCurveKnotModification.insertKnots(
                        currentDegree + 1,
                        false,
                        dimension,
                        curve,
                        workingKnots,
                        workingMultiplicities,
                        insertedKnots,
                        BSplineKnotAlgorithms.noMultiplicities(),
                        refinedCurve,
                        refinedKnots,
                        workingMultiplicities,
                        0.0,
                    );

                    // add to the average
                    for (let coordinateIndex = 1; coordinateIndex <= nextNumberOfPoles * dimension; coordinateIndex++) {
                        averagedPoles.setValue(
                            coordinateIndex,
                            averagedPoles.getValue(coordinateIndex) + refinedCurve.getValue(coordinateIndex),
                        );
                    }
                } else {
                    // add to the average
                    for (let coordinateIndex = 1; coordinateIndex <= nextNumberOfPoles * dimension; coordinateIndex++) {
                        averagedPoles.setValue(
                            coordinateIndex,
                            averagedPoles.getValue(coordinateIndex) + duplicatedPoles.getValue(coordinateIndex),
                        );
                    }
                }
            }

            // The result is the average
            for (let coordinateIndex = 1; coordinateIndex <= nextNumberOfPoles * dimension; coordinateIndex++) {
                workingPoles.setValue(coordinateIndex, averagedPoles.getValue(coordinateIndex) / (currentDegree + 1));
            }
        }

        // Copy the results
        // index in new knots of the first knot of the curve
        if (periodic) {
            firstNewKnot = multiplicities.getUpper() - lastKnotIndex + 1;
        } else {
            firstNewKnot = firstKnotIndex;
        }

        // polesBefore is the number of poles, and also of knots with their multiplicity, before the ones of the new curve
        if (periodic) {
            sourceIndex = firstNewKnot;
            polesBefore = -newDegree - 1;
            for (let knotIndex = 1; knotIndex <= firstNewKnot; knotIndex++) {
                polesBefore += workingMultiplicities.getValue(knotIndex);
            }
        } else {
            // the ones that were added to the first knot, and the increments of the knots before the domain
            polesBefore =
                degree +
                1 -
                multiplicities.getValue(multiplicities.getLower()) +
                (firstNewKnot - 1) * (newDegree - degree);
            let excess = polesBefore;
            sourceIndex = 1;
            while (excess >= workingMultiplicities.getValue(sourceIndex)) {
                excess -= workingMultiplicities.getValue(sourceIndex);
                sourceIndex++;
            }
            workingMultiplicities.setValue(sourceIndex, workingMultiplicities.getValue(sourceIndex) - excess);
        }

        // copy knots
        for (let knotIndex = newKnots.getLower(); knotIndex <= newKnots.getUpper(); knotIndex++) {
            newKnots.setValue(knotIndex, workingKnots.getValue(sourceIndex));
            newMultiplicities.setValue(knotIndex, workingMultiplicities.getValue(sourceIndex));
            sourceIndex++;
        }
        if (!periodic) {
            // the last knot loses its excess in the same way
            let sumOfMultiplicities = 0;
            for (let knotIndex = newMultiplicities.getLower(); knotIndex < newMultiplicities.getUpper(); knotIndex++) {
                sumOfMultiplicities += newMultiplicities.getValue(knotIndex);
            }
            newMultiplicities.setValue(
                newMultiplicities.getUpper(),
                Math.trunc(newPoles.getLength() / dimension) + newDegree + 1 - sumOfMultiplicities,
            );
        }

        // copy poles
        polesBefore *= dimension;

        for (let coordinateIndex = newPoles.getLower(); coordinateIndex <= newPoles.getUpper(); coordinateIndex++) {
            polesBefore++;
            newPoles.setValue(coordinateIndex, workingPoles.getValue(polesBefore));
        }
    }

    private static increaseDegreeOfRangedPoles<Point>(
        degree: number,
        newDegree: number,
        periodic: boolean,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        newPoles: RangedArray<Point>,
        newWeights: RangedArrayOfDoubles | null,
        newKnots: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
    ): void {
        BSplineCurveDegreeElevation.increaseDegreeOfPoints(
            degree,
            newDegree,
            periodic,
            poles,
            weights,
            knots,
            multiplicities,
            newPoles,
            newWeights,
            newKnots,
            newMultiplicities,
        );
    }

    private static increaseDegreeOfBezier<Point>(
        newDegree: number,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        newPoles: RangedArray<Point>,
        newWeights: RangedArrayOfDoubles | null,
    ): void {
        BSplineCurveDegreeElevation.increaseDegreeOfBezierPoints(newDegree, poles, weights, newPoles, newWeights);
    }

    /**
     * Increases the degree of the B-spline curve
     * @param degree current degree
     * @param newDegree target degree
     * @param periodic whether the curve is periodic
     * @param poles original poles
     * @param weights optional weights for rational curves
     * @param knots original knot sequence
     * @param multiplicities original multiplicities
     * @param newPoles resulting poles
     * @param newWeights resulting weights
     * @param newKnots resulting knot sequence
     * @param newMultiplicities resulting multiplicities
     */
    private static increaseDegreeOfPoints<Point>(
        degree: number,
        newDegree: number,
        periodic: boolean,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        newPoles: RangedArray<Point>,
        newWeights: RangedArrayOfDoubles | null,
        newKnots: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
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

        BSplineCurveDegreeElevation.increaseDegree(
            degree,
            newDegree,
            periodic,
            dimension,
            poleCoordinates,
            knots,
            multiplicities,
            newPoleCoordinates,
            newKnots,
            newMultiplicities,
        );

        if (rational) {
            PolynomialAlgorithms.copyCoordinatesToPoles(newPoleCoordinates, newPoles, newWeights);
        } else {
            PolynomialAlgorithms.copyCoordinatesToPoles(newPoleCoordinates, newPoles);
        }
    }

    /**
     * Increases the degree of a Bezier curve (Bezier syntax wrapper)
     * @param newDegree new degree
     * @param poles Bezier poles array
     * @param weights optional weights for rational curves
     * @param newPoles resulting poles array
     * @param newWeights resulting weights array
     */
    private static increaseDegreeOfBezierPoints<Point>(
        newDegree: number,
        poles: RangedArray<Point>,
        weights: RangedArrayOfDoubles | null,
        newPoles: RangedArray<Point>,
        newWeights: RangedArrayOfDoubles | null,
    ): void {
        const degree = poles.getLength() - 1;
        const bezierKnots = new _BSplineCurveKnotArrays(degree);
        BSplineCurveDegreeElevation.increaseDegreeOfPoints(
            degree,
            newDegree,
            false,
            poles,
            weights,
            bezierKnots.getKnot(),
            bezierKnots.getMultiplicity(),
            newPoles,
            newWeights,
            bezierKnots.getKnot(),
            bezierKnots.getMultiplicity(),
        );
    }
}
