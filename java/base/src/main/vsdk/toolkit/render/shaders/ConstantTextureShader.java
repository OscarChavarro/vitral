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
    /// BORROW: `infoRef`: kept in attribute `hitRef` (see its owner).
    /// BORROW: `workspaceRef`: valid during the call.
    @Override
    public LocalShadingResult shadeLocal(
        RayHit infoRef,
        double viewX,
        double viewY,
        double viewZ,
        List<Light> lights,
        PreparedSimpleScene scene,
        SurfaceAppearance surface,
        TraceWorkspace workspaceRef)
    {
        /// BORROW: result of `SurfaceAppearance.getMaterial`; valid in this method.
        SimpleMaterial materialRef = surface.getMaterial();
        ColorRgb diffuse = materialRef.getDiffuseReference();
        double r = diffuse.r();
        double g = diffuse.g();
        double b = diffuse.b();

        if ( surface.getTexture() != null ) {
            ColorRgb textureColor =
                CpuTextureSamplingConfig.sample(surface.getTexture(), infoRef.getU(), 1 - infoRef.getV());
            r *= textureColor.r();
            g *= textureColor.g();
            b *= textureColor.b();
        }

        return new LocalShadingResult(infoRef.getNormal(), new ColorRgb(r, g, b));
    }
}
