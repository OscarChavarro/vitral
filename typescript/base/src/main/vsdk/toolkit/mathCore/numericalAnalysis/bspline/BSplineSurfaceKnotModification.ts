import { RangedArray2D } from "../../../common/dataStructures/RangedArray2D.js";
import { RangedArray2DOfDoubles } from "../../../common/dataStructures/RangedArray2DOfDoubles.js";
import { RangedArrayOfDoubles } from "../../../common/dataStructures/RangedArrayOfDoubles.js";
import type { RangedArrayOfInts } from "../../../common/dataStructures/RangedArrayOfInts.js";
import { Vector3Dd } from "../../linealAlgebra/Vector3Dd.js";
import { BSplineCurveDegreeElevation } from "./BSplineCurveDegreeElevation.js";
import { BSplineCurveKnotModification } from "./BSplineCurveKnotModification.js";

/**
 * Changes the knots or the degree of a B-spline surface in one of its two directions, without changing its shape.
 *
 * A row or a column of poles is one pole of a curve in a space of more dimensions: the algorithms are the ones of the curves.
 *
 * It was part of the `BSplSLib` of OCCT.
 */
export class BSplineSurfaceKnotModification {
    /** Copies in poleCoordinates the coordinates of the poles. */
    public static copyPolesToCoordinates(
        poles: RangedArray2D<Vector3Dd>,
        poleCoordinates: RangedArrayOfDoubles,
        uDirection: boolean,
    ): void;

    /** Copies in poleCoordinates the coordinates of the poles. */
    public static copyPolesToCoordinates(
        poles: RangedArray2D<Vector3Dd>,
        weights: RangedArray2DOfDoubles,
        poleCoordinates: RangedArrayOfDoubles,
        uDirection: boolean,
    ): void;
    public static copyPolesToCoordinates(...args: unknown[]): void {
        if (args.length === 3) {
            BSplineSurfaceKnotModification.copyPolesToCoordinatesWithoutWeights(
                ...(args as [
                    poles: RangedArray2D<Vector3Dd>,
                    poleCoordinates: RangedArrayOfDoubles,
                    uDirection: boolean,
                ]),
            );
            return;
        }
        BSplineSurfaceKnotModification.copyPolesToCoordinatesWithWeights(
            ...(args as [
                poles: RangedArray2D<Vector3Dd>,
                weights: RangedArray2DOfDoubles,
                poleCoordinates: RangedArrayOfDoubles,
                uDirection: boolean,
            ]),
        );
    }

    private static copyPolesToCoordinatesWithoutWeights(
        poles: RangedArray2D<Vector3Dd>,
        poleCoordinates: RangedArrayOfDoubles,
        uDirection: boolean,
    ): void {
        let row: number;
        let column: number;
        let coordinateIndex = poleCoordinates.getLower();
        const lowerRow = poles.getLowerRow();
        const upperRow = poles.getUpperRow();
        const lowerColumn = poles.getLowerCol();
        const upperColumn = poles.getUpperCol();
        if (uDirection) {
            for (row = lowerRow; row <= upperRow; row++) {
                for (column = lowerColumn; column <= upperColumn; column++) {
                    const point = poles.getValue(row, column);
                    poleCoordinates.setValue(coordinateIndex, point.x());
                    coordinateIndex++;
                    poleCoordinates.setValue(coordinateIndex, point.y());
                    coordinateIndex++;
                    poleCoordinates.setValue(coordinateIndex, point.z());
                    coordinateIndex++;
                }
            }
        } else {
            for (column = lowerColumn; column <= upperColumn; column++) {
                for (row = lowerRow; row <= upperRow; row++) {
                    const point = poles.getValue(row, column);
                    poleCoordinates.setValue(coordinateIndex, point.x());
                    coordinateIndex++;
                    poleCoordinates.setValue(coordinateIndex, point.y());
                    coordinateIndex++;
                    poleCoordinates.setValue(coordinateIndex, point.z());
                    coordinateIndex++;
                }
            }
        }
    }

    private static copyPolesToCoordinatesWithWeights(
        poles: RangedArray2D<Vector3Dd>,
        weights: RangedArray2DOfDoubles,
        poleCoordinates: RangedArrayOfDoubles,
        uDirection: boolean,
    ): void {
        let row: number;
        let column: number;
        let coordinateIndex = poleCoordinates.getLower();
        const lowerRow = poles.getLowerRow();
        const upperRow = poles.getUpperRow();
        const lowerColumn = poles.getLowerCol();
        const upperColumn = poles.getUpperCol();
        if (uDirection) {
            for (row = lowerRow; row <= upperRow; row++) {
                for (column = lowerColumn; column <= upperColumn; column++) {
                    const point = poles.getValue(row, column);
                    const weight = weights.getValue(row, column);
                    poleCoordinates.setValue(coordinateIndex, point.x() * weight);
                    coordinateIndex++;
                    poleCoordinates.setValue(coordinateIndex, point.y() * weight);
                    coordinateIndex++;
                    poleCoordinates.setValue(coordinateIndex, point.z() * weight);
                    coordinateIndex++;
                    poleCoordinates.setValue(coordinateIndex, weight);
                    coordinateIndex++;
                }
            }
        } else {
            for (column = lowerColumn; column <= upperColumn; column++) {
                for (row = lowerRow; row <= upperRow; row++) {
                    const point = poles.getValue(row, column);
                    const weight = weights.getValue(row, column);
                    poleCoordinates.setValue(coordinateIndex, point.x() * weight);
                    coordinateIndex++;
                    poleCoordinates.setValue(coordinateIndex, point.y() * weight);
                    coordinateIndex++;
                    poleCoordinates.setValue(coordinateIndex, point.z() * weight);
                    coordinateIndex++;
                    poleCoordinates.setValue(coordinateIndex, weight);
                    coordinateIndex++;
                }
            }
        }
    }

    /** Copies from poleCoordinates the coordinates of the poles. */
    public static copyCoordinatesToPoles(
        poleCoordinates: RangedArrayOfDoubles,
        poles: RangedArray2D<Vector3Dd>,
        uDirection: boolean,
    ): void;

    /** Copies from poleCoordinates the coordinates of the poles. */
    public static copyCoordinatesToPoles(
        poleCoordinates: RangedArrayOfDoubles,
        poles: RangedArray2D<Vector3Dd>,
        weights: RangedArray2DOfDoubles,
        uDirection: boolean,
    ): void;
    public static copyCoordinatesToPoles(...args: unknown[]): void {
        if (args.length === 3) {
            BSplineSurfaceKnotModification.copyCoordinatesToPolesWithoutWeights(
                ...(args as [
                    poleCoordinates: RangedArrayOfDoubles,
                    poles: RangedArray2D<Vector3Dd>,
                    uDirection: boolean,
                ]),
            );
            return;
        }
        BSplineSurfaceKnotModification.copyCoordinatesToPolesWithWeights(
            ...(args as [
                poleCoordinates: RangedArrayOfDoubles,
                poles: RangedArray2D<Vector3Dd>,
                weights: RangedArray2DOfDoubles,
                uDirection: boolean,
            ]),
        );
    }

    private static copyCoordinatesToPolesWithoutWeights(
        poleCoordinates: RangedArrayOfDoubles,
        poles: RangedArray2D<Vector3Dd>,
        uDirection: boolean,
    ): void {
        let row: number;
        let column: number;
        let coordinateIndex = poleCoordinates.getLower();
        const lowerRow = poles.getLowerRow();
        const upperRow = poles.getUpperRow();
        const lowerColumn = poles.getLowerCol();
        const upperColumn = poles.getUpperCol();
        if (uDirection) {
            for (row = lowerRow; row <= upperRow; row++) {
                for (column = lowerColumn; column <= upperColumn; column++) {
                    poles.setValue(
                        row,
                        column,
                        new Vector3Dd(
                            poleCoordinates.getValue(coordinateIndex),
                            poleCoordinates.getValue(coordinateIndex + 1),
                            poleCoordinates.getValue(coordinateIndex + 2),
                        ),
                    );
                    coordinateIndex += 3;
                }
            }
        } else {
            for (column = lowerColumn; column <= upperColumn; column++) {
                for (row = lowerRow; row <= upperRow; row++) {
                    poles.setValue(
                        row,
                        column,
                        new Vector3Dd(
                            poleCoordinates.getValue(coordinateIndex),
                            poleCoordinates.getValue(coordinateIndex + 1),
                            poleCoordinates.getValue(coordinateIndex + 2),
                        ),
                    );
                    coordinateIndex += 3;
                }
            }
        }
    }

    private static copyCoordinatesToPolesWithWeights(
        poleCoordinates: RangedArrayOfDoubles,
        poles: RangedArray2D<Vector3Dd>,
        weights: RangedArray2DOfDoubles,
        uDirection: boolean,
    ): void {
        let row: number;
        let column: number;
        let coordinateIndex = poleCoordinates.getLower();
        const lowerRow = poles.getLowerRow();
        const upperRow = poles.getUpperRow();
        const lowerColumn = poles.getLowerCol();
        const upperColumn = poles.getUpperCol();
        if (uDirection) {
            for (row = lowerRow; row <= upperRow; row++) {
                for (column = lowerColumn; column <= upperColumn; column++) {
                    const weight = poleCoordinates.getValue(coordinateIndex + 3);
                    weights.setValue(row, column, weight);
                    poles.setValue(
                        row,
                        column,
                        new Vector3Dd(
                            poleCoordinates.getValue(coordinateIndex) / weight,
                            poleCoordinates.getValue(coordinateIndex + 1) / weight,
                            poleCoordinates.getValue(coordinateIndex + 2) / weight,
                        ),
                    );
                    coordinateIndex += 4;
                }
            }
        } else {
            for (column = lowerColumn; column <= upperColumn; column++) {
                for (row = lowerRow; row <= upperRow; row++) {
                    const weight = poleCoordinates.getValue(coordinateIndex + 3);
                    weights.setValue(row, column, weight);
                    poles.setValue(
                        row,
                        column,
                        new Vector3Dd(
                            poleCoordinates.getValue(coordinateIndex) / weight,
                            poleCoordinates.getValue(coordinateIndex + 1) / weight,
                            poleCoordinates.getValue(coordinateIndex + 2) / weight,
                        ),
                    );
                    coordinateIndex += 4;
                }
            }
        }
    }

    public static insertKnots(
        uDirection: boolean,
        degree: number,
        periodic: boolean,
        poles: RangedArray2D<Vector3Dd>,
        weights: RangedArray2DOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        insertedKnots: RangedArrayOfDoubles,
        insertedMultiplicities: RangedArrayOfInts,
        newPoles: RangedArray2D<Vector3Dd>,
        newWeights: RangedArray2DOfDoubles | null,
        newKnots: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
        tolerance: number,
        addMultiplicities = true,
    ): void {
        const rational = weights !== null;
        let dimension = 3;
        if (rational) {
            dimension++;
        }

        const poleCoordinates = new RangedArrayOfDoubles(1, dimension * poles.getRowLength() * poles.getColLength());
        const newPoleCoordinates = new RangedArrayOfDoubles(
            1,
            dimension * newPoles.getRowLength() * newPoles.getColLength(),
        );

        if (rational) {
            BSplineSurfaceKnotModification.copyPolesToCoordinates(poles, weights!, poleCoordinates, uDirection);
        } else {
            BSplineSurfaceKnotModification.copyPolesToCoordinates(poles, poleCoordinates, uDirection);
        }

        if (uDirection) {
            dimension *= poles.getRowLength();
        } else {
            dimension *= poles.getColLength();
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
            BSplineSurfaceKnotModification.copyCoordinatesToPoles(
                newPoleCoordinates,
                newPoles,
                newWeights!,
                uDirection,
            );
        } else {
            BSplineSurfaceKnotModification.copyCoordinatesToPoles(newPoleCoordinates, newPoles, uDirection);
        }
    }

    public static removeKnot(
        uDirection: boolean,
        index: number,
        multiplicity: number,
        degree: number,
        periodic: boolean,
        poles: RangedArray2D<Vector3Dd>,
        weights: RangedArray2DOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        newPoles: RangedArray2D<Vector3Dd>,
        newWeights: RangedArray2DOfDoubles | null,
        newKnots: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
        tolerance: number,
    ): boolean {
        const rational = weights !== null;
        let dimension = 3;
        if (rational) {
            dimension++;
        }

        const poleCoordinates = new RangedArrayOfDoubles(1, dimension * poles.getRowLength() * poles.getColLength());
        const newPoleCoordinates = new RangedArrayOfDoubles(
            1,
            dimension * newPoles.getRowLength() * newPoles.getColLength(),
        );

        if (rational) {
            BSplineSurfaceKnotModification.copyPolesToCoordinates(poles, weights!, poleCoordinates, uDirection);
        } else {
            BSplineSurfaceKnotModification.copyPolesToCoordinates(poles, poleCoordinates, uDirection);
        }

        if (uDirection) {
            dimension *= poles.getRowLength();
        } else {
            dimension *= poles.getColLength();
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
            BSplineSurfaceKnotModification.copyCoordinatesToPoles(
                newPoleCoordinates,
                newPoles,
                newWeights!,
                uDirection,
            );
        } else {
            BSplineSurfaceKnotModification.copyCoordinatesToPoles(newPoleCoordinates, newPoles, uDirection);
        }
        return true;
    }

    public static increaseDegree(
        uDirection: boolean,
        degree: number,
        newDegree: number,
        periodic: boolean,
        poles: RangedArray2D<Vector3Dd>,
        weights: RangedArray2DOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        newPoles: RangedArray2D<Vector3Dd>,
        newWeights: RangedArray2DOfDoubles | null,
        newKnots: RangedArrayOfDoubles,
        newMultiplicities: RangedArrayOfInts,
    ): void {
        const rational = weights !== null;
        let dimension = 3;
        if (rational) {
            dimension++;
        }

        const poleCoordinates = new RangedArrayOfDoubles(1, dimension * poles.getRowLength() * poles.getColLength());
        const newPoleCoordinates = new RangedArrayOfDoubles(
            1,
            dimension * newPoles.getRowLength() * newPoles.getColLength(),
        );

        if (rational) {
            BSplineSurfaceKnotModification.copyPolesToCoordinates(poles, weights!, poleCoordinates, uDirection);
        } else {
            BSplineSurfaceKnotModification.copyPolesToCoordinates(poles, poleCoordinates, uDirection);
        }

        if (uDirection) {
            dimension *= poles.getRowLength();
        } else {
            dimension *= poles.getColLength();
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
            BSplineSurfaceKnotModification.copyCoordinatesToPoles(
                newPoleCoordinates,
                newPoles,
                newWeights!,
                uDirection,
            );
        } else {
            BSplineSurfaceKnotModification.copyCoordinatesToPoles(newPoleCoordinates, newPoles, uDirection);
        }
    }

    public static unperiodize(
        uDirection: boolean,
        degree: number,
        multiplicities: RangedArrayOfInts,
        knots: RangedArrayOfDoubles,
        poles: RangedArray2D<Vector3Dd>,
        weights: RangedArray2DOfDoubles | null,
        newMultiplicities: RangedArrayOfInts,
        newKnots: RangedArrayOfDoubles,
        newPoles: RangedArray2D<Vector3Dd>,
        newWeights: RangedArray2DOfDoubles | null,
    ): void {
        const rational = weights !== null;
        let dimension = 3;
        if (rational) {
            dimension++;
        }

        const poleCoordinates = new RangedArrayOfDoubles(1, dimension * poles.getRowLength() * poles.getColLength());
        const newPoleCoordinates = new RangedArrayOfDoubles(
            1,
            dimension * newPoles.getRowLength() * newPoles.getColLength(),
        );

        if (rational) {
            BSplineSurfaceKnotModification.copyPolesToCoordinates(poles, weights!, poleCoordinates, uDirection);
        } else {
            BSplineSurfaceKnotModification.copyPolesToCoordinates(poles, poleCoordinates, uDirection);
        }

        if (uDirection) {
            dimension *= poles.getRowLength();
        } else {
            dimension *= poles.getColLength();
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
            BSplineSurfaceKnotModification.copyCoordinatesToPoles(
                newPoleCoordinates,
                newPoles,
                newWeights!,
                uDirection,
            );
        } else {
            BSplineSurfaceKnotModification.copyCoordinatesToPoles(newPoleCoordinates, newPoles, uDirection);
        }
    }

    /**
     * Reverses the array of poles. last is the Index of
     * the new first getRow( Col) of poles.
     * On a non periodic surface last is
     * poles.getUpper().
     * On a periodic curve last is
     * (number of flat knots - degree - 1)
     * or
     * (sum of multiplicities(but for the last) + degree
     * - 1)
     */
    public static reverse(poles: RangedArray2D<Vector3Dd>, last: number, uDirection: boolean): void;

    /** Reverses the array of weights. */
    public static reverse(weights: RangedArray2DOfDoubles, last: number, uDirection: boolean): void;
    public static reverse(...args: unknown[]): void {
        if (args[0] instanceof RangedArray2D) {
            BSplineSurfaceKnotModification.reversePoles(
                ...(args as [poles: RangedArray2D<Vector3Dd>, last: number, uDirection: boolean]),
            );
            return;
        }
        BSplineSurfaceKnotModification.reverseWeights(
            ...(args as [weights: RangedArray2DOfDoubles, last: number, uDirection: boolean]),
        );
    }

    private static reversePoles(poles: RangedArray2D<Vector3Dd>, last: number, uDirection: boolean): void {
        let row: number;
        let column: number;
        let reversedLast = last;
        if (uDirection) {
            reversedLast = poles.getLowerRow() + ((reversedLast - poles.getLowerRow()) % poles.getColLength());
            const reversedPoles = RangedArray2D.filled(
                0,
                poles.getColLength() - 1,
                poles.getLowerCol(),
                poles.getUpperCol(),
                new Vector3Dd(),
            );

            for (row = poles.getLowerRow(); row <= reversedLast; row++) {
                for (column = poles.getLowerCol(); column <= poles.getUpperCol(); column++) {
                    reversedPoles.setValue(reversedLast - row, column, poles.getValue(row, column));
                }
            }

            for (row = reversedLast + 1; row <= poles.getUpperRow(); row++) {
                for (column = poles.getLowerCol(); column <= poles.getUpperCol(); column++) {
                    reversedPoles.setValue(
                        reversedLast + poles.getColLength() - row,
                        column,
                        poles.getValue(row, column),
                    );
                }
            }

            for (row = poles.getLowerRow(); row <= poles.getUpperRow(); row++) {
                for (column = poles.getLowerCol(); column <= poles.getUpperCol(); column++) {
                    poles.setValue(row, column, reversedPoles.getValue(row - poles.getLowerRow(), column));
                }
            }
        } else {
            reversedLast = poles.getLowerCol() + ((reversedLast - poles.getLowerCol()) % poles.getRowLength());
            const reversedPoles = RangedArray2D.filled(
                poles.getLowerRow(),
                poles.getUpperRow(),
                0,
                poles.getRowLength() - 1,
                new Vector3Dd(),
            );

            for (column = poles.getLowerCol(); column <= reversedLast; column++) {
                for (row = poles.getLowerRow(); row <= poles.getUpperRow(); row++) {
                    reversedPoles.setValue(row, reversedLast - column, poles.getValue(row, column));
                }
            }

            for (column = reversedLast + 1; column <= poles.getUpperCol(); column++) {
                for (row = poles.getLowerRow(); row <= poles.getUpperRow(); row++) {
                    reversedPoles.setValue(
                        row,
                        reversedLast + poles.getRowLength() - column,
                        poles.getValue(row, column),
                    );
                }
            }

            for (row = poles.getLowerRow(); row <= poles.getUpperRow(); row++) {
                for (column = poles.getLowerCol(); column <= poles.getUpperCol(); column++) {
                    poles.setValue(row, column, reversedPoles.getValue(row, column - poles.getLowerCol()));
                }
            }
        }
    }

    private static reverseWeights(weights: RangedArray2DOfDoubles, last: number, uDirection: boolean): void {
        let row: number;
        let column: number;
        let reversedLast = last;
        if (uDirection) {
            reversedLast = weights.getLowerRow() + ((reversedLast - weights.getLowerRow()) % weights.getColLength());
            const reversedWeights = new RangedArray2DOfDoubles(
                0,
                weights.getColLength() - 1,
                weights.getLowerCol(),
                weights.getUpperCol(),
            );

            for (row = weights.getLowerRow(); row <= reversedLast; row++) {
                for (column = weights.getLowerCol(); column <= weights.getUpperCol(); column++) {
                    reversedWeights.setValue(reversedLast - row, column, weights.getValue(row, column));
                }
            }

            for (row = reversedLast + 1; row <= weights.getUpperRow(); row++) {
                for (column = weights.getLowerCol(); column <= weights.getUpperCol(); column++) {
                    reversedWeights.setValue(
                        reversedLast + weights.getColLength() - row,
                        column,
                        weights.getValue(row, column),
                    );
                }
            }

            for (row = weights.getLowerRow(); row <= weights.getUpperRow(); row++) {
                for (column = weights.getLowerCol(); column <= weights.getUpperCol(); column++) {
                    weights.setValue(row, column, reversedWeights.getValue(row - weights.getLowerRow(), column));
                }
            }
        } else {
            reversedLast = weights.getLowerCol() + ((reversedLast - weights.getLowerCol()) % weights.getRowLength());
            const reversedWeights = new RangedArray2DOfDoubles(
                weights.getLowerRow(),
                weights.getUpperRow(),
                0,
                weights.getRowLength() - 1,
            );

            for (column = weights.getLowerCol(); column <= reversedLast; column++) {
                for (row = weights.getLowerRow(); row <= weights.getUpperRow(); row++) {
                    reversedWeights.setValue(row, reversedLast - column, weights.getValue(row, column));
                }
            }

            for (column = reversedLast + 1; column <= weights.getUpperCol(); column++) {
                for (row = weights.getLowerRow(); row <= weights.getUpperRow(); row++) {
                    reversedWeights.setValue(
                        row,
                        reversedLast + weights.getRowLength() - column,
                        weights.getValue(row, column),
                    );
                }
            }

            for (row = weights.getLowerRow(); row <= weights.getUpperRow(); row++) {
                for (column = weights.getLowerCol(); column <= weights.getUpperCol(); column++) {
                    weights.setValue(row, column, reversedWeights.getValue(row, column - weights.getLowerCol()));
                }
            }
        }
    }
}
