package vsdk.toolkit.environment.geometry.surface.nurbs;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.ObjectInputStream;
import java.io.ObjectOutputStream;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.NurbsTestDirection;
import vsdk.toolkit.environment.geometry.NurbsTestReference;
import vsdk.toolkit.environment.geometry.SampleNurbsSurface;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;

class NurbsSurfaceGeometryTest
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

    private static NurbsSurface sample()
    {
        return new SampleNurbsSurface(
            new NurbsTestDirection(2, new double[] {0.0, 1.0, 3.0}, new int[] {3, 1, 3}, false),
            new NurbsTestDirection(1, new double[] {0.0, 1.0}, new int[] {2, 2}, false), true, true);
    }

    @Test
    void given_surfaces_when_gettingTheBounds_then_theyContainTheSurface()
    {
        for (NurbsTestDirection uDirection : NurbsTestReference.getNurbsTestDirections()) {
            for (NurbsTestDirection vDirection : NurbsTestReference.getNurbsTestDirections()) {
                NurbsSurface surface = new SampleNurbsSurface(uDirection, vDirection, true, true);
                GeometryBounds bounds = new GeometryBounds();
                surface.getBounds(bounds);
                assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Finite);
                double[] uFirst = new double[1];
                double[] uLast = new double[1];
                double[] vFirst = new double[1];
                double[] vLast = new double[1];
                surface.computeBounds(uFirst, uLast, vFirst, vLast);
                for (int uStep = 0; uStep <= 20; uStep++) {
                    for (int vStep = 0; vStep <= 20; vStep++) {
                        assertInside(surface.evaluatePoint(uFirst[0] + (uLast[0] - uFirst[0]) * uStep / 20.0,
                            vFirst[0] + (vLast[0] - vFirst[0]) * vStep / 20.0), bounds);
                    }
                }
            }
        }
    }

    @Test
    void given_aSurface_when_gettingTheBounds_then_theyAreTheOnesOfThePoles()
    {
        NurbsSurface surface = sample();
        surface.setPole(1, 1, new Vector3Dd(-10.0, 20.0, -30.0));
        double[] minMax = surface.getMinMax();
        assertThat(minMax[0]).isEqualTo(-10.0);
        assertThat(minMax[4]).isEqualTo(20.0);
        assertThat(minMax[2]).isEqualTo(-30.0);

        GeometryBounds bounds = new GeometryBounds();
        surface.getBounds(bounds);
        assertThat(bounds.getMinimum().y()).isEqualTo(minMax[1]);
        assertThat(bounds.getMaximum().x()).isEqualTo(minMax[3]);
        assertThat(bounds.getMaximum().z()).isEqualTo(minMax[5]);

        surface.setPole(1, 1, new Vector3Dd(Double.POSITIVE_INFINITY, 0.0, 0.0));
        surface.getBounds(bounds);
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Indeterminate);
    }

    @Test
    void given_aCopyOfTheGeometry_when_changingTheSurface_then_theCopyIsTheSame()
    {
        NurbsSurface surface = sample();
        Vector3Dd point = surface.evaluatePoint(0.5, 0.5);
        Geometry copy = surface.copyGeometry();
        surface.setPole(1, 1, new Vector3Dd(100.0, 100.0, 100.0));

        assertThat(copy).isInstanceOf(NurbsSurface.class).isInstanceOf(BoundedSurface.class);
        assertThat(((NurbsSurface)copy).evaluatePoint(0.5, 0.5)).isEqualTo(point);
    }

    @Test
    void given_aSurface_when_serialized_then_theRestoredOneIsEqual() throws IOException, ClassNotFoundException
    {
        NurbsSurface surface = sample();
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        try (ObjectOutputStream out = new ObjectOutputStream(bytes)) {
            out.writeObject(surface);
        }
        NurbsSurface restored;
        try (ObjectInputStream in = new ObjectInputStream(new ByteArrayInputStream(bytes.toByteArray()))) {
            restored = (NurbsSurface)in.readObject();
        }
        assertThat(restored.evaluatePoint(0.5, 0.5)).isEqualTo(surface.evaluatePoint(0.5, 0.5));
    }

    @Test
    void given_aSurface_when_aRayIsCast_then_thereIsNoHit()
    {
        Ray ray = new Ray(new Vector3Dd(0.0, 0.0, 10.0), new Vector3Dd(0.0, 0.0, -1.0));
        assertThat(sample().doIntersectionFirstHit(ray, new RayHit())).isFalse();
    }
}
