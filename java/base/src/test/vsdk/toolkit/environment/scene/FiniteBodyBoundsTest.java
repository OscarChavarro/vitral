package vsdk.toolkit.environment.scene;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.RayQueryWorkspace;
import vsdk.toolkit.environment.geometry.curve.ParametricCurve;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.surface.FunctionalExplicitSurface;
import vsdk.toolkit.environment.geometry.surface.ParametricBiCubicPatch;
import vsdk.toolkit.environment.geometry.surface.TriangleStripMesh;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;
import vsdk.toolkit.environment.geometry.volume.Arrow;
import vsdk.toolkit.environment.geometry.volume.VoxelVolume;
import vsdk.toolkit.environment.geometry.element.Vertex;
import vsdk.toolkit.environment.geometry.surface.QuadMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMeshGroup;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.Torus;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.material.SimpleMaterial;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The finite geometries whose box is not that of a simpler one: a scene puts
their bodies in its hierarchy, and not with the infinite ones.
*/
class FiniteBodyBoundsTest
{
    /** Two unit quads at `x`, and a vertex that no quad uses */
    private static QuadMesh buildCorner(double x)
    {
        final double[] positions = {
            0, 0, 0,  1, 0, 0,  1, 1, 0,  0, 1, 0,  0, 0, 1,  0, 1, 1,  9, 9, 9
        };
        QuadMesh mesh = new QuadMesh();
        mesh.initVertexPositionsArray(7);
        for ( int i = 0; i < 21; i++ ) {
            mesh.getVertexPositions()[i] = positions[i] + (i % 3 == 0 ? x : 0);
        }
        mesh.initQuadArrays(2);
        mesh.setQuadAt(0, 0, 1, 2, 3);
        mesh.setQuadAt(1, 0, 3, 5, 4);
        return mesh;
    }

    private static GeometryBounds.Kind kindOf(Geometry geometry)
    {
        GeometryBounds bounds = new GeometryBounds();
        geometry.getBounds(bounds);
        return bounds.getKind();
    }

    private static void expectBox(Geometry geometry, Vector3Dd minimum, Vector3Dd maximum)
    {
        GeometryBounds bounds = new GeometryBounds();
        geometry.getBounds(bounds);
        expectTrue(bounds.getKind() == GeometryBounds.Kind.Finite);
        expectNear(0, Vector3Dd.distance(minimum, bounds.getMinimum()), 1e-12);
        expectNear(0, Vector3Dd.distance(maximum, bounds.getMaximum()), 1e-12);
    }

    private static void addBody(SimpleScene scene, Geometry geometry, double x)
    {
        SimpleBody body = new SimpleBody();
        body.setGeometry(geometry);
        body.setPosition(new Vector3Dd(x, 0, 0));
        body.setRotation(new Matrix4x4d());
        body.setRotationInverse(new Matrix4x4d());
        body.setMaterial(new SimpleMaterial());
        scene.addBody(body);
    }

    /**
    The hierarchy has all the bodies, and gives the hits of the tests of all of
    them; each of the first `bodiesToHit` gets some
    */
    private static void expectSameHits(SimpleScene scene, int bodiesToHit)
    {
        final PreparedSimpleScene linear = new PreparedSimpleScene(scene.getSimpleBodies());
        final PreparedSimpleScene tree =
            new PreparedSimpleScene(scene.getSimpleBodies(), SceneIndexMethod.WALD2007_BINNED_SAH);
        RayQueryWorkspace workspace = new RayQueryWorkspace();
        RayHit candidate = new RayHit(RayHit.DETAIL_NONE, false);
        int[] hits = new int[7];

        for ( int i = 0; i < 60; i++ ) {
            for ( int j = 0; j < 12; j++ ) {
                final Ray ray = new Ray(new Vector3Dd(5, -8, 10),
                    new Vector3Dd(-7 + 0.21 * i, 6.53 + 0.27 * j, -10));
                RayHit a = new RayHit(RayHit.DETAIL_NONE, false);
                RayHit b = new RayHit(RayHit.DETAIL_NONE, false);
                final boolean foundA = linear.closestHit(ray, VSDK.EPSILON, a, candidate, workspace);
                final boolean foundB = tree.closestHit(ray, VSDK.EPSILON, b, candidate, workspace);

                expectEq(foundA, foundB);
                if ( foundA ) {
                    hits[a.getInstanceIndex()]++;
                    expectEq(a.getInstanceIndex(), b.getInstanceIndex());
                    expectEq(a.getHitDistance(), b.getHitDistance());
                }
            }
        }
        expectEq(0, tree.getScene().getUnboundedPrimitives().length);
        for ( int i = 0; i < bodiesToHit; i++ ) {
            expectGt(hits[i], 0);
        }
    }

    private static TriangleStripMesh buildStrips(double lastX)
    {
        TriangleStripMesh mesh = new TriangleStripMesh();
        mesh.setVertexes(new Vertex[] {
            new Vertex(new Vector3Dd(0, 0, 0)),
            new Vertex(new Vector3Dd(1, 0, 0)),
            new Vertex(new Vector3Dd(0, 1, 0.5)),
            new Vertex(new Vector3Dd(lastX, 1, 0)),
            new Vertex(new Vector3Dd(9, 9, 9))
        });
        // The second strip has a wrong index, and the third one no triangle
        mesh.setStrips(new int[][] { {0, 1, 2, 3}, {0, 1, 7}, {4, 0} });
        return mesh;
    }

    private static ParametricBiCubicPatch buildDome(double height)
    {
        Vector3Dd[][] points = new Vector3Dd[4][4];
        for ( int i = 0; i < 4; i++ ) {
            for ( int j = 0; j < 4; j++ ) {
                final boolean inner = (i == 1 || i == 2) && (j == 1 || j == 2);
                points[i][j] = new Vector3Dd(i / 3.0, j / 3.0, inner ? height : 0);
            }
        }
        ParametricBiCubicPatch patch = new ParametricBiCubicPatch();
        patch.buildBezierPatch(points);
        return patch;
    }

    private static VoxelVolume buildVoxels()
    {
        VoxelVolume volume = new VoxelVolume();
        volume.init(2, 2, 2);
        for ( int i = 0; i < 8; i++ ) {
            volume.putVoxel(i % 2, i / 2 % 2, i / 4, (byte)200);
        }
        return volume;
    }

    /** A Bezier arch of height 3/4, and a straight segment in another piece */
    private static ParametricCurve buildCurve(double lastX)
    {
        ParametricCurve curve = new ParametricCurve();
        curve.addPoint(new Vector3Dd[] {new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1)},
            ParametricCurve.BEZIER);
        curve.addPoint(new Vector3Dd[] {new Vector3Dd(1, 0, 0), new Vector3Dd(1, 0, 1), new Vector3Dd(1, 0, 0)},
            ParametricCurve.BEZIER);
        curve.addPoint(new Vector3Dd[0], ParametricCurve.BREAK);
        curve.addPoint(new Vector3Dd[] {new Vector3Dd(0, 2, 0)}, ParametricCurve.CORNER);
        curve.addPoint(new Vector3Dd[] {new Vector3Dd(lastX, 3, 0)}, ParametricCurve.CORNER);
        return curve;
    }

    @Test
    void given_aTorus_when_askingItsBounds_then_theyEncloseItsTube()
    {
        expectBox(new Torus(1.0, 0.25), new Vector3Dd(-1.25, -1.25, -0.25), new Vector3Dd(1.25, 1.25, 0.25));
    }

    @Test
    void given_aPolyhedralSolid_when_askingItsBounds_then_theyEncloseItsVertices()
    {
        expectBox(new Box(2, 4, 6).exportToPolyhedralBoundedSolid(),
            new Vector3Dd(-1, -2, -3), new Vector3Dd(1, 2, 3));
        expectTrue(kindOf(new PolyhedralBoundedSolid()) == GeometryBounds.Kind.Empty);
    }

    @Test
    void given_aQuadMesh_when_askingItsBounds_then_theyEncloseItsQuads()
    {
        // 1. Arrange
        QuadMesh wrong = buildCorner(0);

        // Action
        wrong.setQuadAt(1, 0, 3, 5, 7);

        // Assert
        expectBox(buildCorner(0), new Vector3Dd(0, 0, 0), new Vector3Dd(1, 1, 1));
        expectTrue(kindOf(new QuadMesh()) == GeometryBounds.Kind.Empty);
        expectTrue(kindOf(wrong) == GeometryBounds.Kind.Indeterminate);
    }

    @Test
    void given_aGroupOfMeshes_when_askingItsBounds_then_theyEncloseAllOfThem()
    {
        // 1. Arrange
        TriangleMeshGroup group = buildCorner(0).exportToTriangleMeshGroup();
        TriangleMeshGroup other = buildCorner(5).exportToTriangleMeshGroup();

        // Action
        group.addMesh(other.getMeshAt(0));

        // Assert
        expectBox(group, new Vector3Dd(0, 0, 0), new Vector3Dd(6, 1, 1));
        expectTrue(kindOf(new TriangleMeshGroup()) == GeometryBounds.Kind.Empty);
    }

    @Test
    void given_aSceneOfFiniteBodies_when_prepared_then_allAreInTheHierarchyWithTheSameHits()
    {
        // 1. Arrange
        SimpleScene scene = new SimpleScene();
        addBody(scene, new Torus(1.0, 0.25), 0);
        addBody(scene, new Box(2, 2, 2).exportToPolyhedralBoundedSolid(), 3);
        addBody(scene, buildCorner(0), 6);
        addBody(scene, buildCorner(0).exportToTriangleMeshGroup(), 9);

        // Action, Assert
        expectSameHits(scene, 4);
    }

    @Test
    void given_anArrow_when_askingItsBounds_then_theyEncloseItsBaseAndItsHead()
    {
        expectBox(new Arrow(1.0, 0.5, 0.1, 0.25), new Vector3Dd(-0.25, -0.25, 0), new Vector3Dd(0.25, 0.25, 1.5));
    }

    @Test
    void given_aVoxelVolume_when_askingItsBounds_then_theyAreItsCube()
    {
        expectBox(buildVoxels(), new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1));
    }

    @Test
    void given_aBicubicPatch_when_askingItsBounds_then_theyEncloseItsControlNet()
    {
        expectBox(buildDome(1.2), new Vector3Dd(0, 0, 0), new Vector3Dd(1, 1, 1.2));
        expectTrue(kindOf(new ParametricBiCubicPatch()) == GeometryBounds.Kind.Empty);
        expectTrue(kindOf(buildDome(Double.NaN)) == GeometryBounds.Kind.Indeterminate);
    }

    @Test
    void given_aStripMesh_when_askingItsBounds_then_theyEncloseItsStrips()
    {
        expectBox(buildStrips(1), new Vector3Dd(0, 0, 0), new Vector3Dd(1, 1, 0.5));
        expectTrue(kindOf(new TriangleStripMesh()) == GeometryBounds.Kind.Empty);
        expectTrue(kindOf(buildStrips(Double.NaN)) == GeometryBounds.Kind.Indeterminate);
    }

    @Test
    void given_anExplicitSurface_when_askingItsBounds_then_theyEncloseItsTessellation()
    {
        expectBox(new FunctionalExplicitSurface("x*y"), new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1));
    }

    @Test
    void given_aPolygon2D_when_askingItsBounds_then_theyEncloseItsContours()
    {
        // 1. Arrange
        Polygon2D polygon = new Polygon2D();

        // Action
        polygon.addVertex(0, 0);
        polygon.addVertex(2, 0);
        polygon.addVertex(0, 1);
        polygon.nextLoop();
        polygon.addVertex(-3, 5);

        // Assert
        expectBox(polygon, new Vector3Dd(-3, 0, 0), new Vector3Dd(2, 5, 0));
        expectTrue(kindOf(new Polygon2D()) == GeometryBounds.Kind.Empty);
    }

    @Test
    void given_aCurve_when_askingItsBounds_then_theyEncloseItsPolylines()
    {
        expectBox(buildCurve(-2), new Vector3Dd(-2, 0, 0), new Vector3Dd(1, 3, 0.75));
        expectTrue(kindOf(new ParametricCurve()) == GeometryBounds.Kind.Empty);
        expectTrue(kindOf(buildCurve(Double.NaN)) == GeometryBounds.Kind.Indeterminate);
    }

    @Test
    void given_aSceneOfTheOtherFiniteBodies_when_prepared_then_allAreInTheHierarchyWithTheSameHits()
    {
        // 1. Arrange
        SimpleScene scene = new SimpleScene();
        Polygon2D polygon = new Polygon2D();
        polygon.addVertex(0, 0);
        polygon.addVertex(1, 1);
        addBody(scene, new Arrow(1.0, 0.5, 0.2, 0.4), 0);
        addBody(scene, buildVoxels(), 2.5);
        addBody(scene, buildStrips(1), 4.5);
        addBody(scene, new FunctionalExplicitSurface("x*y"), 7);
        addBody(scene, buildDome(1.2), 9);
        // No ray hits a `Polygon2D` or a curve
        addBody(scene, polygon, 5);
        addBody(scene, buildCurve(-2), 5);

        // Action, Assert
        expectSameHits(scene, 5);
    }
}
