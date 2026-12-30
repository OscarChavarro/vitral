package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.clustering;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.globalIllumination.galerkin.GalerkinTestScene;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.DiscontinuitySegment;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.PatchMesh;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.TriangleElement;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.TriangleSplitter;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The clusters of the scene hierarchy: areas, bounds, radiances and the pairs of
the first links.
*/
class ClusterHierarchyTest {
    /** The room in three face sets of two faces, with an emitting ceiling of radiance 2 */
    private static void room(GalerkinTestScene scene) {
        scene.addRoom(0.5, 0);
        scene.addCeiling(0.25, 0.25, 0.9, 0.5, 0.25, 2.0 * Math.PI);
        scene.groupFaces(2);
        scene.buildMeshes();
    }

    /** The part of a face that an endpoint covers */
    private static double part(final ClusterEndpoint endpoint) {
        if ( endpoint.getCluster() != null ) {
            return 1.0;
        }
        final PatchMesh mesh = endpoint.getTriangle().getMesh();
        return endpoint.getTriangle().getArea() / (mesh.getRoot(0).getArea() + mesh.getRoot(1).getArea());
    }

    private static void addPair(final ClusterPair pair, double[] covered) {
        for ( int r = pair.getReceiver().getFirstFace(); r <= pair.getReceiver().getLastFace(); r++ ) {
            for ( int s = pair.getSource().getFirstFace(); s <= pair.getSource().getLastFace(); s++ ) {
                covered[7 * r + s] += part(pair.getReceiver()) * part(pair.getSource());
            }
        }
    }

    @Test
    void theTreeHoldsEveryFaceOnce() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        room(scene);

        // Act
        ClusterHierarchy hierarchy = new ClusterHierarchy(scene.getGeometries(), scene.getGeometries().getClusterRoot(), scene.getMeshes());

        // Assert: the root, 3 pairs of 2 faces and the last face
        final ClusterNode root = hierarchy.getRoot();
        expectEq(11, hierarchy.getNumberOfClusters());
        expectEq(4, root.getNumberOfChildren());
        expectEq(0, root.getFirstFace());
        expectEq(6, root.getLastFace());
        expectNear(6.25, root.getArea(), 1.0e-12);
        expectTrue(root.hasBoundingBox());
        expectNear(0.0, root.getMinimum().distance(new Vector3Dd(0, 0, 0)), 1.0e-12);
        expectNear(0.0, root.getMaximum().distance(new Vector3Dd(1, 1, 1)), 1.0e-12);
        expectNear(0.5, root.getMaximumReflectance().getR(), 1.0e-12);
        expectEq(4, root.getNumberOfSamples());
        expectTrue(root.getMesh() == null);
        final ClusterNode leaf = root.getChild(0).getChild(1);
        expectTrue(leaf.getMesh() == scene.getMeshes().get(1));
        expectTrue(leaf.getParent() == root.getChild(0));
        expectTrue(scene.getMeshes().get(1).getClusterNode() == leaf);
        expectEq(3, leaf.getId());
        // The samples are taken along the area: one per quarter
        for ( int i = 0; i < 4; i++ ) {
            expectEq((int)(6.25 * (i + 0.5) / 4.0), root.getSample(i).getMesh().getFaceIndex());
        }
        hierarchy.destroy();
    }

    @Test
    void theRadianceOfAClusterIsTheAreaAverage() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        room(scene);
        ClusterHierarchy hierarchy = new ClusterHierarchy(scene.getGeometries(), scene.getGeometries().getClusterRoot(), scene.getMeshes());
        final ClusterNode root = hierarchy.getRoot();
        expectNear(2.0 * 0.25 / 6.25, root.getRadiance().getR(), 1.0e-12);
        expectNear(0.0, root.getMinimumRadiance().getR(), 1.0e-12);
        expectNear(2.0, root.getMaximumRadiance().getR(), 1.0e-12);

        // Act: the floor split, with another radiance in one of its leaves
        TriangleElement floor = scene.getMeshes().get(0).getRoot(0);
        int[] nextId = {100};
        TriangleSplitter.split(floor, nextId, 0.0, 1.0e-9);
        floor.getChild(0).setRadiance(new ColorRgb(5, 5, 5));
        floor.setRadiance(new ColorRgb(1, 1, 1));
        hierarchy.updateRadiance();

        // Assert
        expectNear((2.0 * 0.25 + 1.0 * 0.5) / 6.25, root.getRadiance().getR(), 1.0e-12);
        expectNear(5.0, root.getMaximumRadiance().getR(), 1.0e-12);
        hierarchy.destroy();
    }

    @Test
    void whatAClusterReceivesReachesItsFaces() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        room(scene);
        ClusterHierarchy hierarchy = new ClusterHierarchy(scene.getGeometries(), scene.getGeometries().getClusterRoot(), scene.getMeshes());
        hierarchy.getRoot().setReceivedRadiance(new ColorRgb(1, 0, 0));
        hierarchy.getRoot().getChild(1).setReceivedRadiance(new ColorRgb(0, 2, 0));
        hierarchy.getRoot().getChild(1).getChild(0).setReceivedRadiance(new ColorRgb(0, 0, 3));

        // Act
        hierarchy.pushReceived();

        // Assert: faces 2 and 3 are in the second cluster
        expectDoubleEq(1.0, hierarchy.getReceivedForFace(2).getR());
        expectDoubleEq(2.0, hierarchy.getReceivedForFace(2).getG());
        expectDoubleEq(3.0, hierarchy.getReceivedForFace(2).getB());
        expectDoubleEq(0.0, hierarchy.getReceivedForFace(3).getB());
        expectDoubleEq(0.0, hierarchy.getReceivedForFace(0).getG());
        expectDoubleEq(0.0, hierarchy.getReceivedForFace(-1).getR());
        expectDoubleEq(0.0, hierarchy.getReceivedForFace(7).getR());
        expectDoubleEq(2.0, hierarchy.getRoot().getChild(1).getReceivedRadiance().getG());
        hierarchy.destroy();
    }

    @Test
    void theDiscontinuityMarksGoUpToTheRoot() {
        // Arrange: segments on the face 2 and a source polygon on the face 6
        GalerkinTestScene scene = new GalerkinTestScene();
        room(scene);
        ClusterHierarchy hierarchy = new ClusterHierarchy(scene.getGeometries(), scene.getGeometries().getClusterRoot(), scene.getMeshes());
        ArrayList<DiscontinuitySegment> segments = new ArrayList<>();
        segments.add(new DiscontinuitySegment());
        scene.getMeshes().get(2).getDiscontinuities().setSegments(segments);
        scene.getMeshes().get(6).setSourcePolygonIndex(0);

        // Act
        hierarchy.markDiscontinuities();

        // Assert
        final ClusterNode root = hierarchy.getRoot();
        expectTrue(root.hasDiscontinuities() && root.containsSourcePolygon());
        expectTrue(root.getChild(1).hasDiscontinuities() && !root.getChild(1).containsSourcePolygon());
        expectTrue(!root.getChild(3).hasDiscontinuities() && root.getChild(3).containsSourcePolygon());
        expectFalse(root.getChild(0).hasDiscontinuities());
        hierarchy.destroy();
    }

    @Test
    void facesWithoutMeshAreLeftOut() {
        // Arrange: meshes only for the faces 1 and 4
        GalerkinTestScene scene = new GalerkinTestScene();
        room(scene);
        ArrayList<PatchMesh> some = new ArrayList<>();
        ArrayList<PatchMesh> none = new ArrayList<>();
        for ( int i = 0; i < 7; i++ ) {
            some.add(i == 1 || i == 4 ? scene.getMeshes().get(i) : null);
            none.add(null);
        }

        // Act
        ClusterHierarchy partial = new ClusterHierarchy(scene.getGeometries(), scene.getGeometries().getClusterRoot(), some);
        ClusterHierarchy empty = new ClusterHierarchy(scene.getGeometries(), scene.getGeometries().getClusterRoot(), none);
        ClusterHierarchy noClusters = new ClusterHierarchy(scene.getGeometries(), -1, some);

        // Assert
        expectEq(3, partial.getNumberOfClusters());
        expectNear(2.0, partial.getRoot().getArea(), 1.0e-12);
        expectTrue(empty.getRoot() == null);
        expectTrue(noClusters.getRoot() == null);
        noClusters.updateRadiance();
        noClusters.pushReceived();
        noClusters.markDiscontinuities();
        expectDoubleEq(0.0, noClusters.getReceivedForFace(1).getR());
        partial.destroy();
    }

    @Test
    void theFirstPairsCoverEveryPairOfFacesOnce() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        room(scene);
        ClusterHierarchy hierarchy = new ClusterHierarchy(scene.getGeometries(), scene.getGeometries().getClusterRoot(), scene.getMeshes());
        ArrayList<ClusterPair> pairs = new ArrayList<>();
        ArrayList<ClusterPair> none = new ArrayList<>();
        none.add(new ClusterPair());

        // Act
        ClusterPair.buildInitial(hierarchy.getRoot(), pairs);
        ClusterPair.buildInitial(null, none);

        // Assert: no pair of a face with itself
        double[] covered = new double[49];
        for ( int i = 0; i < 49; i++ ) {
            covered[i] = 0.0;
        }
        for ( int i = 0; i < pairs.size(); i++ ) {
            addPair(pairs.get(i), covered);
        }
        for ( int i = 0; i < 49; i++ ) {
            expectNear(i % 8 == 0 ? 0.0 : 1.0, covered[i], 1.0e-12);
        }
        expectEq(0, none.size());
        hierarchy.destroy();
    }

    @Test
    void anEndpointIsAClusterOrATriangle() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        room(scene);
        ClusterHierarchy hierarchy = new ClusterHierarchy(scene.getGeometries(), scene.getGeometries().getClusterRoot(), scene.getMeshes());
        ClusterNode leaf = hierarchy.getRoot().getChild(1).getChild(0);
        TriangleElement triangle = scene.getMeshes().get(2).getRoot(1);
        int[] nextId = {100};
        TriangleSplitter.split(triangle, nextId, 0.0, 1.0e-9);

        // Act
        final ClusterEndpoint empty = new ClusterEndpoint();
        final ClusterEndpoint cluster = new ClusterEndpoint(hierarchy.getRoot());
        final ClusterEndpoint face = new ClusterEndpoint(leaf);
        final ClusterEndpoint element = face.getChild(1);

        // Assert
        expectTrue(empty.getCluster() == null && empty.getTriangle() == null);
        expectEq(4, cluster.getNumberOfChildren());
        expectTrue(cluster.getChild(1).getCluster() == hierarchy.getRoot().getChild(1));
        expectEq(2, face.getNumberOfChildren());
        expectTrue(element.getTriangle() == triangle);
        expectEq(2, element.getFirstFace());
        expectEq(2, element.getLastFace());
        expectEq(2, element.getNumberOfChildren());
        expectTrue(element.getChild(1).getTriangle() == triangle.getChild(1));
        hierarchy.destroy();
    }
}
