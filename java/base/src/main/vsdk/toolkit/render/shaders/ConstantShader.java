package vsdk.toolkit.render.shaders;
import vsdk.toolkit.render.TraceWorkspace;

import java.util.List;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.scene.PreparedSimpleScene;
import vsdk.toolkit.environment.scene.SurfaceAppearance;

// GLSL analogue: constantPixelShader.glsl
public final class ConstantShader extends Shader {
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
        ColorRgb diffuse = surface.getMaterial().getDiffuseReference();
        return new LocalShadingResult(infoRef.getNormal(), new ColorRgb(diffuse));
    }
}
