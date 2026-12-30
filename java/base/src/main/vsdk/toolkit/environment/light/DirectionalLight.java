package vsdk.toolkit.environment.light;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.geometry.element.Ray;

public final class DirectionalLight extends Light
{
    public DirectionalLight(Vector3Dd direction, ColorRgb emission)
    {
        super(direction.normalized(), emission);
    }

    @Override
    public LightDirection getDirectionAndDistance(Vector3Dd surfacePoint)
    {
        Vector3Dd direction = getPosition();
        return new LightDirection(
            new Vector3Dd(-direction.x(), -direction.y(), -direction.z()),
            1e308);
    }

    /// BORROW: `lightSourceRayRef`: valid during the call.
    @Override
    public double evaluateLightResponseFactor(Ray lightSourceRayRef)
    {
        return 1.0;
    }

    /// OWN (return): new object; the caller holds it.
    @Override
    public Light copy()
    {
        DirectionalLight copy = new DirectionalLight(getPosition(), getEmission());
        copy.setId(getId());
        copy.setName(getName());
        return copy;
    }
}
