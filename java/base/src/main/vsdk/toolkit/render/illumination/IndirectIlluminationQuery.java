package vsdk.toolkit.render.illumination;

import java.util.List;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.media.image.Image;

/**
What an `IndirectIlluminationProvider` reads about the surface point being
shaded: the lights of the scene, the hit (point, texture coordinate, mesh
and triangle identifiers), the shading normal (after the bump map), the
material and the texture, if any. The caller owns all of them; the query only
points to them.

Immutable value.
*/
public final class IndirectIlluminationQuery {
    /// BORROW: of the shader that makes the query; valid during the shading call.
    private final List<Light> lightsRef;
    /// BORROW: of the shader that makes the query; valid during the shading call.
    private final RayHit hitRef;
    private final Vector3Dd shadingNormal;
    /// BORROW: of the shader that makes the query; valid during the shading call.
    private final SimpleMaterial materialRef;
    /// BORROW: of the shader that makes the query; valid during the shading call.
    private final Image textureRef;

    /// BORROW: `hitRef`, `materialRef`: valid during the call.
    public IndirectIlluminationQuery(
        List<Light> lights,
        RayHit hitRef,
        Vector3Dd shadingNormal,
        SimpleMaterial materialRef)
    {
        this(lights, hitRef, shadingNormal, materialRef, null);
    }

    /// BORROW: `hitRef`: kept in attribute `hitRef` (see its owner).
    /// BORROW: `materialRef`: kept in attribute `materialRef` (see its owner).
    /// BORROW: `textureRef`: kept in attribute `textureRef` (see its owner).
    public IndirectIlluminationQuery(
        List<Light> lights,
        RayHit hitRef,
        Vector3Dd shadingNormal,
        SimpleMaterial materialRef,
        Image textureRef)
    {
        this.lightsRef = lights;
        this.hitRef = hitRef;
        this.shadingNormal = shadingNormal;
        this.materialRef = materialRef;
        this.textureRef = textureRef;
    }

    public List<Light> getLights()
    {
        return lightsRef;
    }

    /// BORROW (return): attribute `hitRef`.
    public RayHit getHit()
    {
        return hitRef;
    }

    public Vector3Dd getShadingNormal()
    {
        return shadingNormal;
    }

    /// BORROW (return): attribute `materialRef`.
    public SimpleMaterial getMaterial()
    {
        return materialRef;
    }

    /// BORROW (return): attribute `textureRef`.
    public Image getTexture()
    {
        return textureRef;
    }
}
