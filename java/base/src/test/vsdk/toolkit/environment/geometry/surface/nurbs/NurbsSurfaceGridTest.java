package vsdk.toolkit.environment.geometry.surface.nurbs;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.common.dataStructures.RangedArray2D;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.NurbsRevolutionSamples;
import vsdk.toolkit.environment.geometry.NurbsTestDirection;
import vsdk.toolkit.environment.geometry.geometricProcessing.GeometryCalligraphicExporter;
import vsdk.toolkit.environment.geometry.surface.Surface;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.media.calligraphic.Calligraphic2DBuffer;
import vsdk.toolkit.media.calligraphic.Calligraphic3DBuffer;
import vsdk.toolkit.render.GeometryTessellator;
import vsdk.toolkit.render.TriangleArrayBuilder;
import vsdk.toolkit.render.hiddenLine.HiddenLineRenderer;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.within;

class NurbsSurfaceGridTest
{
    private static double diagonalOf(NurbsSurface surface)
    {
        double[] box = surface.getMinMax();
        return new Vector3Dd(box[3] - box[0], box[4] - box[1], box[5] - box[2]).length();
    }

    /**
     * Distance from a point to the surface, or a little more: the closest one that the method of Gauss-Newton
     * finds.
     */
    private static double distanceTo(NurbsSurface surface, Vector3Dd point, double uStart, double vStart)
    {
        double[] uFirst = new double[1];
        double[] uLast = new double[1];
        double[] vFirst = new double[1];
        double[] vLast = new double[1];
        surface.computeBounds(uFirst, uLast, vFirst, vLast);
        double u = uStart;
        double v = vStart;
        double best = surface.evaluatePoint(u, v).distance(point);
        for (int step = 0; step < 6; step++) {
            DifferentiableSurface.ValuesUpToFirstDerivative values = surface.evaluateUpToFirstDerivative(u, v);
            Vector3Dd alongU = values.getFirstDerivativeU();
            Vector3Dd alongV = values.getFirstDerivativeV();
            Vector3Dd toPoint = point.subtract(values.getPoint());
            double uu = alongU.dotProduct(alongU);
            double uv = alongU.dotProduct(alongV);
            double vv = alongV.dotProduct(alongV);
            double determinant = uu * vv - uv * uv;
            best = Math.min(best, toPoint.length());
            if (!(determinant > 1e-12 * uu * vv)) {
                break;
            }
            double uRight = alongU.dotProduct(toPoint);
            double vRight = alongV.dotProduct(toPoint);
            u = Math.min(uLast[0], Math.max(uFirst[0], u + (uRight * vv - vRight * uv) / determinant));
            v = Math.min(vLast[0], Math.max(vFirst[0], v + (vRight * uu - uRight * uv) / determinant));
        }
        return best;
    }

    /** Largest distance to the surface from points of the triangles of a grid. */
    private static double deflectionOf(NurbsSurface surface, NurbsSurfaceGrid grid)
    {
        double[][] barycentric = {{1 / 3., 1 / 3., 1 / 3.}, {.5, .5, 0}, {.5, 0, .5}, {0, .5, .5}};
        double worst = 0.;
        for (int i = 0; i + 1 < grid.getUCount(); i++) {
            for (int j = 0; j + 1 < grid.getVCount(); j++) {
                for (int half = 0; half < 2; half++) {
                    int iThird = half == 0 ? i + 1 : i;
                    int jThird = half == 0 ? j : j + 1;
                    Vector3Dd a = grid.getPoint(i, j);
                    Vector3Dd b = grid.getPoint(i + 1, j + 1);
                    Vector3Dd c = grid.getPoint(iThird, jThird);
                    for (double[] k : barycentric) {
                        Vector3Dd point = a.multiply(k[0]).add(b.multiply(k[1])).add(c.multiply(k[2]));
                        double u = k[0] * grid.getUParameter(i) + k[1] * grid.getUParameter(i + 1) +
                            k[2] * grid.getUParameter(iThird);
                        double v = k[0] * grid.getVParameter(j) + k[1] * grid.getVParameter(j + 1) +
                            k[2] * grid.getVParameter(jThird);
                        worst = Math.max(worst, distanceTo(surface, point, u, v));
                    }
                }
            }
        }
        return worst;
    }

    private static void assertStrictlyValid(PolyhedralBoundedSolid solid)
    {
        StringBuilder message = new StringBuilder();
        assertThat(PolyhedralBoundedSolidValidationEngine.validateStrict(solid, message)).as("%s", message).isTrue();
    }

    /** V - E + F = 2 - 2 * genus. */
    private static int eulerCharacteristicOf(PolyhedralBoundedSolid solid)
    {
        return solid.getVerticesList().size() - solid.getEdgesList().size() + solid.getPolygonsList().size();
    }

    @Test
    void given_surfaces_when_makingTheGrid_then_theTrianglesAreAsCloseAsAsked()
    {
        for (NurbsSurface surface : List.of(NurbsRevolutionSamples.createSphere(2.),
            NurbsRevolutionSamples.createTorus(3., 1.), NurbsRevolutionSamples.createOpenCylinder(1., 4.),
            NurbsRevolutionSamples.createWaves())) {
            NurbsSurfaceGrid grid = new NurbsSurfaceGrid(surface);
            double limit = NurbsSurfaceGrid.RELATIVE_DEFLECTION * diagonalOf(surface);
            assertThat(deflectionOf(surface, grid)).as("%d x %d", grid.getUCount(), grid.getVCount())
                .isLessThanOrEqualTo(1.05 * limit);
            assertThat(grid.getUCount() * grid.getVCount()).isLessThan(6000);
        }
    }

    /** Lines of the grid, vertices and faces of the solid and number of lines: the same ones as in the cpp port. */
    @Test
    void given_surfaces_when_exporting_then_theSizesAreTheOnesOfTheCppPort()
    {
        assertSizes(NurbsRevolutionSamples.createSphere(1.), 65, 33, 1986, 3968, 4192);
        assertSizes(NurbsRevolutionSamples.createTorus(3., 1.), 65, 65, 4096, 8192, 8320);
        assertSizes(NurbsRevolutionSamples.createOpenCylinder(1., 4.), 65, 12, 1408, 2816, 1483);
        assertSizes(NurbsRevolutionSamples.createWaves(), 65, 65, 8196, 16384, 8320);
    }

    private static void assertSizes(NurbsSurface surface, int... expected)
    {
        NurbsSurfaceGrid grid = new NurbsSurfaceGrid(surface);
        PolyhedralBoundedSolid solid = surface.exportToPolyhedralBoundedSolid();
        assertThat(new int[] {grid.getUCount(), grid.getVCount(), solid.getVerticesList().size(),
            solid.getPolygonsList().size(),
            GeometryCalligraphicExporter.exportToCalligraphic3DBuffer(surface).getNumLines()}).isEqualTo(expected);
    }

    @Test
    void given_aSphere_when_makingTheGrid_then_theNormalsAreTheOnesOfTheSphere()
    {
        NurbsSurfaceGrid grid = new NurbsSurfaceGrid(NurbsRevolutionSamples.createSphere(2.));
        for (int i = 0; i < grid.getUCount(); i++) {
            for (int j = 0; j < grid.getVCount(); j++) {
                assertThat(Math.abs(grid.getNormal(i, j).dotProduct(grid.getPoint(i, j)) / 2.)).isGreaterThan(0.99999);
            }
        }
    }

    @Test
    void given_aFlatCorner_when_makingTheGrid_then_itNeedsNoMoreLines()
    {
        // Degree 1, so it has a corner in each knot and planes between them
        RangedArray2D<Vector3Dd> poles = new RangedArray2D<>(1, 3, 1, 2);
        for (int j = 1; j <= 2; j++) {
            poles.setValue(1, j, new Vector3Dd(0, j, 0));
            poles.setValue(2, j, new Vector3Dd(1, j, 1));
            poles.setValue(3, j, new Vector3Dd(2, j, 0));
        }
        NurbsSurface roof = new NurbsSurface(poles, NurbsTestDirection.toArray(0., 0.3, 1.),
            NurbsTestDirection.toArray(0., 1.), NurbsTestDirection.toArray(2, 1, 2), NurbsTestDirection.toArray(2, 2),
            1, 1);
        NurbsSurfaceGrid grid = new NurbsSurfaceGrid(roof);
        assertThat(grid.getUCount()).isEqualTo(3);
        assertThat(grid.getVCount()).isEqualTo(2);
        assertThat(grid.getUParameter(1)).isEqualTo(0.3);
    }

    @Test
    void given_deflectionsThatAreNotPositive_when_makingTheGrid_then_itFails()
    {
        NurbsSurface waves = NurbsRevolutionSamples.createWaves();
        assertThatThrownBy(() -> new NurbsSurfaceGrid(waves, 0., 0.1)).isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> new NurbsSurfaceGrid(waves, 0.1, Double.NaN))
            .isInstanceOf(IllegalArgumentException.class);
    }

    @Test
    void given_aSphereAndATorus_when_exporting_then_theyAreSolids()
    {
        PolyhedralBoundedSolid ball = NurbsRevolutionSamples.createSphere(1.).exportToPolyhedralBoundedSolid();
        assertThat(ball).isNotNull();
        assertStrictlyValid(ball);
        assertThat(eulerCharacteristicOf(ball)).isEqualTo(2);

        PolyhedralBoundedSolid ring = NurbsRevolutionSamples.createTorus(3., 1.).exportToPolyhedralBoundedSolid();
        assertThat(ring).isNotNull();
        assertStrictlyValid(ring);
        assertThat(eulerCharacteristicOf(ring)).isEqualTo(0);
    }

    @Test
    void given_anyDirectionOfTheParameters_when_exporting_then_theFacesOfASolidLookOut()
    {
        for (boolean reversed : new boolean[] {false, true}) {
            NurbsSurface sphere = NurbsRevolutionSamples.createSphere(1.);
            if (reversed) {
                sphere.reverseU();
            }
            PolyhedralBoundedSolid ball = sphere.exportToPolyhedralBoundedSolid();
            assertThat(ball).isNotNull();
            Camera camera = new Camera();
            camera.setPosition(new Vector3Dd(5., 0., 0.));
            camera.setFocusedPositionDirect(new Vector3Dd(0., 0., 0.));
            camera.updateVectors();
            int visible = 0;
            for (int f = 0; f < ball.getPolygonsList().size(); f++) {
                visible += HiddenLineRenderer.isFaceVisibleFromCamera(ball.getPolygonsList().get(f), camera) > 0 ?
                    1 : 0;
            }
            // From a distance of 5 radius, 40% of a sphere is visible
            assertThat((double)visible / ball.getPolygonsList().size()).as("%s", reversed).isCloseTo(0.4, within(0.1));
        }
    }

    @Test
    void given_anOpenSurface_when_exporting_then_itIsALaminaOfTwoSheets()
    {
        NurbsSurfaceGrid grid = new NurbsSurfaceGrid(NurbsRevolutionSamples.createWaves());
        PolyhedralBoundedSolid lamina = grid.createPolyhedralBoundedSolid();
        assertThat(lamina).isNotNull();
        assertThat(lamina.getPolygonsList().size()).isEqualTo(
            2 * 2 * (grid.getUCount() - 1) * (grid.getVCount() - 1));

        PolyhedralBoundedSolid tube = NurbsRevolutionSamples.createOpenCylinder(1., 4.)
            .exportToPolyhedralBoundedSolid();
        assertThat(tube).isNotNull();
        assertThat(eulerCharacteristicOf(tube)).isEqualTo(0);
    }

    @Test
    void given_aSolidAndALamina_when_removingHiddenLines_then_appelDrawsThem()
    {
        for (boolean closed : new boolean[] {true, false}) {
            NurbsSurface surface = closed ? NurbsRevolutionSamples.createSphere(1.) :
                NurbsRevolutionSamples.createWaves();
            SimpleBody body = new SimpleBody();
            body.setGeometry(surface.exportToPolyhedralBoundedSolid(0.5, 0.02));
            assertThat(body.getGeometry()).isNotNull();
            List<SimpleBody> bodies = new ArrayList<>();
            bodies.add(body);
            Camera camera = new Camera();
            camera.setPosition(closed ? new Vector3Dd(4., 3., 2.) : new Vector3Dd(3., -2., 2.));
            camera.setFocusedPositionDirect(closed ? new Vector3Dd(0., 0., 0.) : new Vector3Dd(.5, .5, 0.));
            camera.updateVectors();
            camera.updateViewportResize(640, 480);
            Calligraphic2DBuffer contours = new Calligraphic2DBuffer();
            Calligraphic2DBuffer visible = new Calligraphic2DBuffer();
            Calligraphic2DBuffer hidden = new Calligraphic2DBuffer();
            HiddenLineRenderer.executeAppelAlgorithm(bodies, camera, contours, visible, hidden);
            assertThat(contours.getNumLines()).as("%s", closed).isPositive();
            assertThat(visible.getNumLines()).as("%s", closed).isPositive();
            if (closed) {
                assertThat(hidden.getNumLines()).isGreaterThan(visible.getNumLines() / 2);
            }
        }
    }

    @Test
    void given_aSurface_when_exportingToLines_then_theyAreTheOnesOfTheGrid()
    {
        NurbsSurface waves = NurbsRevolutionSamples.createWaves();
        NurbsSurfaceGrid grid = new NurbsSurfaceGrid(waves);
        Calligraphic3DBuffer lines = GeometryCalligraphicExporter.exportToCalligraphic3DBuffer(waves);
        assertThat(lines).isNotNull();
        int u = grid.getUCount();
        int v = grid.getVCount();
        assertThat(lines.getNumLines()).isEqualTo((u - 1) * v + u * (v - 1));
    }

    @Test
    void given_aSurface_when_itChanges_then_theMeshKeyChanges()
    {
        NurbsSurface waves = NurbsRevolutionSamples.createWaves();
        String key = GeometryTessellator.meshKey(waves);
        assertThat(key).isNotEmpty().isEqualTo(GeometryTessellator.meshKey(waves));
        waves.setPole(3, 3, new Vector3Dd(0.3, 0.3, 0.7));
        assertThat(GeometryTessellator.meshKey(waves)).isNotEqualTo(key);

        NurbsSurfaceGrid grid = new NurbsSurfaceGrid(waves);
        TriangleArrayBuilder.TriangleArrays arrays = GeometryTessellator.tessellate(waves, true);
        assertThat(arrays).isNotNull();
        assertThat(arrays.getFrontVertexCount()).isEqualTo(6 * (grid.getUCount() - 1) * (grid.getVCount() - 1));
        assertThat(arrays.getVertexCount()).isEqualTo(2 * arrays.getFrontVertexCount());
        assertThat(waves).isInstanceOf(Surface.class);
    }
}
