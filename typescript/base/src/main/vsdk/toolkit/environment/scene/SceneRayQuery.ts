import type { Ray } from "../geometry/element/Ray.js";
import type { BinnedSahSpatialIndex } from "../geometry/spatialIndex/BinnedSahSpatialIndex.js";
import type { GridSpatialIndex } from "../geometry/spatialIndex/GridSpatialIndex.js";
import type { PrimitiveRayTest } from "../geometry/spatialIndex/PrimitiveRayTest.js";
import type { SpatialIndexWorkspace } from "../geometry/spatialIndex/SpatialIndexWorkspace.js";
import { SpatialQueryMode } from "../geometry/spatialIndex/SpatialQueryMode.js";
import { SpatialQueryResult } from "../geometry/spatialIndex/SpatialQueryResult.js";
import type { PreparedScene } from "./PreparedScene.js";
import { SceneIndexMethod } from "./SceneIndexMethod.js";

/** A range test as the test of the grid, that offers primitives one by one */
class _RangeOfOne<RANGE_TEST extends BinnedSahSpatialIndex.RangeTest> implements PrimitiveRayTest {
    private readonly rangeTest: RANGE_TEST;
    private readonly anyHit: boolean;
    private readonly position: number[] = [0];

    public constructor(inTest: RANGE_TEST, inAnyHit: boolean) {
        this.rangeTest = inTest;
        this.anyHit = inAnyHit;
    }

    /// BORROW: `hitTRef`: valid during the call
    public test(primitive: number, minimumT: number, maximumT: number, hitTRef: number[]): boolean {
        this.position[0] = 0;
        hitTRef[0] = maximumT;
        return this.rangeTest.testRange(primitive, 1, minimumT, hitTRef, this.anyHit, this.position);
    }
}

/**
The three questions a raytracer asks to a `PreparedScene`. What a hit is
belongs to the integrator, in its `PrimitiveRayTest`: the arithmetic, the
tolerance against self intersections (`minimumT`), the exclusions and the
rule for hits at equal distances.

The queries are generic on the class of the test (cpp: templates, so that the
compiler calls the test of a `final` class, or inlines it, without a virtual
call per primitive).

`TEST` is a `PrimitiveRayTest`; one test object serves one query, or one
thread, and so does the workspace. The scene is only read.

A grid (`VOXEL_GRID`) may offer a primitive once per cell unless the workspace
has the size of `PreparedScene.getWorkspaceSize`: `allCrossings`, and the tests
that accumulate, need a workspace of that size.
*/
export class SceneRayQuery {
    /**
    `closestHit` for a test that answers many primitives at once, in place of
    a call per primitive. It has

        testRange(first, count, minimumT, inOutBestT, anyHit, position): boolean

    which tests the primitives at the positions [first, first + count) of
    `PreparedScene.getPrimitiveAt`, in this order (the ties depend on it),
    and gives true if one was accepted: its parameter in `inOutBestT[0]` and its
    position in `position[0]`. With `anyHit` it ends at the first one. The scene is WALD2007 or
    BRUTE_FORCE (one range), or a grid (ranges of one primitive).
    */
    public static closestHitInRanges<RANGE_TEST extends BinnedSahSpatialIndex.RangeTest>(
        scene: PreparedScene,
        ray: Ray,
        minimumT: number,
        maximumT: number,
        test: RANGE_TEST,
        workspace: SpatialIndexWorkspace,
    ): SpatialQueryResult {
        return SceneRayQuery.traceRanges(scene, ray, minimumT, maximumT, SpatialQueryMode.CLOSEST_HIT, test, workspace);
    }

    /** `anyHit` with a test of ranges, as in `closestHitInRanges` */
    public static anyHitInRanges<RANGE_TEST extends BinnedSahSpatialIndex.RangeTest>(
        scene: PreparedScene,
        ray: Ray,
        minimumT: number,
        maximumT: number,
        test: RANGE_TEST,
        workspace: SpatialIndexWorkspace,
    ): SpatialQueryResult {
        return SceneRayQuery.traceRanges(scene, ray, minimumT, maximumT, SpatialQueryMode.ANY_HIT, test, workspace);
    }

    /** @return the nearest hit in [minimumT, maximumT] that the test accepts */
    public static closestHit<TEST extends PrimitiveRayTest>(
        scene: PreparedScene,
        ray: Ray,
        minimumT: number,
        maximumT: number,
        test: TEST,
        workspace: SpatialIndexWorkspace,
    ): SpatialQueryResult {
        return SceneRayQuery.trace(scene, ray, minimumT, maximumT, SpatialQueryMode.CLOSEST_HIT, test, workspace);
    }

    /** @return the first hit found that the test accepts: the query ends there */
    public static anyHit<TEST extends PrimitiveRayTest>(
        scene: PreparedScene,
        ray: Ray,
        minimumT: number,
        maximumT: number,
        test: TEST,
        workspace: SpatialIndexWorkspace,
    ): SpatialQueryResult {
        return SceneRayQuery.trace(scene, ray, minimumT, maximumT, SpatialQueryMode.ANY_HIT, test, workspace);
    }

    /**
    Offers to the visitor every primitive the ray may cross, for the queries
    that read all the crossings (CSG, media, filtered shadows). The visitor is
    a test that gathers what it needs and answers false to go on, or true to
    end the visit.
    @return true if the visitor ended the visit
    */
    public static allCrossings<TEST extends PrimitiveRayTest>(
        scene: PreparedScene,
        ray: Ray,
        minimumT: number,
        maximumT: number,
        visitor: TEST,
        workspace: SpatialIndexWorkspace,
    ): boolean {
        return SceneRayQuery.trace(
            scene,
            ray,
            minimumT,
            maximumT,
            SpatialQueryMode.ANY_HIT,
            visitor,
            workspace,
        ).hasHit();
    }

    private static traceRanges<RANGE_TEST extends BinnedSahSpatialIndex.RangeTest>(
        scene: PreparedScene,
        ray: Ray,
        minimumT: number,
        maximumT: number,
        mode: SpatialQueryMode,
        test: RANGE_TEST,
        workspace: SpatialIndexWorkspace,
    ): SpatialQueryResult {
        const any = mode === SpatialQueryMode.ANY_HIT;
        if (scene.getIndexMethod() === SceneIndexMethod.WALD2007_BINNED_SAH) {
            return (scene.getIndex() as BinnedSahSpatialIndex).queryRangesWith(
                ray,
                minimumT,
                maximumT,
                mode,
                test,
                workspace,
            );
        }
        if (scene.getIndexMethod() === SceneIndexMethod.VOXEL_GRID) {
            const single = new _RangeOfOne<RANGE_TEST>(test, any);
            return SceneRayQuery.trace(scene, ray, minimumT, maximumT, mode, single, workspace);
        }
        const bestT: number[] = [maximumT];
        const position: number[] = [0];
        const n = scene.getNumberOfPrimitives();
        workspace.addPrimitiveTests(n);
        return n > 0 && test.testRange(0, n, minimumT, bestT, any, position)
            ? new SpatialQueryResult(position[0]!, bestT[0]!)
            : new SpatialQueryResult();
    }

    private static trace<TEST extends PrimitiveRayTest>(
        scene: PreparedScene,
        ray: Ray,
        minimumT: number,
        maximumT: number,
        mode: SpatialQueryMode,
        test: TEST,
        workspace: SpatialIndexWorkspace,
    ): SpatialQueryResult {
        if (scene.getIndexMethod() === SceneIndexMethod.WALD2007_BINNED_SAH) {
            return (scene.getIndex() as BinnedSahSpatialIndex).queryWith(
                ray,
                minimumT,
                maximumT,
                mode,
                test,
                workspace,
            );
        }

        // Every primitive, or only the ones a grid can not hold
        const grid = scene.getIndexMethod() === SceneIndexMethod.VOXEL_GRID;
        let result = new SpatialQueryResult();
        let bestT = maximumT;
        const n = grid ? scene.getUnboundedPrimitives().size() : scene.getNumberOfPrimitives();
        const hitT: number[] = [0];
        for (let i = 0; i < n; i++) {
            const primitive = grid ? scene.getUnboundedPrimitives().get(i) : i;
            if (test.test(primitive, minimumT, bestT, hitT)) {
                bestT = hitT[0]!;
                result = new SpatialQueryResult(primitive, hitT[0]!);
                if (mode === SpatialQueryMode.ANY_HIT) {
                    workspace.addPrimitiveTests(i + 1);
                    return result;
                }
            }
        }
        workspace.addPrimitiveTests(n);
        if (grid) {
            const gridResult = (scene.getIndex() as GridSpatialIndex).queryWith(
                ray,
                minimumT,
                bestT,
                mode,
                test,
                workspace,
            );
            if (gridResult.hasHit()) {
                return gridResult;
            }
        }
        return result;
    }
}
