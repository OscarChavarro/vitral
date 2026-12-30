package vsdk.toolkit.render.shaders;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.environment.scene.PreparedSimpleScene;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.render.TraceWorkspace;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.render.raytracing.RefractionTestSupport.createSphere;
import static vsdk.toolkit.render.raytracing.RefractionTestSupport.glass;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/render/shaders/ShadowTransmittanceTest.cpp`;
each test method has the name of its cpp test.
*/
class ShadowTransmittanceTest
{
    @Test
    void given_blockers_when_evaluating_then_opaqueStopsAndGlassFilters()
    {
        // 1. Arrange
        SimpleScene scene = new SimpleScene();
        SimpleMaterial opaque = new SimpleMaterial();
        scene.addBody(createSphere(new Vector3Dd(0, 0, 3), glass(0.9)));
        scene.addBody(createSphere(new Vector3Dd(0, 0, 6), glass(0.5)));
        scene.addBody(createSphere(new Vector3Dd(0, 0, 20), opaque));
        PreparedSimpleScene bodies = new PreparedSimpleScene(scene.getSimpleBodies());
        TraceWorkspace workspace = new TraceWorkspace();
        Ray shadowRay = new Ray(new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1));

        // Action
        double firstValue = ShadowTransmittance.evaluate(shadowRay, 4.5, bodies, workspace, false);
        double secondValue = ShadowTransmittance.evaluate(shadowRay, 10.0, bodies, workspace, false);
        double thirdValue = ShadowTransmittance.evaluate(shadowRay, 30.0, bodies, workspace, false);
        double fourthValue = ShadowTransmittance.evaluate(shadowRay, 1.0, bodies, workspace, false);

        // Assert
        // One glass body before the light.
        expectDoubleEq(0.9, firstValue);
        // Two glass bodies multiply their transmission coefficients.
        expectDoubleEq(0.45, secondValue);
        // An opaque body stops the light.
        expectDoubleEq(0.0, thirdValue);
        // Bodies behind the light do not cast shadows.
        expectDoubleEq(1.0, fourthValue);
    }
}
