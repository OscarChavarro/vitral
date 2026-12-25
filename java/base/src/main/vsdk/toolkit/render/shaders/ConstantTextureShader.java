package vsdk.toolkit.render.shaders;
import vsdk.toolkit.render.TraceWorkspace;

import java.util.List;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.scene.PreparedSimpleScene;
import vsdk.toolkit.environment.scene.SurfaceAppearance;

// GLSL analogue: constantTexturePixelShader.glsl
public final class ConstantTextureShader extends Shader {
    @Override
    public LocalShadingResult shadeLocal(
        RayHit info,
        double viewX,
        double viewY,
        double viewZ,
        List<Light> lights,
        PreparedSimpleScene scene,
        SurfaceAppearance surface,
        TraceWorkspace workspace)
    {
        SimpleMaterial material = surface.getMaterial();
        ColorRgb diffuse = material.getDiffuseReference();
        double r = diffuse.r();
        double g = diffuse.g();
        double b = diffuse.b();

        if ( surface.getTexture() != null ) {
            ColorRgb textureColor =
                CpuTextureSamplingConfig.sample(surface.getTexture(), info.getU(), 1 - info.getV());
            r *= textureColor.r();
            g *= textureColor.g();
            b *= textureColor.b();
        }

        return new LocalShadingResult(info.getNormal(), new ColorRgb(r, g, b));
    }
}
