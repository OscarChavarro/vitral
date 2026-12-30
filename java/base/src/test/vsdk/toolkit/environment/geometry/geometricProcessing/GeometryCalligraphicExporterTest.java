package vsdk.toolkit.environment.geometry.geometricProcessing;

import java.util.HashSet;
import java.util.Set;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.curve.ParametricCurve;
import vsdk.toolkit.environment.geometry.element.Vertex;
import vsdk.toolkit.environment.geometry.surface.BezierPatchSubdivision;
import vsdk.toolkit.environment.geometry.surface.FunctionalExplicitSurface;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.geometry.surface.Md2Mesh;
import vsdk.toolkit.environment.geometry.surface.ParametricBiCubicPatch;
import vsdk.toolkit.environment.geometry.surface.QuadMesh;
import vsdk.toolkit.environment.geometry.surface.SubdividedBezierPatch;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMeshGroup;
import vsdk.toolkit.environment.geometry.surface.TriangleStripMesh;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.media.calligraphic.Calligraphic3DBuffer;

import static org.assertj.core.api.Assertions.assertThat;

class GeometryCalligraphicExporterTest
{
    private static final double TOLERANCE = 1e-9;

    /** Corners 0 to 3 of a unit square, and the vertex 4 at its right. */
    private static final double[] POSITIONS = {
        0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 2, 0, 0 };

    private static TriangleMesh triangles(int... indexes)
    {
        TriangleMesh mesh = new TriangleMesh();
        mesh.initVertexPositionsArray(POSITIONS.length / 3);
        System.arraycopy(POSITIONS, 0, mesh.getVertexPositions(), 0, POSITIONS.length);
        mesh.initTriangleArrays(indexes.length / 3);
        System.arraycopy(indexes, 0, mesh.getTriangleIndexes(), 0, indexes.length);
        return mesh;
    }

    private static Vector3Dd[][] flatControlNet()
    {
        Vector3Dd[][] net = new Vector3Dd[4][4];
        for ( int i = 0; i < 4; i++ ) {
            for ( int j = 0; j < 4; j++ ) {
                net[i][j] = new Vector3Dd(i / 3.0, j / 3.0, 5);
            }
        }
        return net;
    }

    /** Edges of a grid of columns x rows cells, each one once. */
    private static int gridEdges(int columns, int rows)
    {
        return columns*(rows + 1) + rows*(columns + 1);
    }

    /** The lines as unordered pairs of points, i.e. "0,0,0 1,0,0". */
    private static Set<String> describe(Calligraphic3DBuffer lines)
    {
        Set<String> result = new HashSet<String>();
        for ( int i = 0; i < lines.getNumLines(); i++ ) {
            Vector3Dd[] line = lines.get3DLine(i);
            String a = describe(line[0]);
            String b = describe(line[1]);
            result.add(a.compareTo(b) < 0 ? a + " " + b : b + " " + a);
        }
        return result;
    }

    private static String describe(Vector3Dd p)
    {
        return Math.round(p.x()) + "," + Math.round(p.y()) + "," + Math.round(p.z());
    }

    @Test
    void given_twoTrianglesWithACommonEdge_when_exported_then_theEdgeIsNotRepeated()
    {
        // 1. Arrange
        TriangleMesh mesh = triangles(0, 1, 2, 0, 2, 3);

        // Action
        Calligraphic3DBuffer fromEdges = GeometryCalligraphicExporter.exportEdges(mesh);
        Calligraphic3DBuffer fromGeometry =
            GeometryCalligraphicExporter.exportToCalligraphic3DBuffer(mesh);

        // Assert
        assertThat(fromEdges.getNumLines()).isEqualTo(5);
        assertThat(describe(fromEdges)).containsExactlyInAnyOrder("0,0,0 1,0,0",
            "1,0,0 1,1,0", "0,0,0 1,1,0", "0,1,0 1,1,0", "0,0,0 0,1,0");
        assertThat(fromGeometry.getNumLines()).isEqualTo(5);
        assertThat(describe(fromGeometry)).isEqualTo(describe(fromEdges));
    }

    @Test
    void given_invalidOrRepeatedIndexes_when_exported_then_onlyTheValidEdgesAreKept()
    {
        // 1. Arrange
        TriangleMesh mesh = triangles(1, 1, 4, 0, -1, 1, 2, 3, 5);

        // Action
        Calligraphic3DBuffer lines = GeometryCalligraphicExporter.exportEdges(mesh);

        // Assert
        assertThat(describe(lines)).containsExactlyInAnyOrder("1,0,0 2,0,0",
            "0,0,0 1,0,0", "0,1,0 1,1,0");
        assertThat(lines.getNumLines()).isEqualTo(3);
    }

    @Test
    void given_meshesWithoutData_when_exported_then_thereAreNoLines()
    {
        // 1. Arrange
        TriangleMesh withoutTriangles = new TriangleMesh();
        withoutTriangles.initVertexPositionsArray(3);

        // Action
        Calligraphic3DBuffer fromEmpty =
            GeometryCalligraphicExporter.exportEdges(new TriangleMesh());
        Calligraphic3DBuffer fromPositions =
            GeometryCalligraphicExporter.exportEdges(withoutTriangles);

        // Assert
        assertThat(fromEmpty.getNumLines()).isZero();
        assertThat(fromPositions.getNumLines()).isZero();
    }

    @Test
    void given_aQuadMesh_when_exported_then_thereAreNoDiagonals()
    {
        // 1. Arrange
        QuadMesh mesh = new QuadMesh();
        mesh.initVertexPositionsArray(4);
        System.arraycopy(POSITIONS, 0, mesh.getVertexPositions(), 0, 12);
        mesh.initQuadArrays(1);
        mesh.setQuadAt(0, 0, 1, 2, 3);

        // Action
        Calligraphic3DBuffer lines =
            GeometryCalligraphicExporter.exportToCalligraphic3DBuffer(mesh);

        // Assert
        assertThat(describe(lines)).containsExactlyInAnyOrder("0,0,0 1,0,0",
            "1,0,0 1,1,0", "0,1,0 1,1,0", "0,0,0 0,1,0");
        assertThat(lines.getNumLines()).isEqualTo(4);
    }

    @Test
    void given_surfacesSampledOnAGrid_when_exported_then_theLinesAreTheOnesOfTheGrid()
    {
        // 1. Arrange
        ParametricBiCubicPatch bicubic = new ParametricBiCubicPatch();
        bicubic.buildBezierPatch(flatControlNet());
        int bicubicSteps = bicubic.getApproximationSteps();
        SubdividedBezierPatch subdivided = new SubdividedBezierPatch(
            BezierPatchSubdivision.UniformGrid, 2, 2, 0.0, flatControlNet());
        int bezierSteps = GeometryCalligraphicExporter.BEZIER_PATCH_STEPS;
        FunctionalExplicitSurface functional = new FunctionalExplicitSurface("x*y");
        functional.setTesselationHint(3, 5);

        // Action
        Calligraphic3DBuffer fromBicubic =
            GeometryCalligraphicExporter.exportToCalligraphic3DBuffer(bicubic);
        Calligraphic3DBuffer fromSubdivided =
            GeometryCalligraphicExporter.exportToCalligraphic3DBuffer(subdivided);
        Calligraphic3DBuffer fromFunctional =
            GeometryCalligraphicExporter.exportToCalligraphic3DBuffer(functional);

        // Assert
        assertThat(fromBicubic.getNumLines()).isEqualTo(gridEdges(bicubicSteps, bicubicSteps));
        assertThat(fromSubdivided.getNumLines()).isEqualTo(gridEdges(bezierSteps, bezierSteps));
        assertThat(fromFunctional.getNumLines()).isEqualTo(gridEdges(3, 5));
        for ( int i = 0; i < fromSubdivided.getNumLines(); i++ ) {
            Vector3Dd[] line = fromSubdivided.get3DLine(i);
            Vector3Dd side = line[1].subtract(line[0]);
            // Isoparametric lines of a flat patch: no diagonals
            assertThat(Math.abs(line[0].z() - 5)).isLessThan(TOLERANCE);
            assertThat(Math.min(Math.abs(side.x()), Math.abs(side.y()))).isLessThan(TOLERANCE);
            assertThat(side.length()).isGreaterThan(0);
        }
    }

    @Test
    void given_anInfinitePlane_when_exported_then_aSquareNearThePointIsShown()
    {
        // 1. Arrange
        InfinitePlane plane = new InfinitePlane(new Vector3Dd(0, 0, 1), new Vector3Dd(0, 0, 3));
        InfinitePlane degenerated = new InfinitePlane(0, 0, 0, 1);
        int tiles = GeometryCalligraphicExporter.INFINITE_PLANE_TILES;

        // Action
        Calligraphic3DBuffer atOrigin =
            GeometryCalligraphicExporter.exportToCalligraphic3DBuffer(plane);
        Calligraphic3DBuffer atPoint = GeometryCalligraphicExporter
            .exportToCalligraphic3DBuffer(plane, new Vector3Dd(100, 40, 70));
        Calligraphic3DBuffer none =
            GeometryCalligraphicExporter.exportToCalligraphic3DBuffer(degenerated);

        // Assert
        assertThat(atOrigin.getNumLines()).isEqualTo(gridEdges(tiles, tiles));
        assertSquare(atOrigin, 0, 0, 3);
        assertThat(atPoint.getNumLines()).isEqualTo(gridEdges(tiles, tiles));
        assertSquare(atPoint, 100, 40, 3);
        assertThat(none).isNull();
    }

    private static void assertSquare(Calligraphic3DBuffer lines, double x, double y, double z)
    {
        double half = GeometryCalligraphicExporter.INFINITE_PLANE_SIZE / 2;
        double farthest = 0;
        for ( int i = 0; i < lines.getNumLines(); i++ ) {
            for ( Vector3Dd p : lines.get3DLine(i) ) {
                assertThat(Math.abs(p.z() - z)).isLessThan(TOLERANCE);
                farthest = Math.max(farthest,
                    Math.max(Math.abs(p.x() - x), Math.abs(p.y() - y)));
            }
        }
        assertThat(Math.abs(farthest - half)).isLessThan(TOLERANCE);
    }

    @Test
    void given_aStripMesh_when_exported_then_hasTheEdgesOfItsTriangles()
    {
        // 1. Arrange
        TriangleStripMesh strips = new TriangleStripMesh();
        strips.setVertexes(new Vertex[] {
            new Vertex(new Vector3Dd(0, 0, 0)), new Vertex(new Vector3Dd(1, 0, 0)),
            new Vertex(new Vector3Dd(0, 1, 0)), new Vertex(new Vector3Dd(1, 1, 0)) });
        strips.setStrips(new int[][] { { 0, 1, 2, 3 } });

        // Action
        Calligraphic3DBuffer lines =
            GeometryCalligraphicExporter.exportToCalligraphic3DBuffer(strips);
        Calligraphic3DBuffer none =
            GeometryCalligraphicExporter.exportToCalligraphic3DBuffer(new TriangleStripMesh());

        // Assert
        assertThat(describe(lines)).containsExactlyInAnyOrder("0,0,0 1,0,0",
            "0,0,0 0,1,0", "0,1,0 1,0,0", "1,0,0 1,1,0", "0,1,0 1,1,0");
        assertThat(none).isNull();
    }

    @Test
    void given_aGroupOfMeshes_when_exported_then_theLinesOfAllOfThemAreJoined()
    {
        // 1. Arrange
        TriangleMeshGroup group = new TriangleMeshGroup();
        group.getMeshes().add(triangles(0, 1, 2));
        group.getMeshes().add(triangles(1, 4, 2));

        // Action
        Calligraphic3DBuffer lines =
            GeometryCalligraphicExporter.exportToCalligraphic3DBuffer(group);

        // Assert
        // Each mesh keeps its own copy of the edge (1, 0, 0) - (1, 1, 0)
        assertThat(lines.getNumLines()).isEqualTo(6);
        assertThat(describe(lines)).hasSize(5);
    }

    @Test
    void given_aCurve_when_exported_then_itGivesItsOwnLines()
    {
        // 1. Arrange
        ParametricCurve curve = new ParametricCurve();
        curve.addPoint(new Vector3Dd[] { new Vector3Dd(0, 0, 0) }, ParametricCurve.CORNER);
        curve.addPoint(new Vector3Dd[] { new Vector3Dd(3, 4, 0) }, ParametricCurve.CORNER);

        // Action
        Calligraphic3DBuffer lines =
            GeometryCalligraphicExporter.exportToCalligraphic3DBuffer(curve);

        // Assert
        assertThat(describe(lines)).isEqualTo(describe(curve.exportToCalligraphic3DBuffer()));
        assertThat(describe(lines)).containsExactly("0,0,0 3,4,0");
    }

    @Test
    void given_aMd2Model_when_aFrameIsExported_then_hasTheEdgesOfThatFrame()
    {
        // 1. Arrange
        Md2Mesh model = new Md2Mesh();
        model.getFrameVertices().add(new float[9]);
        model.getFrameVertices().add(new float[] { 0, 0, 1, 2, 0, 1, 0, 3, 1 });
        model.setNumTriangles(1);
        model.setTriangles(new int[][] { { 0, 1, 2 }, { 0, 0, 0 } });

        // Action
        Calligraphic3DBuffer lines =
            GeometryCalligraphicExporter.exportToCalligraphic3DBuffer(model, 1);
        Calligraphic3DBuffer none =
            GeometryCalligraphicExporter.exportToCalligraphic3DBuffer(model, 2);

        // Assert
        assertThat(describe(lines)).containsExactlyInAnyOrder("0,0,1 2,0,1",
            "0,3,1 2,0,1", "0,0,1 0,3,1");
        assertThat(none).isNull();
    }

    @Test
    void given_geometriesWithoutLines_when_exported_then_returnsNull()
    {
        // Action
        Calligraphic3DBuffer fromNull =
            GeometryCalligraphicExporter.exportToCalligraphic3DBuffer((Geometry)null);
        Calligraphic3DBuffer fromVolume =
            GeometryCalligraphicExporter.exportToCalligraphic3DBuffer(new Sphere(1));

        // Assert
        assertThat(fromNull).isNull();
        assertThat(fromVolume).isNull();
    }
}
