#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineSurfaceKnotModification.h"

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveDegreeElevation.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveKnotModification.h"

void
BSplineSurfaceKnotModification::copyPolesToCoordinates(
    const RangedArray2D<Vector3Dd>& poles, RangedArray<double>& poleCoordinates, const BOOLEAN uDirection)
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
                const Vector3Dd& point = poles.getValue(row, column);
                poleCoordinates(coordinateIndex) = point.x();
                coordinateIndex++;
                poleCoordinates(coordinateIndex) = point.y();
                coordinateIndex++;
                poleCoordinates(coordinateIndex) = point.z();
                coordinateIndex++;
            }
        }
    } else {
        for (column = lowerColumn; column <= upperColumn; column++) {
            for (row = lowerRow; row <= upperRow; row++) {
                const Vector3Dd& point = poles.getValue(row, column);
                poleCoordinates(coordinateIndex) = point.x();
                coordinateIndex++;
                poleCoordinates(coordinateIndex) = point.y();
                coordinateIndex++;
                poleCoordinates(coordinateIndex) = point.z();
                coordinateIndex++;
            }
        }
    }
}

void
BSplineSurfaceKnotModification::copyPolesToCoordinates(const RangedArray2D<Vector3Dd>& poles,
    const RangedArray2D<double>& weights, RangedArray<double>& poleCoordinates, const BOOLEAN uDirection)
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
                const Vector3Dd& point = poles.getValue(row, column);
                double weight = weights.getValue(row, column);
                poleCoordinates(coordinateIndex) = point.x() * weight;
                coordinateIndex++;
                poleCoordinates(coordinateIndex) = point.y() * weight;
                coordinateIndex++;
                poleCoordinates(coordinateIndex) = point.z() * weight;
                coordinateIndex++;
                poleCoordinates(coordinateIndex) = weight;
                coordinateIndex++;
            }
        }
    } else {
        for (column = lowerColumn; column <= upperColumn; column++) {
            for (row = lowerRow; row <= upperRow; row++) {
                const Vector3Dd& point = poles.getValue(row, column);
                double weight = weights.getValue(row, column);
                poleCoordinates(coordinateIndex) = point.x() * weight;
                coordinateIndex++;
                poleCoordinates(coordinateIndex) = point.y() * weight;
                coordinateIndex++;
                poleCoordinates(coordinateIndex) = point.z() * weight;
                coordinateIndex++;
                poleCoordinates(coordinateIndex) = weight;
                coordinateIndex++;
            }
        }
    }
}

void
BSplineSurfaceKnotModification::copyCoordinatesToPoles(
    const RangedArray<double>& poleCoordinates, RangedArray2D<Vector3Dd>& poles, const BOOLEAN uDirection)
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
                Vector3Dd& point = poles.changeValue(row, column);
                point = point.withX(poleCoordinates(coordinateIndex));
                coordinateIndex++;
                point = point.withY(poleCoordinates(coordinateIndex));
                coordinateIndex++;
                point = point.withZ(poleCoordinates(coordinateIndex));
                coordinateIndex++;
            }
        }
    } else {
        for (column = lowerColumn; column <= upperColumn; column++) {
            for (row = lowerRow; row <= upperRow; row++) {
                Vector3Dd& point = poles.changeValue(row, column);
                point = point.withX(poleCoordinates(coordinateIndex));
                coordinateIndex++;
                point = point.withY(poleCoordinates(coordinateIndex));
                coordinateIndex++;
                point = point.withZ(poleCoordinates(coordinateIndex));
                coordinateIndex++;
            }
        }
    }
}

void
BSplineSurfaceKnotModification::copyCoordinatesToPoles(const RangedArray<double>& poleCoordinates,
    RangedArray2D<Vector3Dd>& poles, RangedArray2D<double>& weights, const BOOLEAN uDirection)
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
                double weight = poleCoordinates(coordinateIndex + 3);
                weights(row, column) = weight;
                Vector3Dd& point = poles.changeValue(row, column);
                point = point.withX(poleCoordinates(coordinateIndex) / weight);
                coordinateIndex++;
                point = point.withY(poleCoordinates(coordinateIndex) / weight);
                coordinateIndex++;
                point = point.withZ(poleCoordinates(coordinateIndex) / weight);
                coordinateIndex++;
                coordinateIndex++;
            }
        }
    } else {
        for (column = lowerColumn; column <= upperColumn; column++) {
            for (row = lowerRow; row <= upperRow; row++) {
                double weight = poleCoordinates(coordinateIndex + 3);
                weights(row, column) = weight;
                Vector3Dd& point = poles.changeValue(row, column);
                point = point.withX(poleCoordinates(coordinateIndex) / weight);
                coordinateIndex++;
                point = point.withY(poleCoordinates(coordinateIndex) / weight);
                coordinateIndex++;
                point = point.withZ(poleCoordinates(coordinateIndex) / weight);
                coordinateIndex++;
                coordinateIndex++;
            }
        }
    }
}

void
BSplineSurfaceKnotModification::insertKnots(const BOOLEAN uDirection, const int degree, const BOOLEAN periodic,
    const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>* weights, const RangedArray<double>& knots,
    const RangedArray<int>& multiplicities, const RangedArray<double>& insertedKnots,
    const RangedArray<int>* insertedMultiplicities, RangedArray2D<Vector3Dd>& newPoles,
    RangedArray2D<double>* newWeights, RangedArray<double>& newKnots, RangedArray<int>& newMultiplicities,
    const double tolerance, const BOOLEAN addMultiplicities)
{
    BOOLEAN rational = weights != NULL;
    int dimension = 3;
    if (rational) {
        dimension++;
    }

    RangedArray<double> poleCoordinates(1, dimension * poles.getRowLength() * poles.getColLength());
    RangedArray<double> newPoleCoordinates(1, dimension * newPoles.getRowLength() * newPoles.getColLength());

    if (rational) {
        copyPolesToCoordinates(poles, *weights, poleCoordinates, uDirection);
    } else {
        copyPolesToCoordinates(poles, poleCoordinates, uDirection);
    }

    if (uDirection) {
        dimension *= poles.getRowLength();
    } else {
        dimension *= poles.getColLength();
    }
    BSplineCurveKnotModification::insertKnots(degree, periodic, dimension, poleCoordinates, knots, multiplicities,
        insertedKnots, insertedMultiplicities, newPoleCoordinates, newKnots, newMultiplicities, tolerance,
        addMultiplicities);

    if (rational) {
        copyCoordinatesToPoles(newPoleCoordinates, newPoles, *newWeights, uDirection);
    } else {
        copyCoordinatesToPoles(newPoleCoordinates, newPoles, uDirection);
    }
}

BOOLEAN
BSplineSurfaceKnotModification::removeKnot(const BOOLEAN uDirection, const int index, const int multiplicity,
    const int degree, const BOOLEAN periodic, const RangedArray2D<Vector3Dd>& poles,
    const RangedArray2D<double>* weights, const RangedArray<double>& knots, const RangedArray<int>& multiplicities,
    RangedArray2D<Vector3Dd>& newPoles, RangedArray2D<double>* newWeights, RangedArray<double>& newKnots,
    RangedArray<int>& newMultiplicities, const double tolerance)
{
    BOOLEAN rational = weights != NULL;
    int dimension = 3;
    if (rational) {
        dimension++;
    }

    RangedArray<double> poleCoordinates(1, dimension * poles.getRowLength() * poles.getColLength());
    RangedArray<double> newPoleCoordinates(1, dimension * newPoles.getRowLength() * newPoles.getColLength());

    if (rational) {
        copyPolesToCoordinates(poles, *weights, poleCoordinates, uDirection);
    } else {
        copyPolesToCoordinates(poles, poleCoordinates, uDirection);
    }

    if (uDirection) {
        dimension *= poles.getRowLength();
    } else {
        dimension *= poles.getColLength();
    }

    if (!BSplineCurveKnotModification::removeKnot(index, multiplicity, degree, periodic, dimension, poleCoordinates,
            knots, multiplicities, newPoleCoordinates, newKnots, newMultiplicities, tolerance)) {
        return FALSE;
    }

    if (rational) {
        copyCoordinatesToPoles(newPoleCoordinates, newPoles, *newWeights, uDirection);
    } else {
        copyCoordinatesToPoles(newPoleCoordinates, newPoles, uDirection);
    }
    return TRUE;
}

void
BSplineSurfaceKnotModification::increaseDegree(const BOOLEAN uDirection, const int degree, const int newDegree,
    const BOOLEAN periodic, const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>* weights,
    const RangedArray<double>& knots, const RangedArray<int>& multiplicities, RangedArray2D<Vector3Dd>& newPoles,
    RangedArray2D<double>* newWeights, RangedArray<double>& newKnots, RangedArray<int>& newMultiplicities)
{
    BOOLEAN rational = weights != NULL;
    int dimension = 3;
    if (rational) {
        dimension++;
    }

    RangedArray<double> poleCoordinates(1, dimension * poles.getRowLength() * poles.getColLength());
    RangedArray<double> newPoleCoordinates(1, dimension * newPoles.getRowLength() * newPoles.getColLength());

    if (rational) {
        copyPolesToCoordinates(poles, *weights, poleCoordinates, uDirection);
    } else {
        copyPolesToCoordinates(poles, poleCoordinates, uDirection);
    }

    if (uDirection) {
        dimension *= poles.getRowLength();
    } else {
        dimension *= poles.getColLength();
    }

    BSplineCurveDegreeElevation::increaseDegree(degree, newDegree, periodic, dimension, poleCoordinates, knots,
        multiplicities, newPoleCoordinates, newKnots, newMultiplicities);

    if (rational) {
        copyCoordinatesToPoles(newPoleCoordinates, newPoles, *newWeights, uDirection);
    } else {
        copyCoordinatesToPoles(newPoleCoordinates, newPoles, uDirection);
    }
}

void
BSplineSurfaceKnotModification::unperiodize(const BOOLEAN uDirection, const int degree,
    const RangedArray<int>& multiplicities, const RangedArray<double>& knots, const RangedArray2D<Vector3Dd>& poles,
    const RangedArray2D<double>* weights, RangedArray<int>& newMultiplicities, RangedArray<double>& newKnots,
    RangedArray2D<Vector3Dd>& newPoles, RangedArray2D<double>* newWeights)
{
    BOOLEAN rational = weights != NULL;
    int dimension = 3;
    if (rational) {
        dimension++;
    }

    RangedArray<double> poleCoordinates(1, dimension * poles.getRowLength() * poles.getColLength());
    RangedArray<double> newPoleCoordinates(1, dimension * newPoles.getRowLength() * newPoles.getColLength());

    if (rational) {
        copyPolesToCoordinates(poles, *weights, poleCoordinates, uDirection);
    } else {
        copyPolesToCoordinates(poles, poleCoordinates, uDirection);
    }

    if (uDirection) {
        dimension *= poles.getRowLength();
    } else {
        dimension *= poles.getColLength();
    }

    BSplineCurveKnotModification::unperiodize(
        degree, dimension, multiplicities, knots, poleCoordinates, newMultiplicities, newKnots, newPoleCoordinates);

    if (rational) {
        copyCoordinatesToPoles(newPoleCoordinates, newPoles, *newWeights, uDirection);
    } else {
        copyCoordinatesToPoles(newPoleCoordinates, newPoles, uDirection);
    }
}

void
BSplineSurfaceKnotModification::reverse(RangedArray2D<Vector3Dd>& poles, const int last, const BOOLEAN uDirection)
{
    int row;
    int column;
    int reversedLast = last;
    if (uDirection) {
        reversedLast = poles.getLowerRow() + (reversedLast - poles.getLowerRow()) % (poles.getColLength());
        RangedArray2D<Vector3Dd> reversedPoles(0, poles.getColLength() - 1, poles.getLowerCol(), poles.getUpperCol());

        for (row = poles.getLowerRow(); row <= reversedLast; row++) {
            for (column = poles.getLowerCol(); column <= poles.getUpperCol(); column++) {
                reversedPoles(reversedLast - row, column) = poles(row, column);
            }
        }

        for (row = reversedLast + 1; row <= poles.getUpperRow(); row++) {
            for (column = poles.getLowerCol(); column <= poles.getUpperCol(); column++) {
                reversedPoles(reversedLast + poles.getColLength() - row, column) = poles(row, column);
            }
        }

        for (row = poles.getLowerRow(); row <= poles.getUpperRow(); row++) {
            for (column = poles.getLowerCol(); column <= poles.getUpperCol(); column++) {
                poles(row, column) = reversedPoles(row - poles.getLowerRow(), column);
            }
        }
    } else {
        reversedLast = poles.getLowerCol() + (reversedLast - poles.getLowerCol()) % (poles.getRowLength());
        RangedArray2D<Vector3Dd> reversedPoles(poles.getLowerRow(), poles.getUpperRow(), 0, poles.getRowLength() - 1);

        for (column = poles.getLowerCol(); column <= reversedLast; column++) {
            for (row = poles.getLowerRow(); row <= poles.getUpperRow(); row++) {
                reversedPoles(row, reversedLast - column) = poles(row, column);
            }
        }

        for (column = reversedLast + 1; column <= poles.getUpperCol(); column++) {
            for (row = poles.getLowerRow(); row <= poles.getUpperRow(); row++) {
                reversedPoles(row, reversedLast + poles.getRowLength() - column) = poles(row, column);
            }
        }

        for (row = poles.getLowerRow(); row <= poles.getUpperRow(); row++) {
            for (column = poles.getLowerCol(); column <= poles.getUpperCol(); column++) {
                poles(row, column) = reversedPoles(row, column - poles.getLowerCol());
            }
        }
    }
}

void
BSplineSurfaceKnotModification::reverse(RangedArray2D<double>& weights, const int last, const BOOLEAN uDirection)
{
    int row;
    int column;
    int reversedLast = last;
    if (uDirection) {
        reversedLast = weights.getLowerRow() + (reversedLast - weights.getLowerRow()) % (weights.getColLength());
        RangedArray2D<double> reversedWeights(
            0, weights.getColLength() - 1, weights.getLowerCol(), weights.getUpperCol());

        for (row = weights.getLowerRow(); row <= reversedLast; row++) {
            for (column = weights.getLowerCol(); column <= weights.getUpperCol(); column++) {
                reversedWeights(reversedLast - row, column) = weights(row, column);
            }
        }

        for (row = reversedLast + 1; row <= weights.getUpperRow(); row++) {
            for (column = weights.getLowerCol(); column <= weights.getUpperCol(); column++) {
                reversedWeights(reversedLast + weights.getColLength() - row, column) = weights(row, column);
            }
        }

        for (row = weights.getLowerRow(); row <= weights.getUpperRow(); row++) {
            for (column = weights.getLowerCol(); column <= weights.getUpperCol(); column++) {
                weights(row, column) = reversedWeights(row - weights.getLowerRow(), column);
            }
        }
    } else {
        reversedLast = weights.getLowerCol() + (reversedLast - weights.getLowerCol()) % (weights.getRowLength());
        RangedArray2D<double> reversedWeights(
            weights.getLowerRow(), weights.getUpperRow(), 0, weights.getRowLength() - 1);

        for (column = weights.getLowerCol(); column <= reversedLast; column++) {
            for (row = weights.getLowerRow(); row <= weights.getUpperRow(); row++) {
                reversedWeights(row, reversedLast - column) = weights(row, column);
            }
        }

        for (column = reversedLast + 1; column <= weights.getUpperCol(); column++) {
            for (row = weights.getLowerRow(); row <= weights.getUpperRow(); row++) {
                reversedWeights(row, reversedLast + weights.getRowLength() - column) = weights(row, column);
            }
        }

        for (row = weights.getLowerRow(); row <= weights.getUpperRow(); row++) {
            for (column = weights.getLowerCol(); column <= weights.getUpperCol(); column++) {
                weights(row, column) = reversedWeights(row, column - weights.getLowerCol());
            }
        }
    }
}
