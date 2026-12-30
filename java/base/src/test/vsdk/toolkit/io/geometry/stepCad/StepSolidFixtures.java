package vsdk.toolkit.io.geometry.stepCad;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.curve.ParametricCurve;
import vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.PolyhedralBoundedSolidModeler;
import vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.PrismFixtures;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerConstructions;
import vsdk.toolkit.io.geometry.stepCad.reader.StepReader;
import vsdk.toolkit.io.geometry.stepCad.writer.StepWriter;

/** Solids and STEP texts shared by the tests of the writer and the reader. */
public final class StepSolidFixtures
{
    private StepSolidFixtures()
    {
    }

    /** A box of 2 x 1 x 3 with a corner at the origin. */
    public static PolyhedralBoundedSolid box()
    {
        return PrismFixtures.prism(
            new double[][] {{0, 0}, {2, 0}, {2, 1}, {0, 1}}, 3.0);
    }

    /** A square frame of 4 x 4 with a square hole of 2 x 2, 2 high. */
    public static PolyhedralBoundedSolid frame()
    {
        ParametricCurve curve = new ParametricCurve();
        addContour(curve, new double[][] {{0, 0}, {4, 0}, {4, 4}, {0, 4}});
        curve.addPoint(null, ParametricCurve.BREAK);
        addContour(curve, new double[][] {{1, 1}, {1, 3}, {3, 3}, {3, 1}});
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidModeler.createBrepFromParametricCurve(curve);
        PolyhedralBoundedSolidEulerConstructions
            .translationalSweepExtrudeFacePlanar(solid,
                solid.getPolygonsList().get(0),
                new Matrix4x4d().translation(0, 0, 2));
        return solid;
    }

    private static void addContour(ParametricCurve curve, double[][] points)
    {
        for ( double[] point : points ) {
            curve.addPoint(new Vector3Dd[] {
                new Vector3Dd(point[0], point[1], 0)}, ParametricCurve.CORNER);
        }
        curve.addPoint(new Vector3Dd[] {
            new Vector3Dd(points[0][0], points[0][1], 0)},
            ParametricCurve.CORNER);
    }

    public static String write(PolyhedralBoundedSolid solid, String name,
        StepLengthUnit unit) throws Exception
    {
        ByteArrayOutputStream out = new ByteArrayOutputStream();

        StepWriter.exportSolid(solid, out, name, unit);
        return out.toString(StandardCharsets.US_ASCII);
    }

    public static PolyhedralBoundedSolid read(String text) throws Exception
    {
        return StepReader.readSolid(new ByteArrayInputStream(
            text.getBytes(StandardCharsets.US_ASCII)));
    }

    /** The vertex positions, sorted, as "x y z" rounded to 1e-9. */
    public static List<String> positions(PolyhedralBoundedSolid solid)
    {
        List<String> positions = new ArrayList<>();
        for ( int i = 0; i < solid.getVerticesList().size(); i++ ) {
            Vector3Dd p = solid.getVerticesList().get(i).getPosition();
            positions.add(round(p.x()) + " " + round(p.y()) + " " +
                round(p.z()));
        }
        positions.sort(null);
        return positions;
    }

    private static String round(double value)
    {
        return String.valueOf(Math.round(value * 1e9) / 1e9 + 0.0);
    }

    /** How many times the text has the part. */
    public static int count(String text, String part)
    {
        int count = 0;
        for ( int at = text.indexOf(part); at >= 0;
              at = text.indexOf(part, at + 1) ) {
            count++;
        }
        return count;
    }
}
