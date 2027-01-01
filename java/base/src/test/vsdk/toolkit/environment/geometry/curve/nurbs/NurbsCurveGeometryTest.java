package vsdk.toolkit.environment.geometry.curve.nurbs;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.ObjectInputStream;
import java.io.ObjectOutputStream;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.NurbsTestDirection;
import vsdk.toolkit.environment.geometry.NurbsTestReference;
import vsdk.toolkit.environment.geometry.SampleNurbsCurve;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;

class NurbsCurveGeometryTest
{
    /** The evaluation is rounded, so a point can be out of the box by less than this value. */
    private static final double TOLERANCE = 1e-12;

    private static void assertInside(Vector3Dd point, GeometryBounds bounds)
    {
        Vector3Dd minimum = bounds.getMinimum();
        Vector3Dd maximum = bounds.getMaximum();
        assertThat(point.x()).isBetween(minimum.x() - TOLERANCE, maximum.x() + TOLERANCE);
        assertThat(point.y()).isBetween(minimum.y() - TOLERANCE, maximum.y() + TOLERANCE);
        assertThat(point.z()).isBetween(minimum.z() - TOLERANCE, maximum.z() + TOLERANCE);
    }

    private static NurbsCurve sample()
    {
        return new SampleNurbsCurve(
            new NurbsTestDirection(2, new double[] {0.0, 1.0, 3.0}, new int[] {3, 1, 3}, false), true);
    }

    @Test
    void given_curves_when_gettingTheBounds_then_theyContainTheCurve()
    {
        for (NurbsTestDirection direction : NurbsTestReference.getNurbsTestDirections()) {
            for (boolean rational : new boolean[] {false, true}) {
                NurbsCurve curve = new SampleNurbsCurve(direction, rational);
                GeometryBounds bounds = new GeometryBounds();
                curve.getBounds(bounds);
                assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Finite);
                for (int step = 0; step <= 100; step++) {
                    assertInside(curve.evaluatePoint(curve.getFirstParameter() +
                        (curve.getLastParameter() - curve.getFirstParameter()) * step / 100.0), bounds);
                }
            }
        }
    }

    @Test
    void given_aCurve_when_gettingTheBounds_then_theyAreTheOnesOfThePoles()
    {
        NurbsCurve curve = sample();
        curve.setPole(1, new Vector3Dd(-10.0, 20.0, -30.0));
        double[] minMax = curve.getMinMax();
        assertThat(minMax[0]).isEqualTo(-10.0);
        assertThat(minMax[4]).isEqualTo(20.0);
        assertThat(minMax[2]).isEqualTo(-30.0);

        GeometryBounds bounds = new GeometryBounds();
        curve.getBounds(bounds);
        assertThat(bounds.getMinimum().y()).isEqualTo(minMax[1]);
        assertThat(bounds.getMaximum().x()).isEqualTo(minMax[3]);
        assertThat(bounds.getMaximum().z()).isEqualTo(minMax[5]);

        curve.setPole(1, new Vector3Dd(Double.POSITIVE_INFINITY, 0.0, 0.0));
        curve.getBounds(bounds);
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Indeterminate);
    }

    @Test
    void given_aCopyOfTheGeometry_when_changingTheCurve_then_theCopyIsTheSame()
    {
        NurbsCurve curve = sample();
        Vector3Dd point = curve.evaluatePoint(0.5);
        Geometry copy = curve.copyGeometry();
        curve.setPole(1, new Vector3Dd(100.0, 100.0, 100.0));

        assertThat(copy).isInstanceOf(NurbsCurve.class).isInstanceOf(BoundedCurve.class);
        assertThat(((NurbsCurve)copy).evaluatePoint(0.5)).isEqualTo(point);
    }

    @Test
    void given_aCurve_when_serialized_then_theRestoredOneIsEqual() throws IOException, ClassNotFoundException
    {
        NurbsCurve curve = sample();
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        try (ObjectOutputStream out = new ObjectOutputStream(bytes)) {
            out.writeObject(curve);
        }
        NurbsCurve restored;
        try (ObjectInputStream in = new ObjectInputStream(new ByteArrayInputStream(bytes.toByteArray()))) {
            restored = (NurbsCurve)in.readObject();
        }
        assertThat(restored.evaluatePoint(0.5)).isEqualTo(curve.evaluatePoint(0.5));
    }

    @Test
    void given_aCurve_when_aRayIsCast_then_thereIsNoHit()
    {
        Ray ray = new Ray(new Vector3Dd(0.0, 0.0, 10.0), new Vector3Dd(0.0, 0.0, -1.0));
        assertThat(sample().doIntersectionFirstHit(ray, new RayHit())).isFalse();
    }
}
