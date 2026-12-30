// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/spatialIndex/GridSpatialIndexTest.cpp
import { describe, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { GridSpatialIndex } from "vsdk/toolkit/environment/geometry/spatialIndex/GridSpatialIndex.js";
import { LinearSpatialIndex } from "vsdk/toolkit/environment/geometry/spatialIndex/LinearSpatialIndex.js";
import { SpatialGroupTree } from "vsdk/toolkit/environment/geometry/spatialIndex/SpatialGroupTree.js";
import { SpatialIndexWorkspace } from "vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndexWorkspace.js";
import { SpatialQueryMode } from "vsdk/toolkit/environment/geometry/spatialIndex/SpatialQueryMode.js";
import { expectEq, expectFalse, expectGe, expectGt, expectLe, expectLt, expectTrue } from "../../../GTestAssertions.js";
import { Sequence, Scene, Answer, ask, randomRay, runWorkers } from "./SpatialIndexTestSupport.js";

// Union of the boxes of primitives first .. last
function unionBox(scene: Scene, first: number, last: number, box: number[]): void {
    for (let k = 0; k < 3; k++) {
        box[k] = 1e30;
        box[3 + k] = -1e30;
    }
    for (let i = first; i <= last; i++) {
        for (let k = 0; k < 3; k++) {
            const lo = scene.getBoxes().get(6 * i + k);
            const hi = scene.getBoxes().get(6 * i + 3 + k);
            box[k] = lo < box[k]! ? lo : box[k]!;
            box[3 + k] = hi > box[3 + k]! ? hi : box[3 + k]!;
        }
    }
}

// A scene of small clusters of triangles (as the objects of an RPK scene),
// the cluster sizes cycling through 1 .. 8 and 15, plus a few large
// triangles; and the group tree a grid is built from: the root holds one
// group per cluster, then the large triangles as primitives of their own
class ClusteredScene {
    private readonly scene: Scene = new Scene();
    private readonly tree: SpatialGroupTree;

    public constructor(seed: number) {
        const scene = this.scene;
        const s = new Sequence(seed);
        const clusterFirst = new ArrayList<number>();
        for (let c = 0; c < 60; c++) {
            const count = c % 9 === 8 ? 15 : 1 + (c % 8);
            clusterFirst.add(scene.size());
            const cx = 10.0 * s.next();
            const cy = 10.0 * s.next();
            const cz = 10.0 * s.next();
            for (let i = 0; i < count; i++) {
                const x = cx + 0.4 * s.next();
                const y = cy + 0.4 * s.next();
                const z = cz + 0.4 * s.next();
                scene.add(
                    new Vector3Dd(x, y, z),
                    new Vector3Dd(x + 0.2 * s.next(), y + 0.05 * s.next(), z + 0.1 * s.next()),
                    new Vector3Dd(x + 0.05 * s.next(), y + 0.2 * s.next(), z + 0.1 * s.next()),
                );
            }
        }
        clusterFirst.add(scene.size());
        const firstLarge = scene.size();
        for (let i = 0; i < 6; i++) {
            const z = 10.0 * s.next();
            scene.add(
                new Vector3Dd(-1.0, -1.0, z),
                new Vector3Dd(11.0, -1.0, z + 0.5),
                new Vector3Dd(5.0, 11.0, z - 0.5),
            );
        }

        const box: number[] = [0, 0, 0, 0, 0, 0];
        unionBox(scene, 0, scene.size() - 1, box);
        this.tree = new SpatialGroupTree(scene.getBoxes(), box);
        for (let c = 0; c + 1 < clusterFirst.size(); c++) {
            unionBox(scene, clusterFirst.get(c), clusterFirst.get(c + 1) - 1, box);
            const group = this.tree.addGroup(0, box);
            for (let i = clusterFirst.get(c); i < clusterFirst.get(c + 1); i++) {
                this.tree.addPrimitive(group, i);
            }
        }
        for (let i = firstLarge; i < scene.size(); i++) {
            this.tree.addPrimitive(0, i);
        }
    }

    public getScene(): Scene {
        return this.scene;
    }

    public getTree(): SpatialGroupTree {
        return this.tree;
    }
}

describe("GridSpatialIndexTest", () => {
    it("BuildsTheGridsAsRenderPark", () => {
        // 1. Arrange
        const clustered = new ClusteredScene(31);
        const count = clustered.getScene().size();

        // Action
        const grid = new GridSpatialIndex(clustered.getTree());

        // Assert
        // floor(count^(1/3) + 1) cells along each axis at the top level
        expectEq(Math.trunc(Math.floor(Math.pow(count, 0.33333) + 1.0)), grid.getResolution(0));
        // The clusters of 15 triangles fit in a top level cell: sub grids
        expectGt(grid.getNumberOfGrids(), 1);
        for (let g = 1; g < grid.getNumberOfGrids(); g++) {
            expectEq(Math.trunc(Math.floor(Math.pow(15.0, 0.33333) + 1.0)), grid.getResolution(g));
        }
        // One mailbox entry per item, fewer items than primitives (group items)
        expectEq(grid.getNumberOfItems(), grid.getWorkspaceSize());
        expectEq(count, grid.getNumberOfPrimitives());
    });

    it("ClosestHitAgreesWithTheLinearReference", () => {
        // 1. Arrange
        const clustered = new ClusteredScene(37);
        const scene = clustered.getScene();
        const linear = new LinearSpatialIndex(scene.size());
        const grid = new GridSpatialIndex(clustered.getTree());
        const linearWorkspace = new SpatialIndexWorkspace(linear.getWorkspaceSize());
        const gridWorkspace = new SpatialIndexWorkspace(grid.getWorkspaceSize());
        const s = new Sequence(41);
        let hits = 0;

        for (let i = 0; i < 3000; i++) {
            const [origin, direction] = randomRay(s);

            // Action
            const a = ask(linear, scene, origin, direction, 0.0, 1e30, SpatialQueryMode.CLOSEST_HIT, linearWorkspace);
            const b = ask(grid, scene, origin, direction, 0.0, 1e30, SpatialQueryMode.CLOSEST_HIT, gridWorkspace);

            // Assert
            expectEq(a.hit, b.hit, "ray " + i);
            if (a.hit) {
                hits++;
                expectEq(a.primitive, b.primitive, "ray " + i);
                expectEq(a.parameter, b.parameter, "ray " + i);
            }
        }

        // Assert
        expectGt(hits, 300);
        expectLt(gridWorkspace.getPrimitiveTests(), Math.trunc(linearWorkspace.getPrimitiveTests() / 4));
        expectGt(gridWorkspace.getNodeVisits(), 0);
    });

    it("AnyHitAgreesOnVisibility", () => {
        // 1. Arrange
        const clustered = new ClusteredScene(43);
        const scene = clustered.getScene();
        const linear = new LinearSpatialIndex(scene.size());
        const grid = new GridSpatialIndex(clustered.getTree());
        const linearWorkspace = new SpatialIndexWorkspace();
        const gridWorkspace = new SpatialIndexWorkspace(grid.getWorkspaceSize());
        const s = new Sequence(47);
        let blocked = 0;

        for (let i = 0; i < 3000; i++) {
            const [origin, direction] = randomRay(s);

            // Action
            const a = ask(linear, scene, origin, direction, 1e-3, 1.0, SpatialQueryMode.ANY_HIT, linearWorkspace);
            const b = ask(grid, scene, origin, direction, 1e-3, 1.0, SpatialQueryMode.ANY_HIT, gridWorkspace);

            // Assert
            expectEq(a.hit, b.hit, "ray " + i);
            if (b.hit) {
                blocked++;
                expectGe(b.parameter, 1e-3);
                expectLe(b.parameter, 1.0);
            }
        }

        // Assert
        expectGt(blocked, 100);
    });

    it("IntervalEndsAndExclusionsAreTheTestsOnes", () => {
        // 1. Arrange
        // Two parallel triangles crossing the whole scene, in one group that does
        // not fit in a cell, so that they are items of their own
        const scene = new Scene();
        scene.add(new Vector3Dd(-1, -1, 1), new Vector3Dd(1, -1, 1), new Vector3Dd(0, 1, 1)); // t = 1
        scene.add(new Vector3Dd(-1, -1, 3), new Vector3Dd(1, -1, 3), new Vector3Dd(0, 1, 3)); // t = 3
        const box: number[] = [0, 0, 0, 0, 0, 0];
        unionBox(scene, 0, 1, box);
        const tree = new SpatialGroupTree(scene.getBoxes(), box);
        tree.addPrimitive(0, 0);
        tree.addPrimitive(0, 1);
        const grid = new GridSpatialIndex(tree);
        const workspace = new SpatialIndexWorkspace(grid.getWorkspaceSize());
        const origin = new Vector3Dd(0, 0, 0);
        const up = new Vector3Dd(0, 0, 1);

        // Action
        let a = ask(grid, scene, origin, up, 1.5, 10.0, SpatialQueryMode.CLOSEST_HIT, workspace);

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
        a = ask(
            grid,
            scene,
            new Vector3Dd(0.1, 0.0, 2.0),
            new Vector3Dd(0, 0, -1),
            0.0,
            10.0,
            SpatialQueryMode.CLOSEST_HIT,
            workspace,
        );

        // Assert
        expectTrue(a.hit);
        expectEq(0, a.primitive);
    });

    it("EmptyTree", () => {
        // 1. Arrange
        const scene = new Scene();
        const box = [0, 0, 0, 1, 1, 1];
        const tree = new SpatialGroupTree(scene.getBoxes(), box);
        const grid = new GridSpatialIndex(tree);
        const workspace = new SpatialIndexWorkspace(grid.getWorkspaceSize());

        // Action
        const answer = ask(
            grid,
            scene,
            new Vector3Dd(0, 0, -1),
            new Vector3Dd(0, 0, 1),
            0.0,
            10.0,
            SpatialQueryMode.CLOSEST_HIT,
            workspace,
        );

        // Assert
        expectFalse(answer.hit);
        expectEq(0, workspace.getPrimitiveTests());
    });

    it("ConcurrentQueriesEqualSequentialOnes", () => {
        // 1. Arrange
        const clustered = new ClusteredScene(53);
        const scene = clustered.getScene();
        const grid = new GridSpatialIndex(clustered.getTree());
        const numberOfRays = 4000;
        const origins: Vector3Dd[] = [];
        const directions: Vector3Dd[] = [];
        const s = new Sequence(59);
        for (let i = 0; i < numberOfRays; i++) {
            const [origin, direction] = randomRay(s);
            origins.push(origin);
            directions.push(direction);
        }
        const sequential: Answer[] = new Array<Answer>(numberOfRays);
        const sequentialWorkspace = new SpatialIndexWorkspace(grid.getWorkspaceSize());
        for (let i = 0; i < numberOfRays; i++) {
            const mode = i % 2 === 0 ? SpatialQueryMode.CLOSEST_HIT : SpatialQueryMode.ANY_HIT;
            sequential[i] = ask(
                grid,
                scene,
                origins[i]!,
                directions[i]!,
                0.0,
                i % 2 === 0 ? 1e30 : 1.0,
                mode,
                sequentialWorkspace,
            );
        }
        const numberOfWorkers = 4;
        const concurrent: Answer[] = new Array<Answer>(numberOfRays);

        // Action
        runWorkers(numberOfWorkers, (w) => {
            const workspace = new SpatialIndexWorkspace(grid.getWorkspaceSize());
            for (let i = w; i < numberOfRays; i += numberOfWorkers) {
                const mode = i % 2 === 0 ? SpatialQueryMode.CLOSEST_HIT : SpatialQueryMode.ANY_HIT;
                concurrent[i] = ask(
                    grid,
                    scene,
                    origins[i]!,
                    directions[i]!,
                    0.0,
                    i % 2 === 0 ? 1e30 : 1.0,
                    mode,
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
