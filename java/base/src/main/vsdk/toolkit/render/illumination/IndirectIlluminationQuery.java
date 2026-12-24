package vsdk.toolkit.render.illumination;

import java.util.List;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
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
    private final List<Light> lights;
    private final RayHit hit;
    private final Vector3Dd shadingNormal;
    private final SimpleMaterial material;
    private final Image texture;

    public IndirectIlluminationQuery(
        List<Light> lights,
        RayHit hit,
        Vector3Dd shadingNormal,
        SimpleMaterial material)
    {
        this(lights, hit, shadingNormal, material, null);
    }

    public IndirectIlluminationQuery(
        List<Light> lights,
        RayHit hit,
        Vector3Dd shadingNormal,
        SimpleMaterial material,
        Image texture)
    {
        this.lights = lights;
        this.hit = hit;
        this.shadingNormal = shadingNormal;
        this.material = material;
        this.texture = texture;
    }

    public List<Light> getLights()
    {
        return lights;
    }

    public RayHit getHit()
    {
        return hit;
    }

    public Vector3Dd getShadingNormal()
    {
        return shadingNormal;
    }

    public SimpleMaterial getMaterial()
    {
        return material;
    }

    public Image getTexture()
    {
        return texture;
    }
}
