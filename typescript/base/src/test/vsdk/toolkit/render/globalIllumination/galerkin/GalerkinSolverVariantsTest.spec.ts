// Port of cpp/base/src/test/vsdk/toolkit/render/globalIllumination/galerkin/GalerkinSolverVariantsTest.cpp
import { describe, it } from "vitest";
import { expectGt, expectNear } from "../../../GTestAssertions.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { GalerkinSolver } from "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinSolver.js";
import { GalerkinBasisType } from "vsdk/toolkit/render/globalIllumination/galerkin/configuration/GalerkinBasisType.js";
import { GalerkinIterationMethod } from "vsdk/toolkit/render/globalIllumination/galerkin/configuration/GalerkinIterationMethod.js";
import type { GalerkinState } from "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.js";
import { GalerkinTestScene } from "./GalerkinTestScene.js";

const EPSILON = 1.0e-6;

/** Coarse links: few elements, so that the tests are fast */
function coarse(state: GalerkinState, linkError: number, minimumArea: number): void {
    state.setRelLinkErrorThreshold(linkError);
    state.setRelMinElemArea(minimumArea);
    state.setBasisType(GalerkinBasisType.GALERKIN_CONSTANT);
    state.setClustered(0);
    state.setLazyLinking(0);
    state.setScratchFrameBufferSize(32);
}

function solve(solver: GalerkinSolver, iterations: number): void {
    solver.initialize();
    for (let i = 0; i < iterations; i++) {
        solver.doStep(false, EPSILON);
    }
}

describe("GalerkinSolverVariantsTest", () => {
    it("aClusterWithHiddenSamplesKeepsTheLightOfItsFaces", () => {
        for (const method of [GalerkinIterationMethod.JACOBI, GalerkinIterationMethod.PARALLEL_JACOBI]) {
            // Arrange: two walls hide from the light the corners and the center of the
            // box of three floors, but not the floor between the walls
            const solvers = [new GalerkinSolver(), new GalerkinSolver()] as const;
            for (const solver of solvers) {
                const scene = new GalerkinTestScene();
                scene.addCeiling(0, 0, 2, 0.5, 0, 10.0 * Math.PI);
                scene.addFloor(0, 0, 2, 0.5, 0.5, 0);
                scene.addFloor(0, 0, 2.1, 0.5, 0.5, 0);
                scene.addFloor(-5, 0, 0, 1, 0.5, 0);
                scene.addFloor(0, 0, 0, 1, 0.5, 0);
                scene.addFloor(8, 0, 0, 1, 0.5, 0);
                scene.addRectangle(new Vector3Dd(-1, -1, 0), new Vector3Dd(0, 3, 0), new Vector3Dd(0, 0, 1.9), 0.5, 0);
                scene.addRectangle(new Vector3Dd(1.5, -1, 0), new Vector3Dd(0, 0, 1.9), new Vector3Dd(0, 3, 0), 0.5, 0);
                scene.groupFaces(3);
                scene.bind(solver);
                coarse(solver.getState(), 0.001, 0.01);
                solver.getState().setGalerkinIterationMethod(method);
            }
            solvers[1].getState().setClustered(1);

            // Act
            solve(solvers[0], 4);
            solve(solvers[1], 4);

            // Assert
            const expected = solvers[0].getFaceRadiance(4).getR();
            expectGt(expected, 0.0);
            expectNear(expected, solvers[1].getFaceRadiance(4).getR(), 0.1 * expected);
        }
    });
});
