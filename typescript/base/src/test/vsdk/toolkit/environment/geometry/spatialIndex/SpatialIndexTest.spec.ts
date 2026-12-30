// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndexTest.cpp
import { describe, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { RaytraceStatistics } from "vsdk/toolkit/mathCore/statistics/RaytraceStatistics.js";
import { BinnedSahSpatialIndex } from "vsdk/toolkit/environment/geometry/spatialIndex/BinnedSahSpatialIndex.js";
import { LinearSpatialIndex } from "vsdk/toolkit/environment/geometry/spatialIndex/LinearSpatialIndex.js";
import { SpatialIndexWorkspace } from "vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndexWorkspace.js";
import { SpatialQueryMode } from "vsdk/toolkit/environment/geometry/spatialIndex/SpatialQueryMode.js";
import {
    expectDoubleEq,
    expectEq,
    expectFalse,
    expectGe,
    expectGt,
    expectLe,
    expectLt,
    expectTrue,
} from "../../../GTestAssertions.js";
import { Sequence, Scene, Answer, ask, randomRay, runWorkers } from "./SpatialIndexTestSupport.js";

function randomTriangles(count: number, seed: number): Scene {
    const scene = new Scene();
    const s = new Sequence(seed);
    for (let i = 0; i < count; i++) {
        const cx = 10.0 * s.next();
        const cy = 10.0 * s.next();
        const cz = 10.0 * s.next();
        const a = new Vector3Dd(cx, cy, cz);
        const b = new Vector3Dd(cx + s.next(), cy + 0.2 * s.next(), cz + 0.5 * s.next());
        const c = new Vector3Dd(cx + 0.3 * s.next(), cy + s.next(), cz + 0.4 * s.next());
        scene.add(a, b, c);
    }
    return scene;
}

describe("SpatialIndexTest", () => {
    it("ClosestHitAgreesWithTheLinearReference", () => {
        // 1. Arrange
        const scene = randomTriangles(400, 7);
        const linear = new LinearSpatialIndex(scene.size());
        const binned = new BinnedSahSpatialIndex(scene.getBoxes(), new ArrayList<number>());
        const linearWorkspace = new SpatialIndexWorkspace(linear.getWorkspaceSize());
        const binnedWorkspace = new SpatialIndexWorkspace(binned.getWorkspaceSize());
        const s = new Sequence(11);
        let hits = 0;

        for (let i = 0; i < 2000; i++) {
            const [origin, direction] = randomRay(s);

            // Action
            const a = ask(linear, scene, origin, direction, 0.0, 1e30, SpatialQueryMode.CLOSEST_HIT, linearWorkspace);
            const b = ask(binned, scene, origin, direction, 0.0, 1e30, SpatialQueryMode.CLOSEST_HIT, binnedWorkspace);

            // Assert
            expectEq(a.hit, b.hit, "ray " + i);
            if (a.hit) {
                hits++;
                expectEq(a.primitive, b.primitive, "ray " + i);
                expectEq(a.parameter, b.parameter, "ray " + i);
            }
        }

        // Assert
        expectGt(hits, 100);
        // The hierarchy pruned: far fewer exact tests than brute force
        expectLt(binnedWorkspace.getPrimitiveTests(), Math.trunc(linearWorkspace.getPrimitiveTests() / 4));
        expectGt(binnedWorkspace.getNodeVisits(), 0);
        expectEq(0, linearWorkspace.getNodeVisits());
    });

    it("AnyHitAgreesOnVisibility", () => {
        // 1. Arrange
        const scene = randomTriangles(400, 3);
        const linear = new LinearSpatialIndex(scene.size());
        const binned = new BinnedSahSpatialIndex(scene.getBoxes(), new ArrayList<number>());
        const workspace = new SpatialIndexWorkspace();
        const s = new Sequence(5);

        for (let i = 0; i < 2000; i++) {
            const [origin, direction] = randomRay(s);

            // Action
            // A segment: visibility between two points, as a shadow ray
            const a = ask(linear, scene, origin, direction, 1e-3, 1.0, SpatialQueryMode.ANY_HIT, workspace);
            const b = ask(binned, scene, origin, direction, 1e-3, 1.0, SpatialQueryMode.ANY_HIT, workspace);

            // Assert
            expectEq(a.hit, b.hit, "ray " + i);
            if (b.hit) {
                // Any accepted blocker lies in the interval
                expectGe(b.parameter, 1e-3);
                expectLe(b.parameter, 1.0);
            }
        }
    });

    it("AnyHitStopsAtTheFirstAcceptedBlocker", () => {
        // 1. Arrange
        // A stack of parallel squares (two triangles each) along the ray
        const scene = new Scene();
        for (let k = 0; k < 10; k++) {
            const z = k + 1;
            scene.add(new Vector3Dd(-1, -1, z), new Vector3Dd(1, -1, z), new Vector3Dd(1, 1, z));
            scene.add(new Vector3Dd(-1, -1, z), new Vector3Dd(1, 1, z), new Vector3Dd(-1, 1, z));
        }
        const linear = new LinearSpatialIndex(scene.size());
        const workspace = new SpatialIndexWorkspace();

        // Action
        const any = ask(
            linear,
            scene,
            new Vector3Dd(0.1, 0.2, 0),
            new Vector3Dd(0, 0, 1),
            0.0,
            100.0,
            SpatialQueryMode.ANY_HIT,
            workspace,
        );

        // Assert
        const anyTests = workspace.getPrimitiveTests();
        expectTrue(any.hit);

        // Action
        workspace.clearCounters();
        const closest = ask(
            linear,
            scene,
            new Vector3Dd(0.1, 0.2, 0),
            new Vector3Dd(0, 0, 1),
            0.0,
            100.0,
            SpatialQueryMode.CLOSEST_HIT,
            workspace,
        );

        // Assert
        expectTrue(closest.hit);
        expectDoubleEq(1.0, closest.parameter);
        expectLt(anyTests, workspace.getPrimitiveTests());
    });

    it("MinimumAndMaximumParametersAreInclusiveAndApplied", () => {
        // 1. Arrange
        const scene = new Scene();
        scene.add(new Vector3Dd(-1, -1, 1), new Vector3Dd(1, -1, 1), new Vector3Dd(0, 1, 1)); // t = 1
        scene.add(new Vector3Dd(-1, -1, 3), new Vector3Dd(1, -1, 3), new Vector3Dd(0, 1, 3)); // t = 3
        const binned = new BinnedSahSpatialIndex(scene.getBoxes(), new ArrayList<number>());
        const workspace = new SpatialIndexWorkspace();
        const origin = new Vector3Dd(0, 0, 0);
        const up = new Vector3Dd(0, 0, 1);

        // Action
        // A blocker closer than the minimum is not accepted; the next one is
        let a = ask(binned, scene, origin, up, 1.5, 10.0, SpatialQueryMode.CLOSEST_HIT, workspace);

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
    });

    it("ExcludedPrimitiveDoesNotHideTheOneBehind", () => {
        // 1. Arrange
        const scene = new Scene();
        scene.add(new Vector3Dd(-1, -1, 1), new Vector3Dd(1, -1, 1), new Vector3Dd(0, 1, 1));
        scene.add(new Vector3Dd(-1, -1, 2), new Vector3Dd(1, -1, 2), new Vector3Dd(0, 1, 2));
        const linear = new LinearSpatialIndex(scene.size());
        const binned = new BinnedSahSpatialIndex(scene.getBoxes(), new ArrayList<number>());
        const workspace = new SpatialIndexWorkspace();

        for (let m = 0; m < 2; m++) {
            const mode = m === 0 ? SpatialQueryMode.CLOSEST_HIT : SpatialQueryMode.ANY_HIT;

            // Action
            const a = ask(linear, scene, new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1), 0.0, 10.0, mode, workspace, 0);
            const b = ask(binned, scene, new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1), 0.0, 10.0, mode, workspace, 0);

            // Assert
            expectEq(1, a.primitive);
            expectEq(1, b.primitive);
        }
    });

    it("EqualParameterTiesFollowTheTestRule", () => {
        // 1. Arrange
        // Two triangles sharing an edge: a ray through the edge hits both at t = 1
        const scene = new Scene();
        scene.add(new Vector3Dd(-1, -1, 1), new Vector3Dd(1, -1, 1), new Vector3Dd(0, 1, 1));
        scene.add(new Vector3Dd(-1, -1, 1), new Vector3Dd(0, 1, 1), new Vector3Dd(-2, 1, 1));
        const linear = new LinearSpatialIndex(scene.size());
        const binned = new BinnedSahSpatialIndex(scene.getBoxes(), new ArrayList<number>(), 1);
        const workspace = new SpatialIndexWorkspace();
        const origin = new Vector3Dd(-0.5, 0.0, 0.0);

        // Action
        const a = ask(
            linear,
            scene,
            origin,
            new Vector3Dd(0, 0, 1),
            0.0,
            10.0,
            SpatialQueryMode.CLOSEST_HIT,
            workspace,
        );
        const b = ask(
            binned,
            scene,
            origin,
            new Vector3Dd(0, 0, 1),
            0.0,
            10.0,
            SpatialQueryMode.CLOSEST_HIT,
            workspace,
        );

        // Assert
        expectTrue(a.hit);
        expectTrue(b.hit);
        expectEq(a.primitive, b.primitive);
        expectEq(a.parameter, b.parameter);
    });

    it("UnboundedPrimitivesAreAlwaysTested", () => {
        // 1. Arrange
        const scene = new Scene();
        scene.add(new Vector3Dd(-1, -1, 5), new Vector3Dd(1, -1, 5), new Vector3Dd(0, 1, 5));
        scene.add(new Vector3Dd(-100, -100, 2), new Vector3Dd(100, -100, 2), new Vector3Dd(0, 100, 2));
        const unboundedPrimitives = new ArrayList<number>();
        unboundedPrimitives.add(1);
        // Primitive 1 is unbounded: its box (which would contain it) is ignored
        const binned = new BinnedSahSpatialIndex(scene.getBoxes(), unboundedPrimitives);
        const workspace = new SpatialIndexWorkspace();

        // Action
        const a = ask(
            binned,
            scene,
            new Vector3Dd(0, 0, 0),
            new Vector3Dd(0, 0, 1),
            0.0,
            10.0,
            SpatialQueryMode.CLOSEST_HIT,
            workspace,
        );

        // Assert
        expectTrue(a.hit);
        expectEq(1, a.primitive);
        expectDoubleEq(2.0, a.parameter);
        // The hierarchy has only the other primitive, so that none is tested twice
        expectEq(1, binned.getHierarchy().getPrimitiveOrder().length);
        expectEq(0, binned.getHierarchy().getPrimitiveOrder()[0]);
    });

    it("EmptyIndex", () => {
        // 1. Arrange
        const scene = new Scene();
        const linear = new LinearSpatialIndex(0);
        const binned = new BinnedSahSpatialIndex(scene.getBoxes(), new ArrayList<number>());
        const workspace = new SpatialIndexWorkspace();

        // Action
        const linearAnswer = ask(
            linear,
            scene,
            new Vector3Dd(0, 0, 0),
            new Vector3Dd(0, 0, 1),
            0.0,
            10.0,
            SpatialQueryMode.CLOSEST_HIT,
            workspace,
        );
        const binnedAnswer = ask(
            binned,
            scene,
            new Vector3Dd(0, 0, 0),
            new Vector3Dd(0, 0, 1),
            0.0,
            10.0,
            SpatialQueryMode.ANY_HIT,
            workspace,
        );

        // Assert
        expectFalse(linearAnswer.hit);
        expectFalse(binnedAnswer.hit);
        expectEq(0, workspace.getPrimitiveTests());
    });

    it("QueriesWriteNoStaticStatistics", () => {
        // 1. Arrange
        const scene = randomTriangles(100, 13);
        const binned = new BinnedSahSpatialIndex(scene.getBoxes(), new ArrayList<number>());
        const workspace = new SpatialIndexWorkspace();
        const before = RaytraceStatistics.getInstanceLevelTraversals();
        const s = new Sequence(17);

        // Action
        for (let i = 0; i < 100; i++) {
            const [origin, direction] = randomRay(s);
            ask(binned, scene, origin, direction, 0.0, 1e30, SpatialQueryMode.CLOSEST_HIT, workspace);
        }

        // Assert
        expectEq(before, RaytraceStatistics.getInstanceLevelTraversals());
        expectGt(workspace.getNodeVisits(), 0);
    });

    it("WorkspaceMailboxReportsEachPrimitiveOncePerQuery", () => {
        // 1. Arrange
        const workspace = new SpatialIndexWorkspace(3);
        workspace.beginMailboxQuery();

        // Action
        const isFirstNewVisit = workspace.firstVisit(2);
        const isSecondNewVisit = workspace.firstVisit(2);
        const isThirdNewVisit = workspace.firstVisit(0);
        workspace.beginMailboxQuery();
        const isFourthNewVisit = workspace.firstVisit(2);

        // Assert
        expectTrue(isFirstNewVisit);
        expectFalse(isSecondNewVisit);
        expectTrue(isThirdNewVisit);
        expectTrue(isFourthNewVisit);
    });

    it("ConcurrentQueriesEqualSequentialOnes", () => {
        // 1. Arrange
        const scene = randomTriangles(300, 23);
        const binned = new BinnedSahSpatialIndex(scene.getBoxes(), new ArrayList<number>());
        const numberOfRays = 4000;
        const origins: Vector3Dd[] = [];
        const directions: Vector3Dd[] = [];
        const s = new Sequence(29);
        for (let i = 0; i < numberOfRays; i++) {
            const [origin, direction] = randomRay(s);
            origins.push(origin);
            directions.push(direction);
        }

        const sequential: Answer[] = new Array<Answer>(numberOfRays);
        const sequentialWorkspace = new SpatialIndexWorkspace();
        for (let i = 0; i < numberOfRays; i++) {
            sequential[i] = ask(
                binned,
                scene,
                origins[i]!,
                directions[i]!,
                0.0,
                1e30,
                SpatialQueryMode.CLOSEST_HIT,
                sequentialWorkspace,
            );
        }

        // One shared index, one workspace and one test per worker
        const numberOfWorkers = 4;
        const concurrent: Answer[] = new Array<Answer>(numberOfRays);

        // Action
        runWorkers(numberOfWorkers, (w) => {
            const workspace = new SpatialIndexWorkspace(binned.getWorkspaceSize());
            for (let i = w; i < numberOfRays; i += numberOfWorkers) {
                concurrent[i] = ask(
                    binned,
                    scene,
                    origins[i]!,
                    directions[i]!,
                    0.0,
                    1e30,
                    SpatialQueryMode.CLOSEST_HIT,
                    workspace,
                );
            }
        });

        // Assert
        for (let i = 0; i < numberOfRays; i++) {
            expectEq(sequential[i]!.hit, concurrent[i]!.hit, "ray " + i);
            expectEq(sequential[i]!.primitive, concurrent[i]!.primitive, "ray " + i);
            expectEq(sequential[i]!.parameter, concurrent[i]!.parameter, "ray " + i);
        }
    });
});
