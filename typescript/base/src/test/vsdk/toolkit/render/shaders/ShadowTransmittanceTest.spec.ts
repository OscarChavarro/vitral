// Port of cpp/base/src/test/vsdk/toolkit/render/shaders/ShadowTransmittanceTest.cpp
import { describe, it } from "vitest";
import { expectDoubleEq } from "../../GTestAssertions.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { SimpleMaterial } from "vsdk/toolkit/environment/material/SimpleMaterial.js";
import { PreparedSimpleScene } from "vsdk/toolkit/environment/scene/PreparedSimpleScene.js";
import { SimpleScene } from "vsdk/toolkit/environment/scene/SimpleScene.js";
import { TraceWorkspace } from "vsdk/toolkit/render/TraceWorkspace.js";
import { ShadowTransmittance } from "vsdk/toolkit/render/shaders/ShadowTransmittance.js";
import { createSphere, glass } from "../raytracing/RefractionTestSupport.js";

describe("ShadowTransmittanceTest", () => {
    it("given_blockers_when_evaluating_then_opaqueStopsAndGlassFilters", () => {
        // 1. Arrange
        const scene = new SimpleScene();
        const opaque = new SimpleMaterial();
        scene.addBody(createSphere(new Vector3Dd(0, 0, 3), glass(0.9)));
        scene.addBody(createSphere(new Vector3Dd(0, 0, 6), glass(0.5)));
        scene.addBody(createSphere(new Vector3Dd(0, 0, 20), opaque));
        const bodies = new PreparedSimpleScene(scene.getSimpleBodies());
        const workspace = new TraceWorkspace();
        const shadowRay = new Ray(new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1));

        // Action
        const firstEvaluated = ShadowTransmittance.evaluate(shadowRay, 4.5, bodies, workspace, false);
        const secondEvaluated = ShadowTransmittance.evaluate(shadowRay, 10.0, bodies, workspace, false);
        const thirdEvaluated = ShadowTransmittance.evaluate(shadowRay, 30.0, bodies, workspace, false);
        const fourthEvaluated = ShadowTransmittance.evaluate(shadowRay, 1.0, bodies, workspace, false);

        // Assert
        // One glass body before the light.
        expectDoubleEq(0.9, firstEvaluated);
        // Two glass bodies multiply their transmission coefficients.
        expectDoubleEq(0.45, secondEvaluated);
        // An opaque body stops the light.
        expectDoubleEq(0.0, thirdEvaluated);
        // Bodies behind the light do not cast shadows.
        expectDoubleEq(1.0, fourthEvaluated);
    });
});
