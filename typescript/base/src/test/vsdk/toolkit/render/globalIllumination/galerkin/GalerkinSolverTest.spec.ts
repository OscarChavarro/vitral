// Port of cpp/base/src/test/vsdk/toolkit/render/globalIllumination/galerkin/GalerkinSolverTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectGt, expectLt, expectNe, expectNear, expectTrue } from "../../../GTestAssertions.js";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { AxisAlignedBoundingBox } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import { PlanarFace } from "vsdk/toolkit/environment/geometry/element/PlanarFace.js";
import type { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { GalerkinSolver } from "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinSolver.js";
import { GalerkinFaceTable } from "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinFaceTable.js";
import { GalerkinGeometryNodeKind } from "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinGeometryNodeKind.js";
import { GalerkinGeometryTable } from "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinGeometryTable.js";
import { GalerkinRadiometry } from "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinRadiometry.js";
import type { GalerkinRayExclusions } from "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinRayExclusions.js";
import { GalerkinVisibilityQuery } from "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinVisibilityQuery.js";
import { GalerkinVisibilityWorkspace } from "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinVisibilityWorkspace.js";

/** The form factor between two parallel, facing unit squares at distance 1 */
const PARALLEL_SQUARES_FORM_FACTOR = 0.1998244;

class EmptyWorkspace extends GalerkinVisibilityWorkspace {
    public constructor() {
        super();
    }
}

/** Nothing blocks any ray: a scene without occluders */
class OpenVisibility extends GalerkinVisibilityQuery {
    public constructor() {
        super();
    }

    public newWorkspace(): GalerkinVisibilityWorkspace {
        return new EmptyWorkspace();
    }

    public anyFrontFaceHit(
        _ray: Ray,
        _minimumDistance: number,
        _maximumDistance: number[],
        _exclusions: GalerkinRayExclusions,
        _workspace: GalerkinVisibilityWorkspace,
    ): number {
        return -1;
    }
}

/**
An application of the facade without any scene model of its own: face 0 is a
unit square on z = 0 facing up, with the given reflectance; face 1 a unit
square on z = 1 facing down that emits pi (radiance 1) and reflects nothing.
One face set node holds both: the cluster root and the scene hierarchy
*/
class ParallelSquares {
    private readonly faces: GalerkinFaceTable;
    private readonly geometries: GalerkinGeometryTable;
    private readonly visibility: OpenVisibility;
    private readonly solver: GalerkinSolver;

    public constructor(reflectance: number, clustered: boolean) {
        this.faces = new GalerkinFaceTable();
        this.geometries = new GalerkinGeometryTable();
        this.visibility = new OpenVisibility();
        this.solver = new GalerkinSolver();
        const receiver = [
            new Vector3Dd(0, 0, 0),
            new Vector3Dd(1, 0, 0),
            new Vector3Dd(1, 1, 0),
            new Vector3Dd(0, 1, 0),
        ];
        const emitter = [
            new Vector3Dd(0, 0, 1),
            new Vector3Dd(0, 1, 1),
            new Vector3Dd(1, 1, 1),
            new Vector3Dd(1, 0, 1),
        ];
        const black = new ColorRgb(0.0, 0.0, 0.0);
        this.faces.addFace(
            0,
            new PlanarFace(4, receiver),
            new ColorRgb(reflectance, reflectance, reflectance),
            black,
            false,
            -1,
        );
        this.faces.addFace(1, new PlanarFace(4, emitter), black, new ColorRgb(Math.PI, Math.PI, Math.PI), true, -1);

        const node = this.geometries.addNode(
            GalerkinGeometryNodeKind.FACE_SET,
            true,
            new AxisAlignedBoundingBox(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 1, 1)),
            0,
            1,
        );
        this.geometries.setItems(node, [0, 1]);
        this.geometries.setClusterRoot(node);
        this.geometries.addToSceneWorld(node);

        this.solver.getState().setClustered(clustered ? 1 : 0);
        this.solver.setFaces(this.faces);
        this.solver.setGeometries(this.geometries);
        this.solver.setRadiometry(GalerkinRadiometry.fromFaces(this.faces));
        this.solver.setVisibility(this.visibility, null);
    }

    public getSolver(): GalerkinSolver {
        return this.solver;
    }

    public getFaces(): GalerkinFaceTable {
        return this.faces;
    }

    /** Iterates until the solve converges, at most the given number of iterations */
    public solve(maximumIterations: number): void {
        for (let i = 0; i < maximumIterations && !this.solver.doStep(false, 1e-6); i++) {
            // Iterates
        }
    }
}

describe("GalerkinSolverTest", () => {
    it("given_facesOnly_when_summarizing_then_radiometryFollowsTheFaces", () => {
        // 1. Arrange
        const scene = new ParallelSquares(0.5, false);

        // Action
        const radiometry = GalerkinRadiometry.fromFaces(scene.getFaces());

        // Assert: (pi / (pi 2)) / (1 - 0.5 / 2) = 2 / 3
        expectNear(2.0, radiometry.getTotalArea(), 1e-12);
        expectNear(1.0, radiometry.getMaxSelfEmittedRadiance().getR(), 1e-12);
        expectNear(Math.PI, radiometry.getMaxSelfEmittedPower().getG(), 1e-12);
        expectNear(2.0 / 3.0, radiometry.getEstimatedAverageRadiance().getB(), 1e-12);
    });

    it("given_parallelSquares_when_solving_then_receiverReflectsFormFactorTimesEmission", () => {
        // 1. Arrange
        const scene = new ParallelSquares(0.5, false);
        const solver = scene.getSolver();

        // Action
        solver.initialize();
        scene.solve(20);

        // Assert: L = rho F Le on the receiver; the emitter keeps its own radiance
        const expected = 0.5 * PARALLEL_SQUARES_FORM_FACTOR;
        expectGt(solver.getIterationNumber(), 0);
        expectNear(expected, solver.getFaceRadiance(0).getR(), 0.02 * expected);
        expectNear(1.0, solver.getFaceRadiance(1).getR(), 1e-12);
        // The center of the receiver sees more of the emitter than its average point
        expectGt(solver.radianceAt(0, 0.5, 0.5).getR(), solver.getFaceRadiance(0).getR());
    });

    it("given_clusters_when_solving_then_resultMatchesTheAnalyticValue", () => {
        // 1. Arrange
        const scene = new ParallelSquares(0.5, true);
        const solver = scene.getSolver();

        // Action
        solver.initialize();
        scene.solve(20);

        // Assert
        const expected = 0.5 * PARALLEL_SQUARES_FORM_FACTOR;
        expectNe(null, solver.getTopCluster());
        expectNear(expected, solver.getFaceRadiance(0).getG(), 0.02 * expected);
    });

    it("given_twoSolvers_when_interleavingIterations_then_eachKeepsItsOwnState", () => {
        // 1. Arrange: a solve alone, and the same solve interleaved with another one
        const alone = new ParallelSquares(0.25, false);
        const brighter = new ParallelSquares(0.5, false);
        const darker = new ParallelSquares(0.25, false);
        alone.getSolver().initialize();
        for (let i = 0; i < 10; i++) {
            alone.getSolver().doStep(false, 1e-6);
        }
        brighter.getSolver().initialize();
        darker.getSolver().initialize();

        // Action
        for (let i = 0; i < 10; i++) {
            brighter.getSolver().doStep(false, 1e-6);
            darker.getSolver().doStep(false, 1e-6);
        }

        // Assert: the interleaved solve gives exactly the result of the solve alone
        expectEq(alone.getSolver().getFaceRadiance(0).getR(), darker.getSolver().getFaceRadiance(0).getR());
        expectEq(
            alone.getSolver().radianceAt(0, 0.25, 0.75).getG(),
            darker.getSolver().radianceAt(0, 0.25, 0.75).getG(),
        );
        expectGt(brighter.getSolver().getFaceRadiance(0).getR(), darker.getSolver().getFaceRadiance(0).getR());
        expectEq(10, brighter.getSolver().getIterationNumber());
        expectEq(10, darker.getSolver().getIterationNumber());
    });

    it("given_uninitializedSolver_when_stepping_then_reportsDone", () => {
        // 1. Arrange
        const solver = new GalerkinSolver();

        // Action
        const done = solver.doStep(false, 1e-6);

        // Assert
        expectTrue(done);
        expectLt(solver.getIterationNumber(), 0);
    });
});
