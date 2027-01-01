package vsdk.toolkit.environment.geometry.surface.nurbs;

import java.io.Serial;
import java.io.Serializable;

import vsdk.toolkit.common.dataStructures.RangedArray;
import vsdk.toolkit.common.dataStructures.RangedArray2D;
import vsdk.toolkit.common.dataStructures.RangedArray2DOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfInts;
import vsdk.toolkit.environment.geometry.curve.nurbs.NurbsTolerances;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineBasis;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.InvalidBSplineException;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.UnitWeights;

/**
 * What defines a NURBS surface, and nothing else: a basis for each parameter, a grid of poles and a weight for each
 * pole.
 *
 * The point of the surface at (u, v) is sum(Ni(u) * Nj(v) * wij * Pij) / sum(Ni(u) * Nj(v) * wij). The row of a pole is
 * the index of its function of u, and the column the one of its function of v. This class only keeps the data
 * consistent;
 * _NurbsSurfaceEvaluation answers questions about the surface, and _NurbsSurfaceModification changes its bases.
 *
 * The arrays start at 1. Where a method works in one of the two directions, `inUDirection` chooses it.
 */
public class _NurbsSurfaceData implements Serializable
{
    @Serial private static final long serialVersionUID = 20270101L;

    private BSplineBasis uBasis;
    private BSplineBasis vBasis;
    private final RangedArray2D<Vector3Dd> poles;
    /** All of them are 1, in memory of UnitWeights, if the surface is not rational. */
    private final RangedArray2DOfDoubles weightsArray;
    private boolean uRational = false;
    private boolean vRational = false;

    private void prepareWeightChange()
    {
        if (!isRational()) {
            // The weights of a surface that is not rational are in shared memory
            weightsArray.move(new RangedArray2DOfDoubles(weightsArray));
        }
    }

    private void updateRational()
    {
        uRational = false;
        vRational = false;
        for (int row = 1; row <= weightsArray.getUpperRow() && !(uRational && vRational); row++) {
            for (int column = 1; column <= weightsArray.getUpperCol(); column++) {
                uRational = uRational || (column < weightsArray.getUpperCol() &&
                    isDifferentWeight(weightsArray.getValue(row, column), weightsArray.getValue(row, column + 1)));
                vRational = vRational || (row < weightsArray.getUpperRow() &&
                    isDifferentWeight(weightsArray.getValue(row, column), weightsArray.getValue(row + 1, column)));
            }
        }
        if (!isRational()) {
            weightsArray.move(UnitWeights.forSurface(poles.getColLength(), poles.getRowLength()));
        }
    }

    /** Without weights. Throws InvalidBSplineException if the data do not define a surface. */
    public _NurbsSurfaceData(RangedArray2D<Vector3Dd> poles, RangedArrayOfDoubles uKnots, RangedArrayOfDoubles vKnots,
        RangedArrayOfInts uMultiplicities, RangedArrayOfInts vMultiplicities, int uDegree, int vDegree,
        boolean uPeriodic, boolean vPeriodic)
    {
        uBasis = new BSplineBasis(uKnots, uMultiplicities, uDegree, uPeriodic);
        vBasis = new BSplineBasis(vKnots, vMultiplicities, vDegree, vPeriodic);
        weightsArray = UnitWeights.forSurface(poles.getColLength(), poles.getRowLength());
        if (poles.getColLength() < 2 || poles.getRowLength() < 2) {
            throw new InvalidBSplineException("NurbsSurface: at least 2 poles required");
        }
        if (poles.getColLength() != uBasis.getNumberOfFunctions()) {
            throw new InvalidBSplineException("NurbsSurface: # U Poles and degree mismatch");
        }
        if (poles.getRowLength() != vBasis.getNumberOfFunctions()) {
            throw new InvalidBSplineException("NurbsSurface: # V Poles and degree mismatch");
        }
        this.poles = new RangedArray2D<>(1, poles.getColLength(), 1, poles.getRowLength());
        this.poles.copyValues(poles);
    }

    /** Throws InvalidBSplineException if the data do not define a surface. */
    public _NurbsSurfaceData(RangedArray2D<Vector3Dd> poles, RangedArray2DOfDoubles weights,
        RangedArrayOfDoubles uKnots, RangedArrayOfDoubles vKnots, RangedArrayOfInts uMultiplicities,
        RangedArrayOfInts vMultiplicities, int uDegree, int vDegree, boolean uPeriodic, boolean vPeriodic)
    {
        this(poles, uKnots, vKnots, uMultiplicities, vMultiplicities, uDegree, vDegree, uPeriodic, vPeriodic);
        if (weights.getColLength() != poles.getColLength()) {
            throw new InvalidBSplineException("NurbsSurface: U Weights and Poles array size mismatch");
        }
        if (weights.getRowLength() != poles.getRowLength()) {
            throw new InvalidBSplineException("NurbsSurface: V Weights and Poles array size mismatch");
        }
        for (int row = weights.getLowerRow(); row <= weights.getUpperRow(); row++) {
            for (int column = weights.getLowerCol(); column <= weights.getUpperCol(); column++) {
                if (weights.getValue(row, column) <= NurbsTolerances.RESOLUTION) {
                    throw new InvalidBSplineException("NurbsSurface: Weights values too small");
                }
            }
        }

        RangedArray2DOfDoubles ownWeights = new RangedArray2DOfDoubles(1, poles.getColLength(), 1,
            poles.getRowLength());
        ownWeights.copyValues(weights);
        this.weightsArray.move(ownWeights);
        updateRational();
    }

    public _NurbsSurfaceData(_NurbsSurfaceData other)
    {
        uBasis = new BSplineBasis(other.uBasis);
        vBasis = new BSplineBasis(other.vBasis);
        poles = new RangedArray2D<>(other.poles);
        weightsArray = other.isRational() ? new RangedArray2DOfDoubles(other.weightsArray)
            : UnitWeights.forSurface(other.poles.getColLength(), other.poles.getRowLength());
        uRational = other.uRational;
        vRational = other.vRational;
    }

    public BSplineBasis getUBasis()
    {
        return uBasis;
    }

    public BSplineBasis getVBasis()
    {
        return vBasis;
    }

    public BSplineBasis getBasis(boolean inUDirection)
    {
        return inUDirection ? uBasis : vBasis;
    }

    public RangedArray2D<Vector3Dd> getPoles()
    {
        return poles;
    }

    public int getNumberOfUPoles()
    {
        return poles.getColLength();
    }

    public int getNumberOfVPoles()
    {
        return poles.getRowLength();
    }

    public int getNumberOfPoles(boolean inUDirection)
    {
        return inUDirection ? getNumberOfUPoles() : getNumberOfVPoles();
    }

    /** The grid of weights, also when the surface is not rational: then all of them are 1. */
    public RangedArray2DOfDoubles getWeightsArray()
    {
        return weightsArray;
    }

    /** The grid of weights, or null when the surface is not rational. */
    public RangedArray2DOfDoubles getWeights()
    {
        return isRational() ? weightsArray : null;
    }

    /** Tells if the weights change along the rows. */
    public boolean isURational()
    {
        return uRational;
    }

    /** Tells if the weights change along the columns. */
    public boolean isVRational()
    {
        return vRational;
    }

    public boolean isRational()
    {
        return uRational || vRational;
    }

    public void setPole(int uIndex, int vIndex, Vector3Dd pole)
    {
        if (uIndex < 1 || uIndex > poles.getColLength() || vIndex < 1 || vIndex > poles.getRowLength()) {
            throw new IndexOutOfBoundsException("NurbsSurface::setPole: Index and #pole mismatch");
        }
        poles.setValue(uIndex, vIndex, pole);
    }

    /** Changes poles of a row (the ones with the same index of u) or of a column, in the range of the array. */
    public void setPoleLine(boolean isRow, int index, RangedArray<Vector3Dd> lineValues)
    {
        checkLine(index, getNumberOfPoles(isRow), lineValues.getLower(), lineValues.getUpper(),
            getNumberOfPoles(!isRow));
        for (int lineIndex = lineValues.getLower(); lineIndex <= lineValues.getUpper(); lineIndex++) {
            poles.setValue(isRow ? index : lineIndex, isRow ? lineIndex : index, lineValues.getValue(lineIndex));
        }
    }

    /** Changes a weight. The surface can start or stop being rational. */
    public void setWeight(int uIndex, int vIndex, double weight)
    {
        if (weight <= NurbsTolerances.RESOLUTION) {
            throw new InvalidBSplineException("NurbsSurface::setWeight: Weight too small");
        }
        if (uIndex < 1 || uIndex > poles.getColLength() || vIndex < 1 || vIndex > poles.getRowLength()) {
            throw new IndexOutOfBoundsException("NurbsSurface::setWeight: Index and #pole mismatch");
        }
        prepareWeightChange();
        weightsArray.setValue(uIndex, vIndex, weight);
        updateRational();
    }

    /** Changes weights of a row (the ones with the same index of u) or of a column, in the range of the array. */
    public void setWeightLine(boolean isRow, int index, RangedArrayOfDoubles lineValues)
    {
        checkLine(index, getNumberOfPoles(isRow), lineValues.getLower(), lineValues.getUpper(),
            getNumberOfPoles(!isRow));
        for (int lineIndex = lineValues.getLower(); lineIndex <= lineValues.getUpper(); lineIndex++) {
            if (lineValues.getValue(lineIndex) <= NurbsTolerances.RESOLUTION) {
                throw new InvalidBSplineException("NurbsSurface: Weight too small");
            }
        }
        prepareWeightChange();
        for (int lineIndex = lineValues.getLower(); lineIndex <= lineValues.getUpper(); lineIndex++) {
            weightsArray.setValue(isRow ? index : lineIndex, isRow ? lineIndex : index, lineValues.getValue(lineIndex));
        }
        updateRational();
    }

    /** Takes as many poles as there were. */
    public void setPoles(RangedArray2D<Vector3Dd> value)
    {
        poles.move(value);
    }

    /** Takes the poles and, if the surface is rational, the weights; otherwise the weights are not used. */
    public void setPolesAndWeights(RangedArray2D<Vector3Dd> newPoles, RangedArray2DOfDoubles newWeights)
    {
        poles.move(newPoles);
        if (isRational()) {
            weightsArray.move(newWeights);
        } else {
            weightsArray.move(UnitWeights.forSurface(poles.getColLength(), poles.getRowLength()));
        }
    }

    /** The parameters u and v change their places. */
    public void exchangeUV()
    {
        int numberOfUPoles = poles.getRowLength();
        int numberOfVPoles = poles.getColLength();
        RangedArray2D<Vector3Dd> newPoles = RangedArray2D.filled(1, numberOfUPoles, 1, numberOfVPoles, new Vector3Dd());
        RangedArray2DOfDoubles newWeights = new RangedArray2DOfDoubles();
        if (isRational()) {
            newWeights.move(new RangedArray2DOfDoubles(1, numberOfUPoles, 1, numberOfVPoles));
        }
        for (int row = 1; row <= numberOfUPoles; row++) {
            for (int column = 1; column <= numberOfVPoles; column++) {
                newPoles.setValue(row, column, poles.getValue(column, row));
                if (isRational()) {
                    newWeights.setValue(row, column, weightsArray.getValue(column, row));
                }
            }
        }
        setPolesAndWeights(newPoles, newWeights);
        boolean oldURational = uRational;
        uRational = vRational;
        vRational = oldURational;
        BSplineBasis oldUBasis = uBasis;
        uBasis = vBasis;
        vBasis = oldUBasis;
    }

    /** Multiplies the poles by the matrix. */
    public void transform(Matrix4x4d matrix)
    {
        for (int column = 1; column <= poles.getUpperCol(); column++) {
            for (int row = 1; row <= poles.getUpperRow(); row++) {
                poles.setValue(row, column, matrix.multiply(poles.getValue(row, column)));
            }
        }
    }

    /** Tells if two weights that are together in the grid are different. */
    private static boolean isDifferentWeight(double weight, double next)
    {
        return Math.abs(weight - next) > Math.ulp(Math.abs(weight));
    }

    /** Throws the exceptions of a line of values that does not fit in the grid. */
    private static void checkLine(int index, int numberOfLines, int lowerIndex, int upperIndex, int length)
    {
        if (index < 1 || index > numberOfLines) {
            throw new IndexOutOfBoundsException("NurbsSurface: Index and #pole mismatch");
        }
        if (lowerIndex < 1 || lowerIndex > length || upperIndex < 1 || upperIndex > length) {
            throw new InvalidBSplineException("NurbsSurface: invalid array dimension");
        }
    }
}
