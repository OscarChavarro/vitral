package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.clustering;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.globalIllumination.galerkin.GalerkinTestScene;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.DiscontinuitySegment;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.ShadowRegions;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.PatchMesh;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.TriangleElement;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.linking.TriangleLink;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.solver.WorkerScratch;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectGe;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectLe;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The sampled transport between clusters and the decision to refine a link.
*/
class ClusterRefinementTest {
    private static final double EPSILON = 1.0e-6;

    /** A pair of clusters of two faces each: two floors at z = 0 and two ceilings at the height, of radiance 1 */
    private static void twoClusters(GalerkinTestScene scene, double height) {
        scene.addFloor(0, 0, 0, 1, 0.5, 0);
        scene.addFloor(1, 0, 0, 1, 0.5, 0);
        scene.addCeiling(0, 0, height, 1, 0, Math.PI);
        scene.addCeiling(1, 0, height, 1, 0, Math.PI);
        scene.groupFaces(2);
        scene.buildMeshes();
    }

    private static ClusterRefinement.Decision decide(GalerkinTestScene scene, final ClusterEndpoint receiver, final ClusterEndpoint source, double minimumArea,
           double threshold) {
        WorkerScratch scratch = new WorkerScratch(scene.getVisibility());
        final ClusterPair pair = new ClusterPair(receiver, source);
        final ClusterLink link = new ClusterLink(pair, scene.getVisibility(), scratch, EPSILON);
        return ClusterRefinement.decide(link.getPair(), link.getTransport(), minimumArea, threshold);
    }

    @Test
    void farClustersExchangeAsTwoPoints() {
        // Arrange: 2 x 1 rectangles at distance 20: A / (pi d^2)
        GalerkinTestScene scene = new GalerkinTestScene();
        twoClusters(scene, 20);
        ClusterHierarchy hierarchy = new ClusterHierarchy(scene.getGeometries(), scene.getGeometries().getClusterRoot(), scene.getMeshes());
        WorkerScratch scratch = new WorkerScratch(scene.getVisibility());
        final ClusterPair pair = new ClusterPair(new ClusterEndpoint(hierarchy.getRoot().getChild(0)), new ClusterEndpoint(hierarchy.getRoot().getChild(1)));
        ClusterTransport transport = new ClusterTransport();

        // Act
        transport.evaluate(pair, scene.getVisibility(), scratch, EPSILON);

        // Assert
        final double expected = 2.0 / (Math.PI * 400.0);
        expectNear(expected, transport.getFormFactor(), 0.01 * expected);
        expectLe(transport.getMinimumFactor(), transport.getFormFactor());
        expectGe(transport.getMaximumFactor(), transport.getFormFactor());
        expectFalse(transport.hasCoincidentSamples());
        // Every source has radiance 1 and every receiver reflects a half
        expectNear(
            0.5 * (transport.getMaximumFactor() - transport.getMinimumFactor()), transport.estimateError(pair).getR(), 1.0e-15);
        hierarchy.destroy();
    }

    @Test
    void theTransportIsZeroBackwardsAndThroughAnOccluder() {
        // Arrange: an occluder between the clusters that looks up
        GalerkinTestScene scene = new GalerkinTestScene();
        twoClusters(scene, 2);
        ClusterHierarchy hierarchy = new ClusterHierarchy(scene.getGeometries(), scene.getGeometries().getClusterRoot(), scene.getMeshes());
        GalerkinTestScene blocked = new GalerkinTestScene();
        blocked.addFloor(0, 0, 0, 1, 0.5, 0);
        blocked.addCeiling(0, 0, 2, 1, 0, Math.PI);
        blocked.addFloor(-1, -1, 1, 3, 0, 0);
        blocked.buildMeshes();
        ClusterNode receiver = new ClusterNode(blocked.getMeshes().get(0));
        ClusterNode source = new ClusterNode(blocked.getMeshes().get(1));
        receiver.finish();
        source.finish();
        WorkerScratch scratch = new WorkerScratch(scene.getVisibility());
        WorkerScratch blockedScratch = new WorkerScratch(blocked.getVisibility());
        ClusterTransport side = new ClusterTransport();
        ClusterTransport through = new ClusterTransport();

        // Act: the two floors of the first scene, side by side
        side.evaluate(
            new ClusterPair(new ClusterEndpoint(hierarchy.getRoot().getChild(0).getChild(0)),
                new ClusterEndpoint(hierarchy.getRoot().getChild(0).getChild(1))),
            scene.getVisibility(), scratch, EPSILON);
        through.evaluate(
            new ClusterPair(new ClusterEndpoint(receiver), new ClusterEndpoint(source)), blocked.getVisibility(), blockedScratch, EPSILON);

        // Assert
        expectDoubleEq(0.0, side.getFormFactor());
        expectDoubleEq(0.0, through.getMaximumFactor());
        expectGt(blockedScratch.getShadowRays(), 0);
        hierarchy.destroy();
    }

    @Test
    void clustersWithoutAreaExchangeNothing() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        twoClusters(scene, 2);
        ClusterNode empty = new ClusterNode();
        empty.finish();
        empty.updateRadiance();
        ClusterNode face = new ClusterNode(scene.getMeshes().get(2));
        face.finish();

        // Act / Assert
        expectFalse(empty.hasBoundingBox());
        expectDoubleEq(0.0, empty.getRadiance().getR());
        expectTrue(decide(scene, new ClusterEndpoint(empty), new ClusterEndpoint(face), 0.0, 0.0) == ClusterRefinement.Decision.KEEP);
        expectTrue(decide(scene, new ClusterEndpoint(face), new ClusterEndpoint(empty), 0.0, 0.0) == ClusterRefinement.Decision.KEEP);
    }

    @Test
    void overlappingClustersAreSplitBeforeTheirErrorCounts() {
        // Arrange: a cluster with itself, and with a triangle of it
        GalerkinTestScene scene = new GalerkinTestScene();
        twoClusters(scene, 2);
        ClusterHierarchy hierarchy = new ClusterHierarchy(scene.getGeometries(), scene.getGeometries().getClusterRoot(), scene.getMeshes());
        final ClusterEndpoint root = new ClusterEndpoint(hierarchy.getRoot());
        final ClusterEndpoint triangle = new ClusterEndpoint(scene.getMeshes().get(0).getRoot(0));
        final double noError = 1.0e30;

        // Act / Assert
        expectTrue(decide(scene, root, root, 0.0, noError) == ClusterRefinement.Decision.SPLIT_RECEIVER);
        expectTrue(decide(scene, root, triangle, 0.0, noError) == ClusterRefinement.Decision.SPLIT_RECEIVER);
        expectTrue(decide(scene, triangle, root, 0.0, noError) == ClusterRefinement.Decision.SPLIT_SOURCE);
        hierarchy.destroy();
    }

    @Test
    void aLinkOfLargeErrorIsSplitAtItsLargerEnd() {
        // Arrange: near clusters, with the form factor varying over the receiver
        GalerkinTestScene scene = new GalerkinTestScene();
        twoClusters(scene, 0.5);
        ClusterHierarchy hierarchy = new ClusterHierarchy(scene.getGeometries(), scene.getGeometries().getClusterRoot(), scene.getMeshes());
        final ClusterEndpoint floors = new ClusterEndpoint(hierarchy.getRoot().getChild(0));
        final ClusterEndpoint ceilings = new ClusterEndpoint(hierarchy.getRoot().getChild(1));
        final ClusterEndpoint triangle = new ClusterEndpoint(scene.getMeshes().get(0).getRoot(0));
        final ClusterEndpoint sourceTriangle = new ClusterEndpoint(scene.getMeshes().get(2).getRoot(0));

        // Act / Assert
        expectTrue(decide(scene, floors, ceilings, 0.0, 1.0e30) == ClusterRefinement.Decision.KEEP);
        expectTrue(decide(scene, floors, ceilings, 0.0, 1.0e-6) == ClusterRefinement.Decision.SPLIT_RECEIVER);
        expectTrue(decide(scene, triangle, ceilings, 0.0, 1.0e-6) == ClusterRefinement.Decision.SPLIT_SOURCE);
        // A triangle under the minimum area is never split
        expectTrue(decide(scene, triangle, ceilings, 10.0, 1.0e-6) == ClusterRefinement.Decision.SPLIT_SOURCE);
        expectTrue(decide(scene, triangle, sourceTriangle, 10.0, 1.0e-9) == ClusterRefinement.Decision.KEEP);
        hierarchy.destroy();
    }

    @Test
    void aLinkOverAShadowBoundaryIsSplitTowardsTriangles() {
        // Arrange: a source polygon on the ceilings and segments of it on the floors
        GalerkinTestScene scene = new GalerkinTestScene();
        twoClusters(scene, 0.5);
        scene.getMeshes().get(2).setSourcePolygonIndex(0);
        scene.getMeshes().get(3).setSourcePolygonIndex(0);
        for ( int i = 0; i < 2; i++ ) {
            PatchMesh mesh = scene.getMeshes().get(i);
            ArrayList<DiscontinuitySegment> segments = new ArrayList<>();
            segments.add(new DiscontinuitySegment(
                mesh.getFrame().toPlane(new Vector3Dd(i + 0.2, 0, 0)), mesh.getFrame().toPlane(new Vector3Dd(i + 0.3, 1, 0)),
                DiscontinuitySegment.Type.VE, 1, 0, 0));
            mesh.getDiscontinuities().setSegments(segments);
            mesh.assignSegmentsToRoots();
        }
        ClusterHierarchy hierarchy = new ClusterHierarchy(scene.getGeometries(), scene.getGeometries().getClusterRoot(), scene.getMeshes());
        hierarchy.markDiscontinuities();
        final ClusterEndpoint floors = new ClusterEndpoint(hierarchy.getRoot().getChild(0));
        final ClusterEndpoint ceilings = new ClusterEndpoint(hierarchy.getRoot().getChild(1));
        final ClusterEndpoint triangle = new ClusterEndpoint(scene.getMeshes().get(0).getRoot(0));
        final ClusterEndpoint sourceTriangle = new ClusterEndpoint(scene.getMeshes().get(2).getRoot(0));

        // Act / Assert: the source first; then the receiver, although it is the smaller one
        expectTrue(decide(scene, floors, ceilings, 0.0, 1.0e-6) == ClusterRefinement.Decision.SPLIT_SOURCE);
        expectTrue(decide(scene, triangle, ceilings, 0.0, 1.0e-6) == ClusterRefinement.Decision.SPLIT_SOURCE);
        expectTrue(decide(scene, floors, sourceTriangle, 0.0, 1.0e-6) == ClusterRefinement.Decision.SPLIT_RECEIVER);
        expectTrue(decide(scene, triangle, sourceTriangle, 0.0, 1.0e-6) == ClusterRefinement.Decision.SPLIT_RECEIVER);
        // Not when the source is on no polygon
        expectTrue(decide(scene, ceilings, floors, 0.0, 1.0e30) == ClusterRefinement.Decision.KEEP);
        expectTrue(decide(scene, sourceTriangle, triangle, 0.0, 1.0e30) == ClusterRefinement.Decision.KEEP);
        hierarchy.destroy();
    }

    @Test
    void theRelinkedLinksAreMergedInOrder() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        twoClusters(scene, 0.5);
        TriangleElement receiver = scene.getMeshes().get(0).getRoot(0);
        TriangleElement source = scene.getMeshes().get(2).getRoot(0);
        ClusterNode node = new ClusterNode(scene.getMeshes().get(3));
        node.finish();
        WorkerScratch scratch = new WorkerScratch(scene.getVisibility());
        final ClusterLink kept = new ClusterLink(
            new ClusterPair(new ClusterEndpoint(node), new ClusterEndpoint(receiver)), scene.getVisibility(), scratch, EPSILON);
        final ClusterLink added = new ClusterLink(
            new ClusterPair(new ClusterEndpoint(receiver), new ClusterEndpoint(node)), scene.getVisibility(), scratch, EPSILON);
        TriangleLink triangleLink = new TriangleLink(receiver, source, 0.2, 0.1, 0.3, 0.2, ShadowRegions.Visibility.VISIBLE);
        ClusterRelinkResult result = new ClusterRelinkResult();
        ClusterRelinkResult dropped = new ClusterRelinkResult();
        ArrayList<ClusterLink> output = new ArrayList<>();
        final ClusterLink blank = new ClusterLink();

        // Act: what is not merged is released with its result
        result.addCluster(added);
        result.addTriangle(triangleLink);
        result.keep(kept);
        result.mergeInto(output);
        dropped.addTriangle(new TriangleLink(receiver, source, 0.2, 0.1, 0.3, 0.2, ShadowRegions.Visibility.VISIBLE));

        // Assert
        expectEq(2, output.size());
        expectTrue(output.get(0).getPair().getReceiver().getCluster() == node);
        expectTrue(output.get(1).getPair().getSource().getCluster() == node);
        expectEq(1, receiver.getNumberOfLinks());
        expectTrue(receiver.getLink(0) == triangleLink);
        expectDoubleEq(0.0, blank.getTransport().getFormFactor());
    }
}
