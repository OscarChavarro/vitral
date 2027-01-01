package vsdk.toolkit.environment.geometry.curve.nurbs;

import java.io.Serial;
import java.io.Serializable;

import vsdk.toolkit.common.dataStructures.RangedArray;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfInts;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineBasis;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.InvalidBSplineException;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.UnitWeights;

/**
 * What defines a NURBS curve, and nothing else: a basis, a pole for each function of the basis and a weight for each
 * pole.
 *
 * The point of the curve at u is sum(Ni(u) * wi * Pi) / sum(Ni(u) * wi). When all the weights are equal the curve is
 * not rational, and the divisor is constant. This class only keeps the data consistent; _NurbsCurveEvaluation answers
 * questions about the curve, and _NurbsCurveModification changes its basis without changing its shape.
 *
 * The arrays start at 1.
 */
public class _NurbsCurveData implements Serializable
{
    @Serial private static final long serialVersionUID = 20270101L;

    private final BSplineBasis basis;
    private final RangedArray<Vector3Dd> poles;
    /** All of them are 1, in memory of UnitWeights, if the curve is not rational. */
    private final RangedArrayOfDoubles weightsArray;
    private boolean rational = false;

    /** Without weights. Throws InvalidBSplineException if the data do not define a curve. */
    public _NurbsCurveData(RangedArray<Vector3Dd> poles, RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities,
        int degree, boolean periodic)
    {
        basis = new BSplineBasis(knots, multiplicities, degree, periodic);
        weightsArray = UnitWeights.forCurve(poles.getLength());
        if (poles.getLength() < 2) {
            throw new InvalidBSplineException("BSpline curve: at least 2 poles required");
        }
        if (poles.getLength() != basis.getNumberOfFunctions()) {
            throw new InvalidBSplineException("BSpline curve: # Poles and degree mismatch");
        }
        this.poles = new RangedArray<>(1, poles.getLength());
        this.poles.copyValues(poles);
    }

    /**
     * Throws InvalidBSplineException if the data do not define a curve.
     * @param checkRational if it is false, the curve is rational also when all the weights are equal
     */
    public _NurbsCurveData(RangedArray<Vector3Dd> poles, RangedArrayOfDoubles weights, RangedArrayOfDoubles knots,
        RangedArrayOfInts multiplicities, int degree, boolean periodic, boolean checkRational)
    {
        this(poles, knots, multiplicities, degree, periodic);
        if (weights.getLength() != poles.getLength()) {
            throw new InvalidBSplineException("NurbsCurve: Weights and Poles array size mismatch");
        }
        for (int weightIndex = weights.getLower(); weightIndex <= weights.getUpper(); weightIndex++) {
            if (weights.getValue(weightIndex) <= NurbsTolerances.RESOLUTION) {
                throw new InvalidBSplineException("NurbsCurve: Weights values too small");
            }
        }
        rational = !checkRational || isRationalWeights(weights);
        if (rational) {
            RangedArrayOfDoubles ownWeights = new RangedArrayOfDoubles(1, weights.getLength());
            ownWeights.copyValues(weights);
            this.weightsArray.move(ownWeights);
        }
    }

    public _NurbsCurveData(_NurbsCurveData other)
    {
        basis = new BSplineBasis(other.basis);
        poles = new RangedArray<>(other.poles);
        weightsArray = other.rational ? new RangedArrayOfDoubles(other.weightsArray)
            : UnitWeights.forCurve(other.poles.getLength());
        rational = other.rational;
    }

    public BSplineBasis getBasis()
    {
        return basis;
    }

    public RangedArray<Vector3Dd> getPoles()
    {
        return poles;
    }

    public int getNumberOfPoles()
    {
        return poles.getLength();
    }

    /** The array of weights, also when the curve is not rational: then all of them are 1. */
    public RangedArrayOfDoubles getWeightsArray()
    {
        return weightsArray;
    }

    /** The array of weights, or null when the curve is not rational. */
    public RangedArrayOfDoubles getWeights()
    {
        return rational ? weightsArray : null;
    }

    public boolean isRational()
    {
        return rational;
    }

    /** Changes a pole. Throws IndexOutOfBoundsException. */
    public void setPole(int index, Vector3Dd pole)
    {
        if (index < 1 || index > poles.getLength()) {
            throw new IndexOutOfBoundsException("BSpline curve: SetPole: index and #pole mismatch");
        }
        poles.setValue(index, pole);
    }

    /** Takes as many poles as there were. */
    public void setPoles(RangedArray<Vector3Dd> value)
    {
        poles.move(value);
    }

    /** Changes a weight. The curve can start or stop being rational. */
    public void setWeight(int index, double weight)
    {
        if (index < 1 || index > poles.getLength()) {
            throw new IndexOutOfBoundsException("BSpline curve: SetWeight: Index and #pole mismatch");
        }
        if (weight <= NurbsTolerances.RESOLUTION) {
            throw new InvalidBSplineException("BSpline curve: SetWeight: Weight too small");
        }

        if (!rational) {
            if (Math.abs(weight - 1.) <= NurbsTolerances.RESOLUTION) {
                return;
            }
            // The weights of a curve that is not rational are in shared memory
            weightsArray.move(new RangedArrayOfDoubles(weightsArray));
            weightsArray.setValue(index, weight);
            rational = true;
            return;
        }

        weightsArray.setValue(index, weight);
        rational = isRationalWeights(weightsArray);
        if (!rational) {
            weightsArray.move(UnitWeights.forCurve(poles.getLength()));
        }
    }

    /** Takes the poles and, if the curve is rational, the weights; otherwise the weights are not used. */
    public void setPolesAndWeights(RangedArray<Vector3Dd> newPoles, RangedArrayOfDoubles newWeights)
    {
        poles.move(newPoles);
        if (rational) {
            weightsArray.move(newWeights);
        } else {
            weightsArray.move(UnitWeights.forCurve(poles.getLength()));
        }
    }

    /** Multiplies the poles by the matrix. */
    public void transform(Matrix4x4d matrix)
    {
        for (int poleIndex = 1; poleIndex <= poles.getLength(); poleIndex++) {
            poles.setValue(poleIndex, matrix.multiply(poles.getValue(poleIndex)));
        }
    }

    /** Tells if the basis, the poles and the weights are equal, the poles within the tolerance. */
    public boolean isEqual(_NurbsCurveData other, double tolerance)
    {
        RangedArrayOfDoubles knots = basis.getKnots();
        RangedArrayOfInts multiplicities = basis.getMultiplicities();
        RangedArrayOfDoubles otherKnots = other.basis.getKnots();
        if (basis.getDegree() != other.basis.getDegree() || rational != other.rational ||
            knots.getLength() != otherKnots.getLength() || poles.getLength() != other.poles.getLength()) {
            return false;
        }

        for (int poleIndex = 1; poleIndex <= poles.getLength(); poleIndex++) {
            Vector3Dd pole = poles.getValue(poleIndex);
            Vector3Dd otherPole = other.poles.getValue(poleIndex);
            if (Math.abs(pole.x() - otherPole.x()) > tolerance || Math.abs(pole.y() - otherPole.y()) > tolerance ||
                Math.abs(pole.z() - otherPole.z()) > tolerance) {
                return false;
            }
        }

        for (int knotIndex = 1; knotIndex <= knots.getLength(); knotIndex++) {
            if (Math.abs(knots.getValue(knotIndex) - otherKnots.getValue(knotIndex)) > NurbsTolerances.getParametric(
                tolerance) || multiplicities.getValue(knotIndex) != other.basis.getMultiplicities().getValue(
                knotIndex)) {
                return false;
            }
        }

        if (rational) {
            for (int weightIndex = 1; weightIndex <= weightsArray.getLength(); weightIndex++) {
                if (Math.abs(weightsArray.getValue(weightIndex) - other.weightsArray.getValue(weightIndex)) > Math.ulp(
                    weightsArray.getValue(weightIndex))) {
                    return false;
                }
            }
        }
        return true;
    }

    /** Tells if there are different weights. */
    private static boolean isRationalWeights(RangedArrayOfDoubles weights)
    {
        for (int weightIndex = weights.getLower(); weightIndex < weights.getUpper(); weightIndex++) {
            if (Math.abs(weights.getValue(weightIndex) - weights.getValue(weightIndex +
                1)) > NurbsTolerances.RESOLUTION) {
                return true;
            }
        }
        return false;
    }
}
