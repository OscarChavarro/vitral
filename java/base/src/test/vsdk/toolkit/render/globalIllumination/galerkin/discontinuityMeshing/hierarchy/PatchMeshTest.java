package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.PlanarFace;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.delaunay.DelaunayTriangulator;
import vsdk.toolkit.render.globalIllumination.galerkin.GalerkinTestScene;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.clustering.ClusterNode;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.geometry.PatchFrame;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.planarPolygonClipper.PlanarPolygonClipper;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.reconstruction.LocalMesh;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectLt;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The element tree of one patch: its root triangles and what they inherit from
the face.
*/
class PatchMeshTest {
    @Test
    void aTriangleHasOneRootThatEmitsItsEmittanceOverPi() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addTriangle(new Vector3Dd(0, 0, 0), new Vector3Dd(3, 0, 0), new Vector3Dd(0, 4, 0), 0.25, Math.PI);
        int[] nextId = {5};

        // Act
        PatchMesh mesh = new PatchMesh(scene.getFaces(), 0, 9, 2, nextId);

        // Assert
        expectEq(1, mesh.getNumberOfRoots());
        expectEq(6, nextId[0]);
        expectEq(5, mesh.getRoot(0).getId());
        expectNear(6.0, mesh.getRoot(0).getArea(), 1.0e-12);
        expectNear(5.0, mesh.getSize(), 1.0e-12);
        expectNear(5.0e-7, mesh.getLengthTolerance(), 1.0e-15);
        expectNear(1.0, mesh.getSelfEmittedRadiance().getR(), 1.0e-12);
        expectNear(1.0, mesh.getRoot(0).getRadiance().getG(), 1.0e-12);
        expectDoubleEq(0.25, mesh.getReflectance().getB());
        expectEq(0, mesh.getFaceIndex());
        expectEq(-1, mesh.getTwinFaceIndex());
        expectEq(9, mesh.getMaterialId());
        expectEq(2, mesh.getIndex());
        expectEq(3, mesh.getOutline().size());
        expectNear(12.0, PlanarPolygonClipper.doubleSignedArea(mesh.getOutline()), 1.0e-9);
        expectEq(3, mesh.getFace().getNumberOfVertices());
    }

    @Test
    void aQuadrilateralIsCutAlongItsShorterDiagonal() {
        // Arrange: a rhombus along x, and the same one along y
        final Vector3Dd[] wide = {new Vector3Dd(-2, 0, 0), new Vector3Dd(0, -1, 0), new Vector3Dd(2, 0, 0), new Vector3Dd(0, 1, 0)};
        final Vector3Dd[] tall = {new Vector3Dd(-1, 0, 0), new Vector3Dd(0, -2, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(0, 2, 0)};
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.add(new PlanarFace(4, wide), 0.5, 0);
        scene.add(new PlanarFace(4, tall), 0.5, 0);

        // Act
        scene.buildMeshes();

        // Assert: two triangles of area 2 whose longest side is never the long diagonal
        for ( int m = 0; m < 2; m++ ) {
            final PatchMesh mesh = scene.getMeshes().get(m);
            expectEq(2, mesh.getNumberOfRoots());
            expectNear(4.0, mesh.getSize(), 1.0e-12);
            for ( int r = 0; r < 2; r++ ) {
                final TriangleElement root = mesh.getRoot(r);
                expectNear(2.0, root.getArea(), 1.0e-12);
                for ( int i = 0; i < 3; i++ ) {
                    expectLt(root.getSpaceVertex(i).distance(root.getSpaceVertex((i + 1) % 3)), 2.5);
                }
            }
            expectDoubleEq(0.0, mesh.getSelfEmittedRadiance().getR());
        }
    }

    @Test
    void leafAtFallsBackToTheNearestLeafAndThenToTheFirst() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(0, 0, 0, 1, 0.5, 0);
        scene.buildMeshes();
        PatchMesh mesh = scene.getMeshes().get(0);
        int[] nextId = {10};
        TriangleSplitter.split(mesh.getRoot(0), nextId, 0.0, 1.0e-9);
        final double slightlyOut = 1.0 + 100.0 * mesh.getFace().getTolerance();
        final PatchFrame frame = mesh.getFrame();

        // Act
        final TriangleElement inside = mesh.leafAt(frame.toPlane(new Vector3Dd(0.8, 0.3, 0)));
        final TriangleElement rounded = mesh.leafAt(frame.toPlane(new Vector3Dd(0.3, slightlyOut, 0)));
        final TriangleElement outside = mesh.leafAt(frame.toPlane(new Vector3Dd(50, 50, 0)));

        // Assert
        expectTrue(inside.isLeaf());
        expectTrue(inside.contains(frame.toPlane(new Vector3Dd(0.8, 0.3, 0)), 1.0e-9));
        expectTrue(rounded.isLeaf());
        expectTrue(rounded.contains(frame.toPlane(new Vector3Dd(0.3, 0.999, 0)), 1.0e-2));
        expectTrue(outside.isLeaf());
    }

    @Test
    void theStateOfTheMeshIsWhatWasSet() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(0, 0, 0, 1, 0.5, 0);
        scene.buildMeshes();
        PatchMesh mesh = scene.getMeshes().get(0);
        ClusterNode node = new ClusterNode();
        final DelaunayTriangulator triangulator = new DelaunayTriangulator();

        // Act
        mesh.setSourceLevel(2);
        mesh.setDirectlyLit(true);
        mesh.setSourcePolygonIndex(4);
        mesh.setClusterNode(node);
        mesh.setLocalMesh(new LocalMesh(mesh, triangulator));

        // Assert
        expectEq(2, mesh.getSourceLevel());
        expectTrue(mesh.isDirectlyLit());
        expectEq(4, mesh.getSourcePolygonIndex());
        expectTrue(mesh.getClusterNode() == node);
        expectTrue(mesh.getLocalMesh() == mesh.getLocalMeshForUpdate());
        mesh.setLocalMesh(null);
        expectTrue(mesh.getLocalMesh() == null);
    }
}
