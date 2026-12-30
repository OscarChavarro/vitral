package vsdk.toolkit.render.shaders;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.light.AmbientLight;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.light.PointLight;
import vsdk.toolkit.environment.material.IndirectIlluminationModelUtil;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.environment.scene.PreparedSimpleScene;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SurfaceAppearance;
import vsdk.toolkit.render.TraceWorkspace;
import vsdk.toolkit.render.illumination.IndirectIlluminationSelector;

import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectNear;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/render/shaders/LightingShaderIndirectIlluminationTest.cpp`;
each test method has the name of its cpp test.
*/
class LightingShaderIndirectIlluminationTest
{
    private static final class Fixture {
        final AmbientLight ambient;
        final PointLight point;
        final ArrayList<Light> lights;
        final ArrayList<SimpleBody> noBodies;
        final RayHit hit;
        SimpleMaterial material;
        final TraceWorkspace workspace;

        Fixture()
        {
            ambient = new AmbientLight(new ColorRgb(0.25, 0.5, 1.0));
            point = new PointLight(new Vector3Dd(0, 0, 10), new ColorRgb(1, 1, 1));
            hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
            lights = new ArrayList<>();
            noBodies = new ArrayList<>();
            workspace = new TraceWorkspace();
            material = new SimpleMaterial();
            lights.add(ambient);
            lights.add(point);
            hit.setPoint(new Vector3Dd(0, 0, 0));
            hit.setNormal(new Vector3Dd(0, 0, 1));
            material = material.withAmbient(new ColorRgb(0.2, 0.4, 0.6)).withDiffuse(new ColorRgb(0.5, 0.5, 0.5));
        }

        ColorRgb shade(Shader shader)
        {
            return shader.shadeLocal(hit, 0, 0, 1, lights, new PreparedSimpleScene(noBodies),
                new SurfaceAppearance(material), workspace).color();
        }
    }

    @Test
    void given_noIndirectIllumination_when_shading_then_ambientTermIsRemoved()
    {
        // 1. Arrange
        Fixture fixture = new Fixture();
        PhongShader withAmbient = new PhongShader();
        PhongShader withoutAmbient =
            new PhongShader(IndirectIlluminationSelector.select(IndirectIlluminationModelUtil.NONE));

        // Action
        ColorRgb lit = fixture.shade(withAmbient);
        ColorRgb unlit = fixture.shade(withoutAmbient);

        // Assert
        // The constant ambient term is the ambient coefficient times the ambient emission
        expectNear(0.2 * 0.25, lit.r() - unlit.r(), 1e-12);
        expectNear(0.4 * 0.5, lit.g() - unlit.g(), 1e-12);
        expectNear(0.6 * 1.0, lit.b() - unlit.b(), 1e-12);
        expectGt(unlit.r(), 0.0);
    }

    @Test
    void given_cookTorranceWithoutIndirect_when_shading_then_ambientTermIsRemoved()
    {
        // 1. Arrange
        Fixture fixture = new Fixture();
        CookTorranceShader withAmbient = new CookTorranceShader(false, false);
        CookTorranceShader withoutAmbient = new CookTorranceShader(false, false,
            IndirectIlluminationSelector.select(IndirectIlluminationModelUtil.NONE));

        // Action
        ColorRgb lit = fixture.shade(withAmbient);
        ColorRgb unlit = fixture.shade(withoutAmbient);

        // Assert
        expectNear(0.2 * 0.25, lit.r() - unlit.r(), 1e-12);
        expectNear(0.4 * 0.5, lit.g() - unlit.g(), 1e-12);
        expectNear(0.6 * 1.0, lit.b() - unlit.b(), 1e-12);
    }
}
