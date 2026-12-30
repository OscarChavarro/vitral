package vsdk.toolkit.environment.geometry.spatialIndex;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialIndexTestSupport.Answer;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialIndexTestSupport.ClusteredScene;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialIndexTestSupport.Scene;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialIndexTestSupport.Sequence;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectGe;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectLe;
import static vsdk.toolkit.GTestAssertions.expectLt;
import static vsdk.toolkit.GTestAssertions.expectTrue;
import static vsdk.toolkit.environment.geometry.spatialIndex.SpatialIndexTestSupport.ask;
import static vsdk.toolkit.environment.geometry.spatialIndex.SpatialIndexTestSupport.randomRay;
import static vsdk.toolkit.environment.geometry.spatialIndex.SpatialIndexTestSupport.unionBox;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/spatialIndex/GridSpatialIndexTest.cpp`;
each test method has the name of its cpp test.
*/
class GridSpatialIndexTest
{
    @Test
    void BuildsTheGridsAsRenderPark()
    {
        // 1. Arrange
        final ClusteredScene clustered = new ClusteredScene(31);
        final int count = clustered.getScene().size();

        // Action
        final GridSpatialIndex grid = new GridSpatialIndex(clustered.getTree());

        // Assert
        // floor(count^(1/3) + 1) cells along each axis at the top level
        expectEq((int)(Math.floor(Math.pow((double)count, 0.33333) + 1.0)), grid.getResolution(0));
        // The clusters of 15 triangles fit in a top level cell: sub grids
        expectGt(grid.getNumberOfGrids(), 1);
        for ( int g = 1; g < grid.getNumberOfGrids(); g++ ) {
            expectEq((int)(Math.floor(Math.pow(15.0, 0.33333) + 1.0)), grid.getResolution(g));
        }
        // One mailbox entry per item, fewer items than primitives (group items)
        expectEq(grid.getNumberOfItems(), grid.getWorkspaceSize());
        expectEq(count, grid.getNumberOfPrimitives());
    }

    @Test
    void ClosestHitAgreesWithTheLinearReference()
    {
        // 1. Arrange
        final ClusteredScene clustered = new ClusteredScene(37);
        final Scene scene = clustered.getScene();
        final LinearSpatialIndex linear = new LinearSpatialIndex(scene.size());
        final GridSpatialIndex grid = new GridSpatialIndex(clustered.getTree());
        SpatialIndexWorkspace linearWorkspace = new SpatialIndexWorkspace(linear.getWorkspaceSize());
        SpatialIndexWorkspace gridWorkspace = new SpatialIndexWorkspace(grid.getWorkspaceSize());
        Sequence s = new Sequence(41);
        int hits = 0;

        // Action / Assert
        for ( int i = 0; i < 3000; i++ ) {
            final Vector3Dd[] ray = randomRay(s);
            final Answer a = ask(linear, scene, ray[0], ray[1], 0.0, 1e30, SpatialQueryMode.CLOSEST_HIT, linearWorkspace);
            final Answer b = ask(grid, scene, ray[0], ray[1], 0.0, 1e30, SpatialQueryMode.CLOSEST_HIT, gridWorkspace);
            expectEq(a.hit, b.hit, "ray " + i);
            if ( a.hit ) {
                hits++;
                expectEq(a.primitive, b.primitive, "ray " + i);
                expectEq(a.parameter, b.parameter, "ray " + i);
            }
        }

        // Assert
        expectGt(hits, 300);
        expectLt(gridWorkspace.getPrimitiveTests(), linearWorkspace.getPrimitiveTests() / 4);
        expectGt(gridWorkspace.getNodeVisits(), 0);
    }

    @Test
    void AnyHitAgreesOnVisibility()
    {
        // 1. Arrange
        final ClusteredScene clustered = new ClusteredScene(43);
        final Scene scene = clustered.getScene();
        final LinearSpatialIndex linear = new LinearSpatialIndex(scene.size());
        final GridSpatialIndex grid = new GridSpatialIndex(clustered.getTree());
        SpatialIndexWorkspace linearWorkspace = new SpatialIndexWorkspace();
        SpatialIndexWorkspace gridWorkspace = new SpatialIndexWorkspace(grid.getWorkspaceSize());
        Sequence s = new Sequence(47);
        int blocked = 0;

        // Action / Assert
        for ( int i = 0; i < 3000; i++ ) {
            final Vector3Dd[] ray = randomRay(s);
            final Answer a = ask(linear, scene, ray[0], ray[1], 1e-3, 1.0, SpatialQueryMode.ANY_HIT, linearWorkspace);
            final Answer b = ask(grid, scene, ray[0], ray[1], 1e-3, 1.0, SpatialQueryMode.ANY_HIT, gridWorkspace);
            expectEq(a.hit, b.hit, "ray " + i);
            if ( b.hit ) {
                blocked++;
                expectGe(b.parameter, 1e-3);
                expectLe(b.parameter, 1.0);
            }
        }

        // Assert
        expectGt(blocked, 100);
    }

    @Test
    void IntervalEndsAndExclusionsAreTheTestsOnes()
    {
        // 1. Arrange
        // Two parallel triangles crossing the whole scene, in one group that does
        // not fit in a cell, so that they are items of their own
        Scene scene = new Scene();
        scene.add(new Vector3Dd(-1, -1, 1), new Vector3Dd(1, -1, 1), new Vector3Dd(0, 1, 1));  // t = 1
        scene.add(new Vector3Dd(-1, -1, 3), new Vector3Dd(1, -1, 3), new Vector3Dd(0, 1, 3));  // t = 3
        double[] box = new double[6];
        unionBox(scene, 0, 1, box);
        SpatialGroupTree tree = new SpatialGroupTree(scene.getBoxes(), box);
        tree.addPrimitive(0, 0);
        tree.addPrimitive(0, 1);
        final GridSpatialIndex grid = new GridSpatialIndex(tree);
        SpatialIndexWorkspace workspace = new SpatialIndexWorkspace(grid.getWorkspaceSize());
        final Vector3Dd origin = new Vector3Dd(0, 0, 0);
        final Vector3Dd up = new Vector3Dd(0, 0, 1);

        // Action
        Answer a = ask(grid, scene, origin, up, 1.5, 10.0, SpatialQueryMode.CLOSEST_HIT, workspace);

        // Assert
        expectTrue(a.hit);
        expectEq(1, a.primitive);

        // Action
        a = ask(grid, scene, origin, up, 1.0, 10.0, SpatialQueryMode.CLOSEST_HIT, workspace);

        // Assert
        expectEq(0, a.primitive);

        // Action
        a = ask(grid, scene, origin, up, 1.5, 3.0, SpatialQueryMode.ANY_HIT, workspace);

        // Assert
        expectEq(1, a.primitive);

        // Action
        a = ask(grid, scene, origin, up, 1.5, 2.999, SpatialQueryMode.ANY_HIT, workspace);

        // Assert
        expectFalse(a.hit);

        // Action
        // An excluded face does not hide the one behind
        a = ask(grid, scene, origin, up, 0.0, 10.0, SpatialQueryMode.ANY_HIT, workspace, 0);

        // Assert
        expectEq(1, a.primitive);

        // Action
        // A ray starting inside the scene box, along an axis
        a = ask(grid, scene, new Vector3Dd(0.1, 0.0, 2.0), new Vector3Dd(0, 0, -1), 0.0, 10.0, SpatialQueryMode.CLOSEST_HIT, workspace);

        // Assert
        expectTrue(a.hit);
        expectEq(0, a.primitive);
    }

    @Test
    void EmptyTree()
    {
        // 1. Arrange
        final Scene scene = new Scene();
        final double[] box = {0, 0, 0, 1, 1, 1};
        final SpatialGroupTree tree = new SpatialGroupTree(scene.getBoxes(), box);
        final GridSpatialIndex grid = new GridSpatialIndex(tree);
        SpatialIndexWorkspace workspace = new SpatialIndexWorkspace(grid.getWorkspaceSize());

        // Action
        final Answer answer =
            ask(grid, scene, new Vector3Dd(0, 0, -1), new Vector3Dd(0, 0, 1), 0.0, 10.0, SpatialQueryMode.CLOSEST_HIT, workspace);

        // Assert
        expectFalse(answer.hit);
        expectEq(0, workspace.getPrimitiveTests());
    }

    @Test
    void ConcurrentQueriesEqualSequentialOnes() throws InterruptedException
    {
        // 1. Arrange
        final ClusteredScene clustered = new ClusteredScene(53);
        final Scene scene = clustered.getScene();
        final GridSpatialIndex grid = new GridSpatialIndex(clustered.getTree());
        final int numberOfRays = 4000;
        final ArrayList<Vector3Dd> origins = new ArrayList<>();
        final ArrayList<Vector3Dd> directions = new ArrayList<>();
        Sequence s = new Sequence(59);
        for ( int i = 0; i < numberOfRays; i++ ) {
            final Vector3Dd[] ray = randomRay(s);
            origins.add(ray[0]);
            directions.add(ray[1]);
        }
        final Answer[] sequential = new Answer[numberOfRays];
        SpatialIndexWorkspace sequentialWorkspace = new SpatialIndexWorkspace(grid.getWorkspaceSize());
        for ( int i = 0; i < numberOfRays; i++ ) {
            final SpatialQueryMode mode = i % 2 == 0 ? SpatialQueryMode.CLOSEST_HIT : SpatialQueryMode.ANY_HIT;
            sequential[i] = ask(grid, scene, origins.get(i), directions.get(i), 0.0, i % 2 == 0 ? 1e30 : 1.0, mode, sequentialWorkspace);
        }
        final int numberOfWorkers = 4;
        final Answer[] concurrent = new Answer[numberOfRays];
        final ArrayList<Thread> workers = new ArrayList<>();

        // Action
        for ( int w = 0; w < numberOfWorkers; w++ ) {
            final int worker = w;
            workers.add(new Thread(() -> {
                SpatialIndexWorkspace workspace = new SpatialIndexWorkspace(grid.getWorkspaceSize());
                for ( int i = worker; i < numberOfRays; i += numberOfWorkers ) {
                    final SpatialQueryMode mode = i % 2 == 0 ? SpatialQueryMode.CLOSEST_HIT : SpatialQueryMode.ANY_HIT;
                    concurrent[i] = ask(grid, scene, origins.get(i), directions.get(i), 0.0, i % 2 == 0 ? 1e30 : 1.0, mode, workspace);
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
