package vsdk.toolkit.environment.geometry.surface.nurbs;

import vsdk.toolkit.common.dataStructures.RangedArray2D;
import vsdk.toolkit.common.dataStructures.RangedArray2DOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfInts;
import vsdk.toolkit.environment.geometry.curve.nurbs.InvalidNurbsSegmentException;
import vsdk.toolkit.environment.geometry.curve.nurbs.NurbsTolerances;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineBasis;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineCurveAlgorithms;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineCurveDegreeElevation;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineCurveKnotModification;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineKnotAlgorithms;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineSurfaceAlgorithms;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineSurfaceDeformation;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineSurfaceKnotModification;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.InvalidBSplineException;

/**
 * Changes the data of a NURBS surface: other knots, other degree, another origin or a part of the surface, without
 * changing the shape of what remains; and moves poles so that the surface goes through a point.
 *
 * Each operation works in one of the two parameters, that `inUDirection` chooses. The functions that can leave the
 * surface as it was return false in that case.
 */
public class _NurbsSurfaceModification
{
    /**
     * Poles and weights that an algorithm computes, for a surface with another number of poles in one of the
     * parameters.
     */
    private static class NewPoles
    {
        private final RangedArray2D<Vector3Dd> poles;
        /** Empty if the surface is not rational. */
        private RangedArray2DOfDoubles weights = new RangedArray2DOfDoubles();
        private final boolean rational;

        public NewPoles(_NurbsSurfaceData surface, int numberOfUPoles, int numberOfVPoles)
        {
            poles = RangedArray2D.filled(1, numberOfUPoles, 1, numberOfVPoles, new Vector3Dd());
            rational = surface.isRational();
            if (rational) {
                weights = new RangedArray2DOfDoubles(1, numberOfUPoles, 1, numberOfVPoles);
            }
        }

        public NewPoles(_NurbsSurfaceData surface, boolean inUDirection, int numberOfPoles)
        {
            this(surface, inUDirection ? numberOfPoles : surface.getNumberOfUPoles(),
                inUDirection ? surface.getNumberOfVPoles() : numberOfPoles);
        }

        public RangedArray2D<Vector3Dd> getPoles()
        {
            return poles;
        }

        /** The argument of the algorithms: null if the surface is not rational. */
        public RangedArray2DOfDoubles getWeights()
        {
            return rational ? weights : BSplineSurfaceAlgorithms.noWeights();
        }

        /** Takes a pole of the surface, with its weight. */
        public void copy(int row, int column, _NurbsSurfaceData surface, int sourceRow, int sourceColumn)
        {
            poles.setValue(row, column, surface.getPoles().getValue(sourceRow, sourceColumn));
            if (rational) {
                weights.setValue(row, column, surface.getWeightsArray().getValue(sourceRow, sourceColumn));
            }
        }

        public void moveTo(_NurbsSurfaceData surface)
        {
            surface.setPolesAndWeights(poles, weights);
        }
    }

    /** Cut of a surface in one of its parameters, by steps, because the ones of u and v alternate. */
    private static class DirectionCut
    {
        private final _NurbsSurfaceData surface;
        private final boolean inUDirection;
        private final Interval interval;
        /** 0 if the direction is not periodic. */
        private double period = 0.0;
        private double length;
        /** Start of the interval, inside of the domain. */
        private double start = 0.0;
        private int firstKnot = 0;
        private int lastKnot = 0;

        private int getPoleIndex(int knotIndex)
        {
            BSplineBasis basis = surface.getBasis(inUDirection);
            return BSplineKnotAlgorithms.getPoleIndex(basis.getDegree(), knotIndex, basis.isPeriodic(),
                basis.getMultiplicities()) + 1;
        }

        public DirectionCut(_NurbsSurfaceData surface, boolean inUDirection, Interval interval)
        {
            this.surface = surface;
            this.inUDirection = inUDirection;
            this.interval = interval;
            length = interval.getLast() - interval.getFirst();
            BSplineBasis basis = surface.getBasis(inUDirection);
            if (basis.isPeriodic()) {
                period = basis.getKnots().getLast() - basis.getKnots().getFirst();
                if (length - period > NurbsTolerances.PARAMETRIC_CONFUSION) {
                    throw new InvalidNurbsSegmentException("NurbsSurface::segment");
                }
                length = Math.min(length, period);
            } else if (interval.isCut() && Math.abs(basis.getKnots().getLast() - normalize(basis,
                interval.getFirst())) <= interval.getTolerance()) {
                throw new InvalidNurbsSegmentException("NurbsSurface::segment: it starts at the end of the surface");
            }
        }

        /** Inserts the ends of the interval in the knots. */
        public void insertEnds()
        {
            BSplineBasis basis = surface.getBasis(inUDirection);
            start = normalize(basis, interval.getFirst());
            double endParameter = normalize(basis, interval.getLast());
            if (interval.isCut()) {
                RangedArrayOfDoubles endParameters = new RangedArrayOfDoubles(1, 2);
                endParameters.setValue(1, Math.min(start, endParameter));
                endParameters.setValue(2, Math.max(start, endParameter));
                _NurbsSurfaceModification.insertKnots(surface, inUDirection, endParameters,
                    RangedArrayOfInts.filled(1, 2, basis.getDegree()), interval.getTolerance(), true);
            }
        }

        /** Finds the knots of the interval, in a surface that starts at it and is not periodic. */
        public void findKnots()
        {
            BSplineBasis basis = surface.getBasis(inUDirection);
            double tolerance = interval.getTolerance();
            if (basis.isPeriodic() && interval.isCut()) {
                _NurbsSurfaceModification.setOrigin(surface, inUDirection, findKnot(basis, interval.getFirst(),
                    tolerance));
                if (Math.abs(basis.getLastParameter() - start) <= tolerance) {
                    // the same iso at the end of the period
                    start = basis.getFirstParameter();
                }
                _NurbsSurfaceModification.setNotPeriodic(surface, inUDirection);
            }
            if (!interval.isCut()) {
                firstKnot = 1;
                lastKnot = basis.getKnots().getLength();
                return;
            }
            firstKnot = findKnot(basis, start, tolerance);
            lastKnot = findKnot(basis, start + length, tolerance, firstKnot);
            completeMultiplicity(surface, inUDirection, firstKnot);
            completeMultiplicity(surface, inUDirection, lastKnot);
        }

        public int getFirstPole()
        {
            return interval.isCut() ? getPoleIndex(firstKnot) : 1;
        }

        public int getLastPole()
        {
            int numberOfPoles = surface.getNumberOfPoles(inUDirection);
            return interval.isCut() ? Math.min(getPoleIndex(lastKnot), numberOfPoles) : numberOfPoles;
        }

        /**
         * Leaves only the knots of the interval. The ones of a periodic direction return to the period where it starts.
         */
        public void cutBasis()
        {
            BSplineBasis basis = surface.getBasis(inUDirection);
            int degree = basis.getDegree();
            int numberOfKnots = lastKnot - firstKnot + 1;
            RangedArrayOfDoubles knots = new RangedArrayOfDoubles(1, numberOfKnots);
            RangedArrayOfInts multiplicities = new RangedArrayOfInts(1, numberOfKnots);
            for (int knotIndex = 1; knotIndex <= numberOfKnots; knotIndex++) {
                knots.setValue(knotIndex, basis.getKnots().getValue(firstKnot + knotIndex - 1));
                multiplicities.setValue(knotIndex, basis.getMultiplicities().getValue(firstKnot + knotIndex - 1));
            }
            if (interval.isCut()) {
                multiplicities.setValue(1, degree + 1);
                multiplicities.setValue(numberOfKnots, degree + 1);
            }
            double shift = start - interval.getFirst();
            // a start that only moved to a knot that it touches is in its period
            if (period > 0 && interval.isCut() && length > 0 && Math.abs(shift) > period / 2) {
                for (int knotIndex = 2; knotIndex < numberOfKnots; knotIndex++) {
                    knots.setValue(knotIndex, knots.getValue(knotIndex) - shift);
                }
                knots.setValue(1, interval.getFirst());
                knots.setValue(numberOfKnots, interval.getFirst() + length);
            }
            surface.getBasis(inUDirection).assign(knots, multiplicities, degree, basis.isPeriodic());
        }
    }

    /** Part of the domain of one parameter that remains after segment. */
    public static class Interval
    {
        private double first;
        private double last;
        private double tolerance;
        private boolean cut;

        /** @param cut if it is false, the interval is the whole domain, and the basis keeps its knots */
        public Interval(double first, double last, double tolerance, boolean cut)
        {
            this.first = first;
            this.last = last;
            this.tolerance = tolerance;
            this.cut = cut;
        }

        public double getFirst()
        {
            return first;
        }

        public double getLast()
        {
            return last;
        }

        public double getTolerance()
        {
            return tolerance;
        }

        public boolean isCut()
        {
            return cut;
        }
    }

    /** Throws InvalidBSplineException if the degree is lower than the one of the surface, or too high. */
    public static boolean increaseDegree(_NurbsSurfaceData surface, boolean inUDirection, int degree)
    {
        BSplineBasis basis = surface.getBasis(inUDirection);
        int oldDegree = basis.getDegree();
        if (degree == oldDegree) {
            return false;
        }
        if (degree < oldDegree || degree > BSplineCurveAlgorithms.getMaximumDegree()) {
            throw new InvalidBSplineException("NurbsSurface::increaseDegree: bad degree value");
        }

        NewPoles newPoles = new NewPoles(surface, inUDirection,
            surface.getNumberOfPoles(inUDirection) + (degree - oldDegree) * (basis.getLastKnotIndex() -
            basis.getFirstKnotIndex()));
        int numberOfKnots = BSplineCurveDegreeElevation.increaseDegreeCountKnots(oldDegree, degree, basis.isPeriodic(),
            basis.getMultiplicities());
        RangedArrayOfDoubles knots = new RangedArrayOfDoubles(1, numberOfKnots);
        RangedArrayOfInts multiplicities = new RangedArrayOfInts(1, numberOfKnots);
        BSplineSurfaceKnotModification.increaseDegree(inUDirection, oldDegree, degree, basis.isPeriodic(),
            surface.getPoles(), surface.getWeights(), basis.getKnots(), basis.getMultiplicities(),
            newPoles.getPoles(), newPoles.getWeights(), knots, multiplicities);

        newPoles.moveTo(surface);
        surface.getBasis(inUDirection).assign(knots, multiplicities, degree, basis.isPeriodic());
        return true;
    }

    /**
     * Inserts knots, or increases the multiplicity of the ones that the surface has within the tolerance.
     * @param addMultiplicities the multiplicities are added to the ones that the knots have; otherwise they are the
     *   final ones
     */
    public static boolean insertKnots(_NurbsSurfaceData surface, boolean inUDirection, RangedArrayOfDoubles newKnots,
        RangedArrayOfInts newMultiplicities, double tolerance, boolean addMultiplicities)
    {
        BSplineBasis basis = surface.getBasis(inUDirection);
        int[] numberOfPoles = new int[1];
        int[] numberOfKnots = new int[1];
        if (!(BSplineCurveKnotModification.prepareInsertKnots(basis.getDegree(), basis.isPeriodic(), basis.getKnots(),
            basis.getMultiplicities(), newKnots, newMultiplicities, numberOfPoles, numberOfKnots, tolerance,
            addMultiplicities))) {
            throw new InvalidBSplineException("NurbsSurface::insertKnots");
        }
        if (numberOfPoles[0] == surface.getNumberOfPoles(inUDirection)) {
            return false;
        }

        NewPoles newPoles = new NewPoles(surface, inUDirection, numberOfPoles[0]);
        RangedArrayOfDoubles knots = new RangedArrayOfDoubles(1, numberOfKnots[0]);
        RangedArrayOfInts multiplicities = new RangedArrayOfInts(1, numberOfKnots[0]);
        BSplineSurfaceKnotModification.insertKnots(inUDirection, basis.getDegree(), basis.isPeriodic(),
            surface.getPoles(), surface.getWeights(), basis.getKnots(), basis.getMultiplicities(), newKnots,
            newMultiplicities, newPoles.getPoles(), newPoles.getWeights(), knots, multiplicities, tolerance,
            addMultiplicities);

        newPoles.moveTo(surface);
        surface.getBasis(inUDirection).assign(knots, multiplicities, basis.getDegree(), basis.isPeriodic());
        return true;
    }

    /**
     * Reduces the multiplicity of a knot, and removes it if it is 0, when the surface moves less than the tolerance.
     * @param changed tells if the surface is another one
     * @return false if it was not possible
     */
    public static boolean removeKnot(_NurbsSurfaceData surface, boolean inUDirection, int knotIndex, int multiplicity,
        double tolerance, boolean[] changed)
    {
        changed[0] = false;
        if (multiplicity < 0) {
            return true;
        }

        BSplineBasis basis = surface.getBasis(inUDirection);
        int firstKnot = basis.getFirstKnotIndex();
        int lastKnot = basis.getLastKnotIndex();
        if (basis.isPeriodic() ? (knotIndex < firstKnot || knotIndex > lastKnot) : (knotIndex <= firstKnot ||
            knotIndex >= lastKnot)) {
            throw new IndexOutOfBoundsException("NurbsSurface::removeKnot: invalid Index");
        }

        int numberOfRemovals = basis.getMultiplicities().getValue(knotIndex) - multiplicity;
        if (numberOfRemovals <= 0) {
            return true;
        }

        int numberOfKnots = basis.getKnots().getLength() - (multiplicity == 0 ? 1 : 0);
        NewPoles newPoles = new NewPoles(surface, inUDirection,
            surface.getNumberOfPoles(inUDirection) - numberOfRemovals);
        RangedArrayOfDoubles knots = new RangedArrayOfDoubles(1, numberOfKnots);
        RangedArrayOfInts multiplicities = new RangedArrayOfInts(1, numberOfKnots);
        if (!(BSplineSurfaceKnotModification.removeKnot(inUDirection, knotIndex, multiplicity, basis.getDegree(),
            basis.isPeriodic(), surface.getPoles(), surface.getWeights(), basis.getKnots(), basis.getMultiplicities(),
            newPoles.getPoles(), newPoles.getWeights(), knots, multiplicities, tolerance))) {
            return false;
        }

        newPoles.moveTo(surface);
        surface.getBasis(inUDirection).assign(knots, multiplicities, basis.getDegree(), basis.isPeriodic());
        changed[0] = true;
        return true;
    }

    public static void reverse(_NurbsSurfaceData surface, boolean inUDirection)
    {
        BSplineBasis basis = surface.getBasis(inUDirection);
        int lastPole = basis.isPeriodic() ? basis.getFlatKnots().getUpper() - basis.getDegree() - 1
            : surface.getNumberOfPoles(inUDirection);
        RangedArray2D<Vector3Dd> poles = new RangedArray2D<>(surface.getPoles());
        BSplineSurfaceKnotModification.reverse(poles, lastPole, inUDirection);
        RangedArray2DOfDoubles weights = new RangedArray2DOfDoubles();
        if (surface.isRational()) {
            weights.assign(surface.getWeightsArray());
            BSplineSurfaceKnotModification.reverse(weights, lastPole, inUDirection);
        }
        surface.setPolesAndWeights(poles, weights);
        surface.getBasis(inUDirection).reverse();
    }

    /** Leaves only the part of the surface in two intervals; it is not periodic in the parameters that are cut. */
    public static void segment(_NurbsSurfaceData surface, Interval uInterval, Interval vInterval)
    {
        DirectionCut uCut = new DirectionCut(surface, true, uInterval);
        DirectionCut vCut = new DirectionCut(surface, false, vInterval);
        uCut.insertEnds();
        vCut.insertEnds();
        uCut.findKnots();
        vCut.findKnots();

        int uFirstPole = uCut.getFirstPole();
        int vFirstPole = vCut.getFirstPole();
        int numberOfUPoles = uCut.getLastPole() - uFirstPole + 1;
        int numberOfVPoles = vCut.getLastPole() - vFirstPole + 1;
        NewPoles newPoles = new NewPoles(surface, numberOfUPoles, numberOfVPoles);
        for (int row = 1; row <= numberOfUPoles; row++) {
            for (int column = 1; column <= numberOfVPoles; column++) {
                newPoles.copy(row, column, surface, uFirstPole + row - 1, vFirstPole + column - 1);
            }
        }

        newPoles.moveTo(surface);
        uCut.cutBasis();
        vCut.cutBasis();
    }

    public static void setPeriodic(_NurbsSurfaceData surface, boolean inUDirection)
    {
        surface.getBasis(inUDirection).makePeriodic();
        int numberOfUPoles = inUDirection ? surface.getUBasis().getNumberOfFunctions() : surface.getNumberOfUPoles();
        int numberOfVPoles = inUDirection ? surface.getNumberOfVPoles() : surface.getVBasis().getNumberOfFunctions();
        RangedArray2D<Vector3Dd> poles = new RangedArray2D<>(surface.getPoles());
        poles.resizeWithTrim(1, numberOfUPoles, 1, numberOfVPoles, true);
        RangedArray2DOfDoubles weights = new RangedArray2DOfDoubles();
        if (surface.isRational()) {
            weights.assign(surface.getWeightsArray());
            weights.resizeWithTrim(1, numberOfUPoles, 1, numberOfVPoles, true);
        }
        surface.setPolesAndWeights(poles, weights);
    }

    public static boolean setNotPeriodic(_NurbsSurfaceData surface, boolean inUDirection)
    {
        BSplineBasis basis = surface.getBasis(inUDirection);
        if (!basis.isPeriodic()) {
            return false;
        }

        int[] numberOfKnots = new int[1];
        int[] numberOfPoles = new int[1];
        BSplineCurveKnotModification.prepareUnperiodize(basis.getDegree(), basis.getMultiplicities(), numberOfKnots,
            numberOfPoles);
        NewPoles newPoles = new NewPoles(surface, inUDirection, numberOfPoles[0]);
        RangedArrayOfDoubles knots = new RangedArrayOfDoubles(1, numberOfKnots[0]);
        RangedArrayOfInts multiplicities = new RangedArrayOfInts(1, numberOfKnots[0]);
        BSplineSurfaceKnotModification.unperiodize(inUDirection, basis.getDegree(), basis.getMultiplicities(),
            basis.getKnots(), surface.getPoles(), surface.getWeights(), multiplicities, knots, newPoles.getPoles(),
            newPoles.getWeights());

        newPoles.moveTo(surface);
        surface.getBasis(inUDirection).assign(knots, multiplicities, basis.getDegree(), false);
        return true;
    }

    /** Makes a periodic surface start at another one of its knots. */
    public static void setOrigin(_NurbsSurfaceData surface, boolean inUDirection, int knotIndex)
    {
        int offset = surface.getBasis(inUDirection).moveOrigin(knotIndex) - 1;
        int numberOfUPoles = surface.getNumberOfUPoles();
        int numberOfVPoles = surface.getNumberOfVPoles();
        NewPoles newPoles = new NewPoles(surface, numberOfUPoles, numberOfVPoles);
        for (int row = 1; row <= numberOfUPoles; row++) {
            for (int column = 1; column <= numberOfVPoles; column++) {
                newPoles.copy(row, column, surface, inUDirection ? (row - 1 + offset) % numberOfUPoles + 1 : row,
                    inUDirection ? column : (column - 1 + offset) % numberOfVPoles + 1);
            }
        }
        newPoles.moveTo(surface);
    }

    /**
     * Moves the point at (u, v) by a displacement, changing only the poles of a rectangle of the grid. The indices of
     * the poles that change are 0 if it was not possible.
     */
    public static boolean movePoint(_NurbsSurfaceData surface, double uParameter, double vParameter,
        Vector3Dd displacement, int uFirstPole, int uLastPole, int vFirstPole, int vLastPole, int[] uFirstModifiedPole,
        int[] uLastModifiedPole, int[] vFirstModifiedPole, int[] vLastModifiedPole)
    {
        int numberOfUPoles = surface.getNumberOfUPoles();
        int numberOfVPoles = surface.getNumberOfVPoles();
        if (uFirstPole < 1 || uLastPole > numberOfUPoles || uFirstPole > uLastPole || vFirstPole < 1 ||
            vLastPole > numberOfVPoles || vFirstPole > vLastPole) {
            throw new IndexOutOfBoundsException("NurbsSurface::movePoint: Index and #pole mismatch");
        }

        BSplineBasis uBasis = surface.getUBasis();
        BSplineBasis vBasis = surface.getVBasis();
        double uNormalizedParameter = uBasis.normalizeParameter(uParameter);
        double vNormalizedParameter = vBasis.normalizeParameter(vParameter);
        RangedArray2D<Vector3Dd> poles = RangedArray2D.filled(1, numberOfUPoles, 1, numberOfVPoles, new Vector3Dd());
        BSplineSurfaceDeformation.movePoint(uNormalizedParameter, vNormalizedParameter, displacement, uFirstPole,
            uLastPole, vFirstPole, vLastPole, uBasis.getDegree(), vBasis.getDegree(), surface.isRational(),
            surface.getPoles(), surface.getWeightsArray(), uBasis.getFlatKnots(), vBasis.getFlatKnots(),
            uFirstModifiedPole, uLastModifiedPole, vFirstModifiedPole, vLastModifiedPole, poles);
        if (uFirstModifiedPole[0] == 0) {
            return false;
        }
        surface.setPoles(poles);
        return true;
    }

    /** The parameter inside of the domain, or at the knot that it touches. */
    private static double normalize(BSplineBasis basis, double parameter)
    {
        RangedArrayOfDoubles knots = basis.getKnots();
        int[] knotIndex = {0};
        double[] newParameter = new double[1];
        BSplineKnotAlgorithms.locateParameter(basis.getDegree(), knots, basis.getMultiplicities(), parameter,
            basis.isPeriodic(), knots.getLower(), knots.getUpper(), knotIndex, newParameter);
        return newParameter[0];
    }

    /**
     * Knot where the interval of the parameter starts, or the next one if it is equal within the tolerance. It is
     * always after the taken one.
     */
    private static int findKnot(BSplineBasis basis, double parameter, double tolerance, int takenKnot)
    {
        RangedArrayOfDoubles knots = basis.getKnots();
        int[] knotIndex = {0};
        double[] newParameter = new double[1];
        BSplineKnotAlgorithms.locateParameter(basis.getDegree(), knots, basis.getMultiplicities(), parameter,
            basis.isPeriodic(), knots.getLower(), knots.getUpper(), knotIndex, newParameter);
        return Math.max(Math.abs(knots.getValue(knotIndex[0] + 1) - newParameter[0]) <= tolerance ? knotIndex[0] + 1
            : knotIndex[0], takenKnot + 1);
    }

    private static int findKnot(BSplineBasis basis, double parameter, double tolerance)
    {
        return findKnot(basis, parameter, tolerance, -1);
    }

    /** Makes the multiplicity of a knot equal to the degree, if it is lower. */
    private static void completeMultiplicity(_NurbsSurfaceData surface, boolean inUDirection, int knotIndex)
    {
        BSplineBasis basis = surface.getBasis(inUDirection);
        int missing = basis.getDegree() - basis.getMultiplicities().getValue(knotIndex);
        if (missing > 0) {
            insertKnots(surface, inUDirection,
                RangedArrayOfDoubles.filled(1, 1, basis.getKnots().getValue(knotIndex)),
                RangedArrayOfInts.filled(1, 1, missing), Math.ulp(1.), true);
        }
    }
}
