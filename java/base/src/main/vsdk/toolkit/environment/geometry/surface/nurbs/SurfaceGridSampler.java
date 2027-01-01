package vsdk.toolkit.environment.geometry.surface.nurbs;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
 * Chooses the lines of constant u and v of a grid that approximates a rectangle
 * of the parametric plane of a surface, and gives the normals at its points. It
 * only evaluates the surface: it knows nothing about borders or solids.
 *
 * The lines are close enough for the normal to turn less than an angle, and the
 * surface to be closer than a distance to the chords, between two of them. This
 * is checked on some lines of the other direction, not in the whole cell:
 * `refineCells` checks the cells.
 */
public class SurfaceGridSampler
{
    /** Longest side of a cell of the grid, compared with the shortest one. */
    private static final double LONGEST_CELL = 4.0;
    private static final int MAXIMUM_BISECTIONS = 6;
    /** Times that the cells are checked again after adding lines. */
    private static final int MAXIMUM_REFINEMENTS = 4;
    private static final int MAXIMUM_PARTS = 64;
    /** Lines of the surface that are examined to divide the other direction. */
    private static final int EXAMINED_LINES = 7;

    /// BORROW: see the constructor.
    private final DifferentiableSurface surfaceRef;
    private final double angularDeflection;
    private final double linearDeflection;
    private double uFirst = 0.0;
    private double uLast = 0.0;
    private double vFirst = 0.0;
    private double vLast = 0.0;
    private double uLength = 0.0;
    private double vLength = 0.0;
    private double uScale = 0.0;
    private double vScale = 0.0;
    private ArrayList<Double> uLines = new ArrayList<>();
    private ArrayList<Double> vLines = new ArrayList<>();

    /**
     * @param surfaceRef surface to approximate
     * @param angularDeflection largest angle, in radians, that the normal turns between two lines
     * @param linearDeflection largest distance to the chords, in the units of the surface
     */
    /// BORROW: `surfaceRef`: kept in attribute `surfaceRef`; it must not change while this object is used.
    public SurfaceGridSampler(DifferentiableSurface surfaceRef, double angularDeflection, double linearDeflection)
    {
        this.surfaceRef = surfaceRef;
        this.angularDeflection = angularDeflection;
        this.linearDeflection = linearDeflection;
    }

    /** Sets the rectangle to approximate, without lines in its interior. */
    public void setRange(double uFirst, double uLast, double vFirst, double vLast)
    {
        this.uFirst = uFirst;
        this.uLast = uLast;
        this.vFirst = vFirst;
        this.vLast = vLast;
        uLines = new ArrayList<>(List.of(uFirst, uLast));
        vLines = new ArrayList<>(List.of(vFirst, vLast));
        uLength = averageLength(true, uFirst, uLast, vFirst, vLast);
        vLength = averageLength(false, vFirst, vLast, uFirst, uLast);
        uScale = uLength / (uLast - uFirst);
        vScale = vLength / (vLast - vFirst);
    }

    /**
     * Chooses the lines of the current range.
     * @param uBreaks increasing parameters where the surface may have a corner in the direction of u: there is a line
     * in each one inside of the range
     * @param vBreaks the same for v
     */
    public void divide(List<Double> uBreaks, List<Double> vBreaks)
    {
        uLines = divideDirection(true, uFirst, uLast, vFirst, vLast, uBreaks);
        vLines = divideDirection(false, vFirst, vLast, uFirst, uLast, vBreaks);
        if (uLines.size() <= 2 && vLines.size() <= 2) {
            return;
        }
        double uCell = uLength / (uLines.size() - 1);
        double vCell = vLength / (vLines.size() - 1);
        if (uCell > LONGEST_CELL * vCell && vCell > 0.0) {
            uLines = refineEvenly(uLines,
                Math.min(MAXIMUM_PARTS, (int)Math.ceil(uCell / (LONGEST_CELL * vCell))));
        }
        else if (vCell > LONGEST_CELL * uCell && uCell > 0.0) {
            vLines = refineEvenly(vLines,
                Math.min(MAXIMUM_PARTS, (int)Math.ceil(vCell / (LONGEST_CELL * uCell))));
        }
        uScale = (uLines.size() - 1) / (uLast - uFirst);
        vScale = (vLines.size() - 1) / (vLast - vFirst);
    }

    /**
     * Adds lines where the center of a cell, or the one of any of the triangles
     * made with its diagonal from (u, v) to the next u and v, is farther than
     * the linear deflection from the surface.
     */
    public void refineCells()
    {
        for (int refinement = 0; refinement < MAXIMUM_REFINEMENTS; refinement++) {
            boolean[] uMarks = new boolean[uLines.size() - 1];
            boolean[] vMarks = new boolean[vLines.size() - 1];
            boolean close = true;
            for (int i = 0; i < uMarks.length; i++) {
                for (int j = 0; j < vMarks.length; j++) {
                    boolean[] alongU = {true};
                    if (!isCellClose(uLines.get(i), uLines.get(i + 1), vLines.get(j), vLines.get(j + 1), alongU)) {
                        close = false;
                        if (alongU[0]) {
                            uMarks[i] = true;
                        }
                        else {
                            vMarks[j] = true;
                        }
                    }
                }
            }
            if (close) {
                return;
            }
            uLines = halve(uLines, uMarks);
            vLines = halve(vLines, vMarks);
        }
    }

    /** Parameters of the lines of constant u, with the ends of the range. */
    public List<Double> getULines()
    {
        return Collections.unmodifiableList(uLines);
    }

    /** Parameters of the lines of constant v, with the ends of the range. */
    public List<Double> getVLines()
    {
        return Collections.unmodifiableList(vLines);
    }

    /**
     * Factor of u that, with the one of v, makes squares of side 1 of the cells; without interior lines, the average
     * length of the surface.
     */
    public double getUScale()
    {
        return uScale;
    }

    /** See getUScale. */
    public double getVScale()
    {
        return vScale;
    }

    /**
     * @return the unit normal of the surface, or the one of a point very close
     * to it, towards the center of the range, where the surface has none (the
     * pole of a sphere, the apex of a cone)
     */
    public Vector3Dd evaluateNormal(double u, double v)
    {
        double step = 1.0e-3;
        double closerU = u + step * ((uFirst + uLast) / 2.0 - u);
        double closerV = v + step * ((vFirst + vLast) / 2.0 - v);
        Vector3Dd normal = computeNormal(u, v);
        if (normal == null) {
            normal = computeNormal(u, closerV);
        }
        if (normal == null) {
            normal = computeNormal(closerU, v);
        }
        if (normal == null) {
            normal = computeNormal(closerU, closerV);
        }
        return normal != null ? normal : new Vector3Dd(0, 0, 1);
    }

    /**
     * With computeFirstDerivatives, the only two evaluations of the surface. A derived class can replace them when it
     * has the same surface moved to another place, or a faster way.
     */
    protected Vector3Dd evaluatePoint(double u, double v)
    {
        return surfaceRef.evaluatePoint(u, v);
    }

    /**
     * See evaluatePoint.
     * @return the derivative in u and the one in v
     */
    protected Vector3Dd[] computeFirstDerivatives(double u, double v)
    {
        DifferentiableSurface.ValuesUpToFirstDerivative values = surfaceRef.computeUpToFirstDerivative(u, v);
        return new Vector3Dd[] {values.getFirstDerivativeU(), values.getFirstDerivativeV()};
    }

    /**
     * @param outAlongU its only element receives the direction to divide when the result is false: the one whose middle
     * line is farther from its chord, or the longest one if the cell is only twisted
     */
    private boolean isCellClose(double uStart, double uEnd, double vStart, double vEnd, boolean[] outAlongU)
    {
        Vector3Dd origin = evaluatePoint(uStart, vStart);
        Vector3Dd uCorner = evaluatePoint(uEnd, vStart);
        Vector3Dd vCorner = evaluatePoint(uStart, vEnd);
        Vector3Dd opposite = evaluatePoint(uEnd, vEnd);
        double uMiddle = (uStart + uEnd) / 2.0;
        double vMiddle = (vStart + vEnd) / 2.0;
        Vector3Dd center = evaluatePoint(uMiddle, vMiddle);

        boolean close = deflectionOfChord(origin, opposite, center) <= linearDeflection;
        Vector3Dd[] corners = {uCorner, vCorner};
        for (int i = 0; i < 2 && close; i++) {
            // The center of the triangle with the origin, the opposite corner and this one
            double uCenter = i == 0 ? (uStart + 2.0 * uEnd) / 3.0 : (2.0 * uStart + uEnd) / 3.0;
            double vCenter = i == 0 ? (2.0 * vStart + vEnd) / 3.0 : (vStart + 2.0 * vEnd) / 3.0;
            Vector3Dd normal = corners[i].subtract(origin).crossProduct(opposite.subtract(origin));
            double length = normal.length();
            // Without area, its points are the ones of the chords
            if (length > 0.0) {
                Vector3Dd toPoint = evaluatePoint(uCenter, vCenter).subtract(origin);
                close = Math.abs(toPoint.dotProduct(normal)) / length <= linearDeflection;
            }
        }
        if (close) {
            return true;
        }
        double uDeflection = deflectionOfChord(evaluatePoint(uStart, vMiddle), evaluatePoint(uEnd, vMiddle), center);
        double vDeflection = deflectionOfChord(evaluatePoint(uMiddle, vStart), evaluatePoint(uMiddle, vEnd), center);
        if (Math.max(uDeflection, vDeflection) > linearDeflection / 4.0) {
            outAlongU[0] = uDeflection >= vDeflection;
        }
        else {
            outAlongU[0] = origin.distance(uCorner) + vCorner.distance(opposite) >=
                origin.distance(vCorner) + uCorner.distance(opposite);
        }
        return false;
    }

    private static double deflectionOfChord(Vector3Dd start, Vector3Dd end, Vector3Dd point)
    {
        Vector3Dd chord = end.subtract(start);
        Vector3Dd toPoint = point.subtract(start);
        double length = chord.length();
        return length > 0.0 ? chord.crossProduct(toPoint).length() / length : toPoint.length();
    }

    /** Returns the parameters, with a new one in the middle of each marked interval. */
    private static ArrayList<Double> halve(List<Double> parameters, boolean[] marks)
    {
        ArrayList<Double> result = new ArrayList<>();
        for (int i = 0; i < parameters.size(); i++) {
            result.add(parameters.get(i));
            if (i < marks.length && marks[i]) {
                result.add((parameters.get(i) + parameters.get(i + 1)) / 2.0);
            }
        }
        return result;
    }

    /** Returns the unit normal, or null where the derivatives are null or parallel. */
    private Vector3Dd computeNormal(double u, double v)
    {
        Vector3Dd[] derivatives = computeFirstDerivatives(u, v);
        Vector3Dd normal = derivatives[0].crossProduct(derivatives[1]);
        double length = normal.length();
        if (length <= 1.0e-9 * (derivatives[0].lengthSquared() + derivatives[1].lengthSquared()) || length <= 0.0) {
            return null;
        }
        return new Vector3Dd(normal.x() / length, normal.y() / length, normal.z() / length);
    }

    /**
     * Returns true if a stretch of a line of the surface is well replaced by a
     * segment: its normal turns less than the angular deflection, and its points
     * are closer to it than the linear one.
     */
    private boolean isNearlyFlat(boolean alongU, double first, double last, double other)
    {
        Vector3Dd[] points = new Vector3Dd[5];
        Vector3Dd firstNormal = null;
        double limit = Math.cos(angularDeflection * 1.001);
        for (int i = 0; i < 5; i++) {
            double parameter = first + (last - first) * i / 4.0;
            double u = alongU ? parameter : other;
            double v = alongU ? other : parameter;
            points[i] = evaluatePoint(u, v);
            Vector3Dd normal = computeNormal(u, v);
            if (normal == null) {
                continue;
            }
            if (firstNormal == null) {
                firstNormal = normal;
            }
            else if (firstNormal.dotProduct(normal) < limit) {
                return false;
            }
        }
        for (int i = 1; i < 4; i++) {
            if (deflectionOfChord(points[0], points[4], points[i]) > linearDeflection) {
                return false;
            }
        }
        return true;
    }

    /** Returns true if all the equal parts of a stretch are nearly flat, on all the examined lines. */
    private boolean areNearlyFlat(boolean alongU, double first, double last, int parts, double otherFirst,
        double otherLast)
    {
        for (int part = 0; part < parts; part++) {
            double start = first + (last - first) * part / parts;
            double end = first + (last - first) * (part + 1) / parts;
            for (int line = 0; line < EXAMINED_LINES; line++) {
                double other = otherFirst + (otherLast - otherFirst) * (line + 0.5) / EXAMINED_LINES;
                if (!isNearlyFlat(alongU, start, end, other)) {
                    return false;
                }
            }
        }
        return true;
    }

    private ArrayList<Double> divideDirection(boolean alongU, double first, double last, double otherFirst,
        double otherLast, List<Double> breaks)
    {
        ArrayList<Double> stretches = new ArrayList<>();
        stretches.add(first);
        double margin = 1.0e-6 * (last - first);
        for (double breakParameter : breaks) {
            if (breakParameter > stretches.get(stretches.size() - 1) + margin && breakParameter < last - margin) {
                stretches.add(breakParameter);
            }
        }
        stretches.add(last);

        ArrayList<Double> result = new ArrayList<>();
        result.add(first);
        for (int i = 0; i + 1 < stretches.size(); i++) {
            // The same number of parts in all the stretch: twice the previous one until all of them are flat
            double start = stretches.get(i);
            double end = stretches.get(i + 1);
            // Where a stretch ends at a corner, the normal is the one of this side
            double inside = 1.0e-9 * (end - start);
            double examinedStart = i > 0 ? start + inside : start;
            double examinedEnd = i + 2 < stretches.size() ? end - inside : end;
            int parts = 1;
            for (int bisection = 0; bisection < MAXIMUM_BISECTIONS; bisection++) {
                if (areNearlyFlat(alongU, examinedStart, examinedEnd, parts, otherFirst, otherLast)) {
                    break;
                }
                parts *= 2;
            }
            addParts(result, start, end, parts);
        }
        return result;
    }

    private double averageLength(boolean alongU, double first, double last, double otherFirst, double otherLast)
    {
        double sum = 0.0;
        for (int line = 0; line < 3; line++) {
            double other = otherFirst + (otherLast - otherFirst) * (line + 0.5) / 3.0;
            Vector3Dd previous = null;
            for (int i = 0; i <= 8; i++) {
                double parameter = first + (last - first) * i / 8.0;
                Vector3Dd point = alongU ? evaluatePoint(parameter, other) : evaluatePoint(other, parameter);
                if (previous != null) {
                    sum += point.distance(previous) / 3.0;
                }
                previous = point;
            }
        }
        return sum;
    }

    private static ArrayList<Double> refineEvenly(List<Double> parameters, int parts)
    {
        ArrayList<Double> result = new ArrayList<>();
        result.add(parameters.get(0));
        for (int i = 0; i + 1 < parameters.size(); i++) {
            addParts(result, parameters.get(i), parameters.get(i + 1), parts);
        }
        return result;
    }

    /** Adds the ends of the equal parts of an interval. */
    private static void addParts(ArrayList<Double> outParameters, double start, double end, int parts)
    {
        for (int part = 1; part <= parts; part++) {
            outParameters.add(start + (end - start) * part / parts);
        }
    }
}
