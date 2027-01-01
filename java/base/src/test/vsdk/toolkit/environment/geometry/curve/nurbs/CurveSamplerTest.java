package vsdk.toolkit.environment.geometry.curve.nurbs;

import java.util.List;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.common.dataStructures.RangedArray;
import vsdk.toolkit.environment.geometry.NurbsTestDirection;
import vsdk.toolkit.environment.geometry.NurbsTestReference;
import vsdk.toolkit.environment.geometry.SampleNurbsCurve;
import vsdk.toolkit.environment.geometry.curve.Curve;
import vsdk.toolkit.environment.geometry.geometricProcessing.GeometryCalligraphicExporter;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.media.calligraphic.Calligraphic3DBuffer;

import static org.assertj.core.api.Assertions.assertThat;

class CurveSamplerTest
{
    /** Half of a circle of radius 1. */
    private static NurbsCurve createHalfCircle()
    {
        double[] xs = {1, 1, 0, -1, -1};
        double[] ys = {0, 1, 1, 1, 0};
        double corner = Math.sqrt(0.5);
        RangedArray<Vector3Dd> poles = new RangedArray<>(1, 5);
        for (int i = 0; i < 5; i++) {
            poles.setValue(i + 1, new Vector3Dd(xs[i], ys[i], 0));
        }
        return new NurbsCurve(poles, NurbsTestDirection.toArray(1., corner, 1., corner, 1.),
            NurbsTestDirection.toArray(0., 1., 2.), NurbsTestDirection.toArray(3, 2, 3), 2);
    }

    @Test
    void given_aCircle_when_sampling_then_theSegmentsFollowIt()
    {
        NurbsCurve circle = createHalfCircle();
        for (double deflection : new double[] {1e-2, 1e-3, 1e-4}) {
            CurveSampler sampler = new CurveSampler(circle, 1., deflection);
            sampler.divide(0., 2., List.of());
            List<Vector3Dd> points = sampler.getPoints();
            List<Double> parameters = sampler.getParameters();
            assertThat(points).hasSizeGreaterThan(2).hasSameSizeAs(parameters);
            assertThat(parameters.get(0)).isEqualTo(0.);
            assertThat(parameters.get(points.size() - 1)).isEqualTo(2.);
            for (int i = 0; i + 1 < points.size(); i++) {
                assertThat(parameters.get(i)).isLessThan(parameters.get(i + 1));
                assertThat(1. - points.get(i).add(points.get(i + 1)).multiply(0.5).length())
                    .isLessThanOrEqualTo(1.01 * deflection);
            }
            assertThat((double)points.size()).isLessThan(3. / Math.sqrt(deflection));
        }
    }

    @Test
    void given_aLargeDistance_when_sampling_then_theAngleDivides()
    {
        CurveSampler sampler = new CurveSampler(createHalfCircle(), 0.1, 10.);
        sampler.divide(0., 2., List.of());
        List<Vector3Dd> points = sampler.getPoints();
        for (int i = 0; i + 1 < points.size(); i++) {
            assertThat(Math.acos(Math.min(1., points.get(i).dotProduct(points.get(i + 1))))).isLessThanOrEqualTo(0.11);
        }
    }

    @Test
    void given_aPolyline_when_exporting_then_itHasOnlyItsCorners()
    {
        NurbsCurve polyline = new SampleNurbsCurve(
            new NurbsTestDirection(1, new double[] {0., 1., 2., 3.}, new int[] {2, 1, 1, 2}, false), false);
        Calligraphic3DBuffer lines = polyline.exportToCalligraphic3DBuffer();
        assertThat(lines.getNumLines()).isEqualTo(3);
        Vector3Dd[] ends = lines.get3DLine(1);
        assertThat(ends[0].distance(polyline.getPole(2))).isZero();
        assertThat(ends[1].distance(polyline.getPole(3))).isZero();
    }

    @Test
    void given_allTheCurves_when_exporting_then_theyGiveAContinuousLine()
    {
        for (NurbsTestDirection direction : NurbsTestReference.getNurbsTestDirections()) {
            NurbsCurve curve = new SampleNurbsCurve(direction, true);
            Curve base = curve;
            Calligraphic3DBuffer lines = GeometryCalligraphicExporter.exportToCalligraphic3DBuffer(base);
            assertThat(lines).isNotNull();
            assertThat(lines.getNumLines()).isBetween(1, 399);
            Vector3Dd[] ends = lines.get3DLine(0);
            assertThat(ends[0].distance(curve.evaluatePoint(curve.getFirstParameter()))).isLessThan(1e-12);
            Vector3Dd end = ends[1];
            for (int i = 1; i < lines.getNumLines(); i++) {
                ends = lines.get3DLine(i);
                assertThat(ends[0].distance(end)).isZero();
                end = ends[1];
            }
            assertThat(end.distance(curve.evaluatePoint(curve.getLastParameter()))).isLessThan(1e-12);
        }
    }
}
