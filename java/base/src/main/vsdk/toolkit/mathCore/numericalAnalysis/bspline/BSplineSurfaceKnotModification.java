package vsdk.toolkit.mathCore.numericalAnalysis.bspline;

import vsdk.toolkit.common.dataStructures.RangedArray2D;
import vsdk.toolkit.common.dataStructures.RangedArray2DOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfInts;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
 * Changes the knots or the degree of a B-spline surface in one of its two directions, without changing its shape.
 *
 * A row or a column of poles is one pole of a curve in a space of more dimensions: the algorithms are the ones of the
 * curves.
 *
 * It was part of the `BSplSLib` of OCCT.
 */
public class BSplineSurfaceKnotModification
{
    /** Copies in poleCoordinates the coordinates of the poles. */
    public static void copyPolesToCoordinates(RangedArray2D<Vector3Dd> poles, RangedArrayOfDoubles poleCoordinates,
        boolean uDirection)
    {
        int row;
        int column;
        int coordinateIndex = poleCoordinates.getLower();
        int lowerRow = poles.getLowerRow();
        int upperRow = poles.getUpperRow();
        int lowerColumn = poles.getLowerCol();
        int upperColumn = poles.getUpperCol();
        if (uDirection) {
            for (row = lowerRow; row <= upperRow; row++) {
                for (column = lowerColumn; column <= upperColumn; column++) {
                    Vector3Dd point = poles.getValue(row, column);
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
                    Vector3Dd point = poles.getValue(row, column);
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

    /** Copies in poleCoordinates the coordinates of the poles. */
    public static void copyPolesToCoordinates(RangedArray2D<Vector3Dd> poles, RangedArray2DOfDoubles weights,
        RangedArrayOfDoubles poleCoordinates, boolean uDirection)
    {
        int row;
        int column;
        int coordinateIndex = poleCoordinates.getLower();
        int lowerRow = poles.getLowerRow();
        int upperRow = poles.getUpperRow();
        int lowerColumn = poles.getLowerCol();
        int upperColumn = poles.getUpperCol();
        if (uDirection) {
            for (row = lowerRow; row <= upperRow; row++) {
                for (column = lowerColumn; column <= upperColumn; column++) {
                    Vector3Dd point = poles.getValue(row, column);
                    double weight = weights.getValue(row, column);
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
                    Vector3Dd point = poles.getValue(row, column);
                    double weight = weights.getValue(row, column);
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
    public static void copyCoordinatesToPoles(RangedArrayOfDoubles poleCoordinates, RangedArray2D<Vector3Dd> poles,
        boolean uDirection)
    {
        int row;
        int column;
        int coordinateIndex = poleCoordinates.getLower();
        int lowerRow = poles.getLowerRow();
        int upperRow = poles.getUpperRow();
        int lowerColumn = poles.getLowerCol();
        int upperColumn = poles.getUpperCol();
        if (uDirection) {
            for (row = lowerRow; row <= upperRow; row++) {
                for (column = lowerColumn; column <= upperColumn; column++) {
                    poles.setValue(row, column, new Vector3Dd(poleCoordinates.getValue(coordinateIndex),
                        poleCoordinates.getValue(coordinateIndex + 1),
                        poleCoordinates.getValue(coordinateIndex + 2)));
                    coordinateIndex += 3;
                }
            }
        } else {
            for (column = lowerColumn; column <= upperColumn; column++) {
                for (row = lowerRow; row <= upperRow; row++) {
                    poles.setValue(row, column, new Vector3Dd(poleCoordinates.getValue(coordinateIndex),
                        poleCoordinates.getValue(coordinateIndex + 1),
                        poleCoordinates.getValue(coordinateIndex + 2)));
                    coordinateIndex += 3;
                }
            }
        }
    }

    /** Copies from poleCoordinates the coordinates of the poles. */
    public static void copyCoordinatesToPoles(RangedArrayOfDoubles poleCoordinates, RangedArray2D<Vector3Dd> poles,
        RangedArray2DOfDoubles weights, boolean uDirection)
    {
        int row;
        int column;
        int coordinateIndex = poleCoordinates.getLower();
        int lowerRow = poles.getLowerRow();
        int upperRow = poles.getUpperRow();
        int lowerColumn = poles.getLowerCol();
        int upperColumn = poles.getUpperCol();
        if (uDirection) {
            for (row = lowerRow; row <= upperRow; row++) {
                for (column = lowerColumn; column <= upperColumn; column++) {
                    double weight = poleCoordinates.getValue(coordinateIndex + 3);
                    weights.setValue(row, column, weight);
                    poles.setValue(row, column, new Vector3Dd(poleCoordinates.getValue(coordinateIndex) / weight,
                        poleCoordinates.getValue(coordinateIndex + 1) / weight,
                        poleCoordinates.getValue(coordinateIndex + 2) / weight));
                    coordinateIndex += 4;
                }
            }
        } else {
            for (column = lowerColumn; column <= upperColumn; column++) {
                for (row = lowerRow; row <= upperRow; row++) {
                    double weight = poleCoordinates.getValue(coordinateIndex + 3);
                    weights.setValue(row, column, weight);
                    poles.setValue(row, column, new Vector3Dd(poleCoordinates.getValue(coordinateIndex) / weight,
                        poleCoordinates.getValue(coordinateIndex + 1) / weight,
                        poleCoordinates.getValue(coordinateIndex + 2) / weight));
                    coordinateIndex += 4;
                }
            }
        }
    }

    public static void insertKnots(boolean uDirection, int degree, boolean periodic, RangedArray2D<Vector3Dd> poles,
        RangedArray2DOfDoubles weights, RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities,
        RangedArrayOfDoubles insertedKnots, RangedArrayOfInts insertedMultiplicities, RangedArray2D<Vector3Dd> newPoles,
        RangedArray2DOfDoubles newWeights, RangedArrayOfDoubles newKnots, RangedArrayOfInts newMultiplicities,
        double tolerance, boolean addMultiplicities)
    {
        boolean rational = weights != null;
        int dimension = 3;
        if (rational) {
            dimension++;
        }

        RangedArrayOfDoubles poleCoordinates = new RangedArrayOfDoubles(1,
            dimension * poles.getRowLength() * poles.getColLength());
        RangedArrayOfDoubles newPoleCoordinates = new RangedArrayOfDoubles(1,
            dimension * newPoles.getRowLength() * newPoles.getColLength());

        if (rational) {
            copyPolesToCoordinates(poles, weights, poleCoordinates, uDirection);
        } else {
            copyPolesToCoordinates(poles, poleCoordinates, uDirection);
        }

        if (uDirection) {
            dimension *= poles.getRowLength();
        } else {
            dimension *= poles.getColLength();
        }
        BSplineCurveKnotModification.insertKnots(degree, periodic, dimension, poleCoordinates, knots, multiplicities,
            insertedKnots, insertedMultiplicities, newPoleCoordinates, newKnots, newMultiplicities, tolerance,
            addMultiplicities);

        if (rational) {
            copyCoordinatesToPoles(newPoleCoordinates, newPoles, newWeights, uDirection);
        } else {
            copyCoordinatesToPoles(newPoleCoordinates, newPoles, uDirection);
        }
    }

    public static void insertKnots(boolean uDirection, int degree, boolean periodic, RangedArray2D<Vector3Dd> poles,
        RangedArray2DOfDoubles weights, RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities,
        RangedArrayOfDoubles insertedKnots, RangedArrayOfInts insertedMultiplicities, RangedArray2D<Vector3Dd> newPoles,
        RangedArray2DOfDoubles newWeights, RangedArrayOfDoubles newKnots, RangedArrayOfInts newMultiplicities,
        double tolerance)
    {
        insertKnots(uDirection, degree, periodic, poles, weights, knots, multiplicities, insertedKnots,
            insertedMultiplicities, newPoles, newWeights, newKnots, newMultiplicities, tolerance, true);
    }

    public static boolean removeKnot(boolean uDirection, int index, int multiplicity, int degree, boolean periodic,
        RangedArray2D<Vector3Dd> poles, RangedArray2DOfDoubles weights, RangedArrayOfDoubles knots,
        RangedArrayOfInts multiplicities, RangedArray2D<Vector3Dd> newPoles, RangedArray2DOfDoubles newWeights,
        RangedArrayOfDoubles newKnots, RangedArrayOfInts newMultiplicities, double tolerance)
    {
        boolean rational = weights != null;
        int dimension = 3;
        if (rational) {
            dimension++;
        }

        RangedArrayOfDoubles poleCoordinates = new RangedArrayOfDoubles(1,
            dimension * poles.getRowLength() * poles.getColLength());
        RangedArrayOfDoubles newPoleCoordinates = new RangedArrayOfDoubles(1,
            dimension * newPoles.getRowLength() * newPoles.getColLength());

        if (rational) {
            copyPolesToCoordinates(poles, weights, poleCoordinates, uDirection);
        } else {
            copyPolesToCoordinates(poles, poleCoordinates, uDirection);
        }

        if (uDirection) {
            dimension *= poles.getRowLength();
        } else {
            dimension *= poles.getColLength();
        }

        if (!(BSplineCurveKnotModification.removeKnot(index, multiplicity, degree, periodic, dimension, poleCoordinates,
            knots, multiplicities, newPoleCoordinates, newKnots, newMultiplicities, tolerance))) {
            return false;
        }

        if (rational) {
            copyCoordinatesToPoles(newPoleCoordinates, newPoles, newWeights, uDirection);
        } else {
            copyCoordinatesToPoles(newPoleCoordinates, newPoles, uDirection);
        }
        return true;
    }

    public static void increaseDegree(boolean uDirection, int degree, int newDegree, boolean periodic,
        RangedArray2D<Vector3Dd> poles, RangedArray2DOfDoubles weights, RangedArrayOfDoubles knots,
        RangedArrayOfInts multiplicities, RangedArray2D<Vector3Dd> newPoles, RangedArray2DOfDoubles newWeights,
        RangedArrayOfDoubles newKnots, RangedArrayOfInts newMultiplicities)
    {
        boolean rational = weights != null;
        int dimension = 3;
        if (rational) {
            dimension++;
        }

        RangedArrayOfDoubles poleCoordinates = new RangedArrayOfDoubles(1,
            dimension * poles.getRowLength() * poles.getColLength());
        RangedArrayOfDoubles newPoleCoordinates = new RangedArrayOfDoubles(1,
            dimension * newPoles.getRowLength() * newPoles.getColLength());

        if (rational) {
            copyPolesToCoordinates(poles, weights, poleCoordinates, uDirection);
        } else {
            copyPolesToCoordinates(poles, poleCoordinates, uDirection);
        }

        if (uDirection) {
            dimension *= poles.getRowLength();
        } else {
            dimension *= poles.getColLength();
        }

        BSplineCurveDegreeElevation.increaseDegree(degree, newDegree, periodic, dimension, poleCoordinates, knots,
            multiplicities, newPoleCoordinates, newKnots, newMultiplicities);

        if (rational) {
            copyCoordinatesToPoles(newPoleCoordinates, newPoles, newWeights, uDirection);
        } else {
            copyCoordinatesToPoles(newPoleCoordinates, newPoles, uDirection);
        }
    }

    public static void unperiodize(boolean uDirection, int degree, RangedArrayOfInts multiplicities,
        RangedArrayOfDoubles knots, RangedArray2D<Vector3Dd> poles, RangedArray2DOfDoubles weights,
        RangedArrayOfInts newMultiplicities, RangedArrayOfDoubles newKnots, RangedArray2D<Vector3Dd> newPoles,
        RangedArray2DOfDoubles newWeights)
    {
        boolean rational = weights != null;
        int dimension = 3;
        if (rational) {
            dimension++;
        }

        RangedArrayOfDoubles poleCoordinates = new RangedArrayOfDoubles(1,
            dimension * poles.getRowLength() * poles.getColLength());
        RangedArrayOfDoubles newPoleCoordinates = new RangedArrayOfDoubles(1,
            dimension * newPoles.getRowLength() * newPoles.getColLength());

        if (rational) {
            copyPolesToCoordinates(poles, weights, poleCoordinates, uDirection);
        } else {
            copyPolesToCoordinates(poles, poleCoordinates, uDirection);
        }

        if (uDirection) {
            dimension *= poles.getRowLength();
        } else {
            dimension *= poles.getColLength();
        }

        BSplineCurveKnotModification.unperiodize(degree, dimension, multiplicities, knots, poleCoordinates,
            newMultiplicities, newKnots, newPoleCoordinates);

        if (rational) {
            copyCoordinatesToPoles(newPoleCoordinates, newPoles, newWeights, uDirection);
        } else {
            copyCoordinatesToPoles(newPoleCoordinates, newPoles, uDirection);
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
    public static void reverse(RangedArray2D<Vector3Dd> poles, int last, boolean uDirection)
    {
        int row;
        int column;
        int reversedLast = last;
        if (uDirection) {
            reversedLast = poles.getLowerRow() + (reversedLast - poles.getLowerRow()) % (poles.getColLength());
            RangedArray2D<Vector3Dd> reversedPoles = RangedArray2D.filled(0, poles.getColLength() - 1,
                poles.getLowerCol(), poles.getUpperCol(), new Vector3Dd());

            for (row = poles.getLowerRow(); row <= reversedLast; row++) {
                for (column = poles.getLowerCol(); column <= poles.getUpperCol(); column++) {
                    reversedPoles.setValue(reversedLast - row, column, poles.getValue(row, column));
                }
            }

            for (row = reversedLast + 1; row <= poles.getUpperRow(); row++) {
                for (column = poles.getLowerCol(); column <= poles.getUpperCol(); column++) {
                    reversedPoles.setValue(reversedLast + poles.getColLength() - row, column, poles.getValue(row,
                        column));
                }
            }

            for (row = poles.getLowerRow(); row <= poles.getUpperRow(); row++) {
                for (column = poles.getLowerCol(); column <= poles.getUpperCol(); column++) {
                    poles.setValue(row, column, reversedPoles.getValue(row - poles.getLowerRow(), column));
                }
            }
        } else {
            reversedLast = poles.getLowerCol() + (reversedLast - poles.getLowerCol()) % (poles.getRowLength());
            RangedArray2D<Vector3Dd> reversedPoles = RangedArray2D.filled(poles.getLowerRow(), poles.getUpperRow(), 0,
                poles.getRowLength() - 1, new Vector3Dd());

            for (column = poles.getLowerCol(); column <= reversedLast; column++) {
                for (row = poles.getLowerRow(); row <= poles.getUpperRow(); row++) {
                    reversedPoles.setValue(row, reversedLast - column, poles.getValue(row, column));
                }
            }

            for (column = reversedLast + 1; column <= poles.getUpperCol(); column++) {
                for (row = poles.getLowerRow(); row <= poles.getUpperRow(); row++) {
                    reversedPoles.setValue(row, reversedLast + poles.getRowLength() - column, poles.getValue(row,
                        column));
                }
            }

            for (row = poles.getLowerRow(); row <= poles.getUpperRow(); row++) {
                for (column = poles.getLowerCol(); column <= poles.getUpperCol(); column++) {
                    poles.setValue(row, column, reversedPoles.getValue(row, column - poles.getLowerCol()));
                }
            }
        }
    }

    /** Reverses the array of weights. */
    public static void reverse(RangedArray2DOfDoubles weights, int last, boolean uDirection)
    {
        int row;
        int column;
        int reversedLast = last;
        if (uDirection) {
            reversedLast = weights.getLowerRow() + (reversedLast - weights.getLowerRow()) % (weights.getColLength());
            RangedArray2DOfDoubles reversedWeights = new RangedArray2DOfDoubles(0, weights.getColLength() - 1,
                weights.getLowerCol(), weights.getUpperCol());

            for (row = weights.getLowerRow(); row <= reversedLast; row++) {
                for (column = weights.getLowerCol(); column <= weights.getUpperCol(); column++) {
                    reversedWeights.setValue(reversedLast - row, column, weights.getValue(row, column));
                }
            }

            for (row = reversedLast + 1; row <= weights.getUpperRow(); row++) {
                for (column = weights.getLowerCol(); column <= weights.getUpperCol(); column++) {
                    reversedWeights.setValue(reversedLast + weights.getColLength() - row, column, weights.getValue(row,
                        column));
                }
            }

            for (row = weights.getLowerRow(); row <= weights.getUpperRow(); row++) {
                for (column = weights.getLowerCol(); column <= weights.getUpperCol(); column++) {
                    weights.setValue(row, column, reversedWeights.getValue(row - weights.getLowerRow(), column));
                }
            }
        } else {
            reversedLast = weights.getLowerCol() + (reversedLast - weights.getLowerCol()) % (weights.getRowLength());
            RangedArray2DOfDoubles reversedWeights = new RangedArray2DOfDoubles(weights.getLowerRow(),
                weights.getUpperRow(), 0, weights.getRowLength() - 1);

            for (column = weights.getLowerCol(); column <= reversedLast; column++) {
                for (row = weights.getLowerRow(); row <= weights.getUpperRow(); row++) {
                    reversedWeights.setValue(row, reversedLast - column, weights.getValue(row, column));
                }
            }

            for (column = reversedLast + 1; column <= weights.getUpperCol(); column++) {
                for (row = weights.getLowerRow(); row <= weights.getUpperRow(); row++) {
                    reversedWeights.setValue(row, reversedLast + weights.getRowLength() - column, weights.getValue(row,
                        column));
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
