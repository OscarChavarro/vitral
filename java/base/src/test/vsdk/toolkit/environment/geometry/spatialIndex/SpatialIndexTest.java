package vsdk.toolkit.environment.geometry.spatialIndex;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.statistics.RaytraceStatistics;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialIndexTestSupport.Answer;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialIndexTestSupport.Scene;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialIndexTestSupport.Sequence;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectGe;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectLe;
import static vsdk.toolkit.GTestAssertions.expectLt;
import static vsdk.toolkit.GTestAssertions.expectTrue;
import static vsdk.toolkit.environment.geometry.spatialIndex.SpatialIndexTestSupport.ask;
import static vsdk.toolkit.environment.geometry.spatialIndex.SpatialIndexTestSupport.randomRay;
import static vsdk.toolkit.environment.geometry.spatialIndex.SpatialIndexTestSupport.randomTriangles;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndexTest.cpp`;
each test method has the name of its cpp test.
*/
class SpatialIndexTest
{
    @Test
    void ClosestHitAgreesWithTheLinearReference()
    {
        // 1. Arrange
        final Scene scene = randomTriangles(400, 7);
        final LinearSpatialIndex linear = new LinearSpatialIndex(scene.size());
        final BinnedSahSpatialIndex binned = new BinnedSahSpatialIndex(scene.getBoxes(), new ArrayList<>());
        SpatialIndexWorkspace linearWorkspace = new SpatialIndexWorkspace(linear.getWorkspaceSize());
        SpatialIndexWorkspace binnedWorkspace = new SpatialIndexWorkspace(binned.getWorkspaceSize());
        Sequence s = new Sequence(11);
        int hits = 0;

        // Action / Assert
        for ( int i = 0; i < 2000; i++ ) {
            final Vector3Dd[] ray = randomRay(s);
            final Answer a = ask(linear, scene, ray[0], ray[1], 0.0, 1e30, SpatialQueryMode.CLOSEST_HIT, linearWorkspace);
            final Answer b = ask(binned, scene, ray[0], ray[1], 0.0, 1e30, SpatialQueryMode.CLOSEST_HIT, binnedWorkspace);
            expectEq(a.hit, b.hit, "ray " + i);
            if ( a.hit ) {
                hits++;
                expectEq(a.primitive, b.primitive, "ray " + i);
                expectEq(a.parameter, b.parameter, "ray " + i);
            }
        }

        // Assert
        expectGt(hits, 100);
        // The hierarchy pruned: far fewer exact tests than brute force
        expectLt(binnedWorkspace.getPrimitiveTests(), linearWorkspace.getPrimitiveTests() / 4);
        expectGt(binnedWorkspace.getNodeVisits(), 0);
        expectEq(0, linearWorkspace.getNodeVisits());
    }

    @Test
    void AnyHitAgreesOnVisibility()
    {
        // 1. Arrange
        final Scene scene = randomTriangles(400, 3);
        final LinearSpatialIndex linear = new LinearSpatialIndex(scene.size());
        final BinnedSahSpatialIndex binned = new BinnedSahSpatialIndex(scene.getBoxes(), new ArrayList<>());
        SpatialIndexWorkspace workspace = new SpatialIndexWorkspace();
        Sequence s = new Sequence(5);

        for ( int i = 0; i < 2000; i++ ) {
            final Vector3Dd[] ray = randomRay(s);

            // Action
            // A segment: visibility between two points, as a shadow ray
            final Answer a = ask(linear, scene, ray[0], ray[1], 1e-3, 1.0, SpatialQueryMode.ANY_HIT, workspace);
            final Answer b = ask(binned, scene, ray[0], ray[1], 1e-3, 1.0, SpatialQueryMode.ANY_HIT, workspace);

            // Assert
            expectEq(a.hit, b.hit, "ray " + i);
            if ( b.hit ) {
                // Any accepted blocker lies in the interval
                expectGe(b.parameter, 1e-3);
                expectLe(b.parameter, 1.0);
            }
        }
    }

    @Test
    void AnyHitStopsAtTheFirstAcceptedBlocker()
    {
        // 1. Arrange
        // A stack of parallel squares (two triangles each) along the ray
        Scene scene = new Scene();
        for ( int k = 0; k < 10; k++ ) {
            final double z = (double)(k + 1);
            scene.add(new Vector3Dd(-1, -1, z), new Vector3Dd(1, -1, z), new Vector3Dd(1, 1, z));
            scene.add(new Vector3Dd(-1, -1, z), new Vector3Dd(1, 1, z), new Vector3Dd(-1, 1, z));
        }
        final LinearSpatialIndex linear = new LinearSpatialIndex(scene.size());
        SpatialIndexWorkspace workspace = new SpatialIndexWorkspace();

        // Action
        final Answer any = ask(linear, scene, new Vector3Dd(0.1, 0.2, 0), new Vector3Dd(0, 0, 1), 0.0, 100.0, SpatialQueryMode.ANY_HIT, workspace);

        // Assert
        expectTrue(any.hit);

        // Action
        final long anyTests = workspace.getPrimitiveTests();
        workspace.clearCounters();
        final Answer closest = ask(linear, scene, new Vector3Dd(0.1, 0.2, 0), new Vector3Dd(0, 0, 1), 0.0, 100.0, SpatialQueryMode.CLOSEST_HIT, workspace);

        // Assert
        expectTrue(closest.hit);
        expectDoubleEq(1.0, closest.parameter);
        expectLt(anyTests, workspace.getPrimitiveTests());
    }

    @Test
    void MinimumAndMaximumParametersAreInclusiveAndApplied()
    {
        // 1. Arrange
        Scene scene = new Scene();
        scene.add(new Vector3Dd(-1, -1, 1), new Vector3Dd(1, -1, 1), new Vector3Dd(0, 1, 1));  // t = 1
        scene.add(new Vector3Dd(-1, -1, 3), new Vector3Dd(1, -1, 3), new Vector3Dd(0, 1, 3));  // t = 3
        final BinnedSahSpatialIndex binned = new BinnedSahSpatialIndex(scene.getBoxes(), new ArrayList<>());
        SpatialIndexWorkspace workspace = new SpatialIndexWorkspace();
        final Vector3Dd origin = new Vector3Dd(0, 0, 0);
        final Vector3Dd up = new Vector3Dd(0, 0, 1);

        // Action
        // A blocker closer than the minimum is not accepted; the next one is
        Answer a = ask(binned, scene, origin, up, 1.5, 10.0, SpatialQueryMode.CLOSEST_HIT, workspace);

        // Assert
        expectTrue(a.hit);
        expectEq(1, a.primitive);

        // Action
        // Inclusive ends
        a = ask(binned, scene, origin, up, 1.0, 10.0, SpatialQueryMode.CLOSEST_HIT, workspace);

        // Assert
        expectEq(0, a.primitive);

        // Action
        a = ask(binned, scene, origin, up, 1.5, 3.0, SpatialQueryMode.ANY_HIT, workspace);

        // Assert
        expectEq(1, a.primitive);

        // Action
        // A blocker just beyond the end
        a = ask(binned, scene, origin, up, 1.5, 2.999, SpatialQueryMode.ANY_HIT, workspace);

        // Assert
        expectFalse(a.hit);
    }

    @Test
    void ExcludedPrimitiveDoesNotHideTheOneBehind()
    {
        // 1. Arrange
        Scene scene = new Scene();
        scene.add(new Vector3Dd(-1, -1, 1), new Vector3Dd(1, -1, 1), new Vector3Dd(0, 1, 1));
        scene.add(new Vector3Dd(-1, -1, 2), new Vector3Dd(1, -1, 2), new Vector3Dd(0, 1, 2));
        final LinearSpatialIndex linear = new LinearSpatialIndex(scene.size());
        final BinnedSahSpatialIndex binned = new BinnedSahSpatialIndex(scene.getBoxes(), new ArrayList<>());
        SpatialIndexWorkspace workspace = new SpatialIndexWorkspace();

        for ( int m = 0; m < 2; m++ ) {
            final SpatialQueryMode mode = m == 0 ? SpatialQueryMode.CLOSEST_HIT : SpatialQueryMode.ANY_HIT;

            // Action
            final Answer a = ask(linear, scene, new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1), 0.0, 10.0, mode, workspace, 0);
            final Answer b = ask(binned, scene, new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1), 0.0, 10.0, mode, workspace, 0);

            // Assert
            expectEq(1, a.primitive);
            expectEq(1, b.primitive);
        }
    }

    @Test
    void EqualParameterTiesFollowTheTestRule()
    {
        // 1. Arrange
        // Two triangles sharing an edge: a ray through the edge hits both at t = 1
        Scene scene = new Scene();
        scene.add(new Vector3Dd(-1, -1, 1), new Vector3Dd(1, -1, 1), new Vector3Dd(0, 1, 1));
        scene.add(new Vector3Dd(-1, -1, 1), new Vector3Dd(0, 1, 1), new Vector3Dd(-2, 1, 1));
        final LinearSpatialIndex linear = new LinearSpatialIndex(scene.size());
        final BinnedSahSpatialIndex binned = new BinnedSahSpatialIndex(scene.getBoxes(), new ArrayList<>(), 1);
        SpatialIndexWorkspace workspace = new SpatialIndexWorkspace();
        final Vector3Dd origin = new Vector3Dd(-0.5, 0.0, 0.0);

        // Action
        final Answer a = ask(linear, scene, origin, new Vector3Dd(0, 0, 1), 0.0, 10.0, SpatialQueryMode.CLOSEST_HIT, workspace);
        final Answer b = ask(binned, scene, origin, new Vector3Dd(0, 0, 1), 0.0, 10.0, SpatialQueryMode.CLOSEST_HIT, workspace);

        // Assert
        expectTrue(a.hit);
        expectTrue(b.hit);
        expectEq(a.primitive, b.primitive);
        expectEq(a.parameter, b.parameter);
    }

    @Test
    void UnboundedPrimitivesAreAlwaysTested()
    {
        // 1. Arrange
        Scene scene = new Scene();
        scene.add(new Vector3Dd(-1, -1, 5), new Vector3Dd(1, -1, 5), new Vector3Dd(0, 1, 5));
        scene.add(new Vector3Dd(-100, -100, 2), new Vector3Dd(100, -100, 2), new Vector3Dd(0, 100, 2));
        ArrayList<Integer> unboundedPrimitives = new ArrayList<>();
        unboundedPrimitives.add(1);
        // Primitive 1 is unbounded: its box (which would contain it) is ignored
        final BinnedSahSpatialIndex binned = new BinnedSahSpatialIndex(scene.getBoxes(), unboundedPrimitives);
        SpatialIndexWorkspace workspace = new SpatialIndexWorkspace();

        // Action
        final Answer a = ask(binned, scene, new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1), 0.0, 10.0, SpatialQueryMode.CLOSEST_HIT, workspace);

        // Assert
        expectTrue(a.hit);
        expectEq(1, a.primitive);
        expectDoubleEq(2.0, a.parameter);
        // The hierarchy has only the other primitive, so that none is tested twice
        expectEq(1, binned.getHierarchy().getPrimitiveOrder().length);
        expectEq(0, binned.getHierarchy().getPrimitiveOrder()[0]);
    }

    @Test
    void EmptyIndex()
    {
        // 1. Arrange
        final Scene scene = new Scene();
        final LinearSpatialIndex linear = new LinearSpatialIndex(0);
        final BinnedSahSpatialIndex binned = new BinnedSahSpatialIndex(scene.getBoxes(), new ArrayList<>());
        SpatialIndexWorkspace workspace = new SpatialIndexWorkspace();

        // Action
        final Answer linearAnswer =
            ask(linear, scene, new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1), 0.0, 10.0, SpatialQueryMode.CLOSEST_HIT, workspace);
        final Answer binnedAnswer =
            ask(binned, scene, new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1), 0.0, 10.0, SpatialQueryMode.ANY_HIT, workspace);

        // Assert
        expectFalse(linearAnswer.hit);
        expectFalse(binnedAnswer.hit);
        expectEq(0, workspace.getPrimitiveTests());
    }

    @Test
    void QueriesWriteNoStaticStatistics()
    {
        // 1. Arrange
        final Scene scene = randomTriangles(100, 13);
        final BinnedSahSpatialIndex binned = new BinnedSahSpatialIndex(scene.getBoxes(), new ArrayList<>());
        SpatialIndexWorkspace workspace = new SpatialIndexWorkspace();
        final long before = RaytraceStatistics.getInstanceLevelTraversals();
        Sequence s = new Sequence(17);

        // Action
        for ( int i = 0; i < 100; i++ ) {
            final Vector3Dd[] ray = randomRay(s);
            ask(binned, scene, ray[0], ray[1], 0.0, 1e30, SpatialQueryMode.CLOSEST_HIT, workspace);
        }

        // Assert
        expectEq(before, RaytraceStatistics.getInstanceLevelTraversals());
        expectGt(workspace.getNodeVisits(), 0);
    }

    @Test
    void WorkspaceMailboxReportsEachPrimitiveOncePerQuery()
    {
        // 1. Arrange
        SpatialIndexWorkspace workspace = new SpatialIndexWorkspace(3);
        workspace.beginMailboxQuery();

        // Action
        final boolean firstVisitAccepted = workspace.firstVisit(2);
        final boolean secondVisitAccepted = workspace.firstVisit(2);
        final boolean thirdVisitAccepted = workspace.firstVisit(0);
        workspace.beginMailboxQuery();
        final boolean fourthVisitAccepted = workspace.firstVisit(2);

        // Assert
        expectTrue(firstVisitAccepted);
        expectFalse(secondVisitAccepted);
        expectTrue(thirdVisitAccepted);
        expectTrue(fourthVisitAccepted);
    }

    @Test
    void ConcurrentQueriesEqualSequentialOnes() throws InterruptedException
    {
        // 1. Arrange
        final Scene scene = randomTriangles(300, 23);
        final BinnedSahSpatialIndex binned = new BinnedSahSpatialIndex(scene.getBoxes(), new ArrayList<>());
        final int numberOfRays = 4000;
        final ArrayList<Vector3Dd> origins = new ArrayList<>();
        final ArrayList<Vector3Dd> directions = new ArrayList<>();
        Sequence s = new Sequence(29);
        for ( int i = 0; i < numberOfRays; i++ ) {
            final Vector3Dd[] ray = randomRay(s);
            origins.add(ray[0]);
            directions.add(ray[1]);
        }

        final Answer[] sequential = new Answer[numberOfRays];
        SpatialIndexWorkspace sequentialWorkspace = new SpatialIndexWorkspace();
        for ( int i = 0; i < numberOfRays; i++ ) {
            sequential[i] = ask(binned, scene, origins.get(i), directions.get(i), 0.0, 1e30, SpatialQueryMode.CLOSEST_HIT, sequentialWorkspace);
        }

        // One shared index, one workspace and one test per worker
        final int numberOfWorkers = 4;
        final Answer[] concurrent = new Answer[numberOfRays];
        final ArrayList<Thread> workers = new ArrayList<>();

        // Action
        for ( int w = 0; w < numberOfWorkers; w++ ) {
            final int worker = w;
            workers.add(new Thread(() -> {
                SpatialIndexWorkspace workspace = new SpatialIndexWorkspace(binned.getWorkspaceSize());
                for ( int i = worker; i < numberOfRays; i += numberOfWorkers ) {
                    concurrent[i] = ask(binned, scene, origins.get(i), directions.get(i), 0.0, 1e30, SpatialQueryMode.CLOSEST_HIT, workspace);
                }
            }));
            workers.get(w).start();
        }

        // Assert
        for ( int w = 0; w < numberOfWorkers; w++ ) {
            workers.get(w).join();
        }
        for ( int i = 0; i < numberOfRays; i++ ) {
            expectEq(sequential[i].hit, concurrent[i].hit, "ray " + i);
            expectEq(sequential[i].primitive, concurrent[i].primitive, "ray " + i);
            expectEq(sequential[i].parameter, concurrent[i].parameter, "ray " + i);
        }
    }
}
