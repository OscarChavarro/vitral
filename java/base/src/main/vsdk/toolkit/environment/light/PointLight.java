package vsdk.toolkit.environment.light;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.geometry.element.Ray;

public final class PointLight extends Light
{
    public PointLight(Vector3Dd position, ColorRgb emission)
    {
        super(position, emission);
    }

    @Override
    public LightDirection getDirectionAndDistance(Vector3Dd surfacePoint)
    {
        Vector3Dd toLight = getPosition().subtract(surfacePoint);
        double distance = toLight.length();
        if ( distance <= VSDK.EPSILON ) {
            return new LightDirection(new Vector3Dd(0, 0, 0), 0.0);
        }
        return new LightDirection(
            new Vector3Dd(toLight.x() / distance, toLight.y() / distance, toLight.z() / distance),
            distance - VSDK.EPSILON);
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
        /// OWN: returned to the caller.
        PointLight copy = new PointLight(getPosition(), getEmission());
        copy.setId(getId());
        copy.setName(getName());
        return copy;
    }
}
