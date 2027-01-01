package vsdk.toolkit.io.geometry.mit;

import java.util.ArrayList;

import vsdk.toolkit.common.dataStructures.RangedArray;
import vsdk.toolkit.common.dataStructures.RangedArray2D;
import vsdk.toolkit.common.dataStructures.RangedArray2DOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfInts;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.curve.nurbs.NurbsCurve;
import vsdk.toolkit.environment.geometry.surface.nurbs.NurbsSurface;
import vsdk.toolkit.io.geometry._CScanf;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
One MIT nurbs block, a curve or a surface:
<pre>
    nurbs curve &lt;degree&gt;             nurbs surface &lt;uDegree&gt; &lt;vDegree&gt;
    knots &lt;k1&gt; &lt;k2&gt; ...              uknots &lt;k1&gt; &lt;k2&gt; ...
    control &lt;x&gt; &lt;y&gt; &lt;z&gt; [&lt;weight&gt;]   vknots &lt;k1&gt; &lt;k2&gt; ...
    ...                              control &lt;x&gt; &lt;y&gt; &lt;z&gt; [&lt;weight&gt;]
    end                              ...
                                     end
</pre>
The knots do not decrease, a repeated knot is written as many times as its
multiplicity, and a long list can go on in other lines with the same name. There
are as many control points as knots less the degree and one. In a surface, all
the control points of the first index of u come first, in the order of v.
*/
public class ReaderMitNurbsBlock {
    private static final int MAXIMUM_KNOTS = 4096;
    private static final int MAXIMUM_CONTROL_POINTS = 1000000;

    private boolean open = false;
    private boolean surface = false;
    private int uDegree = 0;
    private int vDegree = 0;
    private final ArrayList<Double> uKnots = new ArrayList<Double>();
    private final ArrayList<Double> vKnots = new ArrayList<Double>();
    private final ArrayList<Vector3Dd> poles = new ArrayList<Vector3Dd>();
    private final ArrayList<Double> weights = new ArrayList<Double>();

    public ReaderMitNurbsBlock() {}

    public boolean isOpen() { return open; }

    /** Starts a block with the line `nurbs ...`; false when it is malformed. */
    public boolean begin(String line) {
        final String[] kind = {""};
        final String[] extra = {""};
        final int[] uValue = {0}, vValue = {0};
        surface = false;
        uDegree = 0;
        vDegree = 0;
        if (_CScanf.sscanf(line, "%*s %255s", (Object)kind) != 1) return false;
        if (kind[0].equals("surface")) {
            surface = true;
            if (_CScanf.sscanf(line, "%*s %*s %d %d %1s", uValue, vValue, extra) != 2) return false;
        }
        else if (!kind[0].equals("curve") ||
            _CScanf.sscanf(line, "%*s %*s %d %1s", uValue, extra) != 1) return false;
        uDegree = uValue[0];
        vDegree = vValue[0];
        final int maximumDegree = NurbsCurve.getMaximumDegree();
        if (uDegree < 1 || uDegree > maximumDegree ||
            (surface && (vDegree < 1 || vDegree > maximumDegree))) return false;
        uKnots.clear();
        vKnots.clear();
        poles.clear();
        weights.clear();
        open = true;
        return true;
    }

    /** True for the commands that a block holds, without its end. */
    public static boolean isCommand(String command) {
        return command.equals("knots") || command.equals("uknots") || command.equals("vknots") ||
            command.equals("control");
    }

    /** Reads a line of the block; false when it is malformed or belongs to the other kind of block. */
    public boolean addLine(String command, String line) {
        final String numbers = line.substring(line.indexOf(command) + command.length());
        if (command.equals("control")) return addControl(numbers);
        if (command.equals("knots")) return !surface && addKnots(numbers, uKnots);
        return surface && addKnots(numbers, command.equals("uknots") ? uKnots : vKnots);
    }

    private static boolean addKnots(String numbers, ArrayList<Double> outKnots) {
        boolean found = false;
        int cursor = 0;
        while (true) {
            final double[] value = {0};
            final int next = _CScanf.strtod(numbers, cursor, value);
            if (next == cursor) break;
            final double knot = value[0];
            if (!Double.isFinite(knot) || outKnots.size() >= MAXIMUM_KNOTS ||
                (!outKnots.isEmpty() && knot < outKnots.get(outKnots.size() - 1))) return false;
            outKnots.add(knot);
            found = true;
            cursor = next;
        }
        return found && numbers.substring(cursor).matches("[ \\t\\r\\n]*");
    }

    private boolean addControl(String numbers) {
        final double[] x = {0}, y = {0}, z = {0}, weight = {1.0};
        final String[] extra = {""};
        final int fields = _CScanf.sscanf(numbers, "%lf %lf %lf %lf %1s", x, y, z, weight, extra);
        if ((fields != 3 && fields != 4) || !Double.isFinite(x[0]) || !Double.isFinite(y[0]) ||
            !Double.isFinite(z[0]) || !Double.isFinite(weight[0]) || !(weight[0] > 0.0) ||
            poles.size() >= MAXIMUM_CONTROL_POINTS) return false;
        poles.add(new Vector3Dd(x[0], y[0], z[0]));
        weights.add(weight[0]);
        return true;
    }

    /** The different knots and their multiplicities; two knots at least. */
    private static boolean separateKnots(ArrayList<Double> sequence, ArrayList<Double> outKnots,
        ArrayList<Integer> outMultiplicities)
    {
        for (double knot : sequence) {
            final int last = outKnots.size() - 1;
            if (last >= 0 && outKnots.get(last) == knot) {
                outMultiplicities.set(last, outMultiplicities.get(last) + 1);
            }
            else {
                outKnots.add(knot);
                outMultiplicities.add(1);
            }
        }
        return outKnots.size() >= 2;
    }

    private static RangedArrayOfDoubles toRangedArrayOfDoubles(ArrayList<Double> values) {
        RangedArrayOfDoubles result = new RangedArrayOfDoubles(1, values.size());
        for (int i = 0; i < values.size(); i++) result.setValue(i + 1, values.get(i));
        return result;
    }

    private static RangedArrayOfInts toRangedArrayOfInts(ArrayList<Integer> values) {
        RangedArrayOfInts result = new RangedArrayOfInts(1, values.size());
        for (int i = 0; i < values.size(); i++) result.setValue(i + 1, values.get(i));
        return result;
    }

    /** Ends the block and builds its curve or surface; null when its numbers do not make one. */
    /// OWN (return): new geometry; the caller holds it.
    public Geometry end() {
        open = false;
        final int uCount = uKnots.size() - uDegree - 1;
        final int vCount = surface ? vKnots.size() - vDegree - 1 : 1;
        ArrayList<Double> uDistinct = new ArrayList<Double>();
        ArrayList<Double> vDistinct = new ArrayList<Double>();
        ArrayList<Integer> uMultiplicities = new ArrayList<Integer>();
        ArrayList<Integer> vMultiplicities = new ArrayList<Integer>();
        if (uCount < 2 || (surface && vCount < 2) || poles.size() != (long)uCount * vCount ||
            !separateKnots(uKnots, uDistinct, uMultiplicities) ||
            (surface && !separateKnots(vKnots, vDistinct, vMultiplicities))) return null;
        try {
            if (!surface) {
                RangedArray<Vector3Dd> curvePoles = new RangedArray<Vector3Dd>(1, uCount);
                for (int i = 0; i < uCount; i++) curvePoles.setValue(i + 1, poles.get(i));
                return new NurbsCurve(curvePoles, toRangedArrayOfDoubles(weights), toRangedArrayOfDoubles(uDistinct),
                    toRangedArrayOfInts(uMultiplicities), uDegree);
            }
            RangedArray2D<Vector3Dd> surfacePoles = new RangedArray2D<Vector3Dd>(1, uCount, 1, vCount);
            RangedArray2DOfDoubles surfaceWeights = new RangedArray2DOfDoubles(1, uCount, 1, vCount);
            for (int i = 0; i < poles.size(); i++) {
                final int row = i / vCount + 1;
                final int column = i % vCount + 1;
                surfacePoles.setValue(row, column, poles.get(i));
                surfaceWeights.setValue(row, column, weights.get(i));
            }
            return new NurbsSurface(surfacePoles, surfaceWeights, toRangedArrayOfDoubles(uDistinct),
                toRangedArrayOfDoubles(vDistinct), toRangedArrayOfInts(uMultiplicities),
                toRangedArrayOfInts(vMultiplicities), uDegree, vDegree);
        }
        catch (RuntimeException e) {
            // The multiplicities of the knots are not the ones of a B-spline
            return null;
        }
    }
}
