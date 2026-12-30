package vsdk.toolkit.render.shaders;
import vsdk.toolkit.render.TraceWorkspace;

import java.util.List;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.scene.PreparedSimpleScene;
import vsdk.toolkit.environment.scene.SurfaceAppearance;

public abstract class Shader {
    public record LocalShadingResult(Vector3Dd normal, ColorRgb color)
    {
    }

    /**
    Light that leaves a surface point towards the viewer, without the
    reflected and transmitted rays.
    @param infoRef the point: position, normal, tangent and texture coordinates
    @param scene the bodies that cast shadows
    @param surface material and maps of the point; the material is not null
    */
    /// BORROW: `infoRef`: kept in attribute `hitRef` (see its owner).
    /// BORROW: `workspaceRef`: valid during the call.
    public abstract LocalShadingResult shadeLocal(
        RayHit infoRef,
        double viewX,
        double viewY,
        double viewZ,
        List<Light> lights,
        PreparedSimpleScene scene,
        SurfaceAppearance surface,
        TraceWorkspace workspaceRef);
}
