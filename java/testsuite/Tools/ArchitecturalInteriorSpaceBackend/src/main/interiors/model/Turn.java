package interiors.model;

import interiors.planar.Grid;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/** A turn around an axis that passes by a point */
public final class Turn
{
    /** The sine of an angle from which the front looks straight up or down, and has no direction over the floor */
    private static final double VERTICAL_SINE = 1.0 - 1.0e-12;

    private final Matrix4x4d rotation;

    private Turn(Matrix4x4d rotation)
    {
        this.rotation = rotation;
    }

    /**
    @param axis its direction, of any length but zero
    @param angle in degrees, counterclockwise for who sees the axis come
    */
    public static Turn around(Position axis, double angle)
    {
        return new Turn(new Matrix4x4d().axisRotation(Math.toRadians(angle), axis.x(), axis.y(), axis.z()));
    }

    public Position applyTo(Position place, Position center)
    {
        Vector3Dd arm = rotation.multiply(
            new Vector3Dd(place.x() - center.x(), place.y() - center.y(), place.z() - center.z()));
        return center.plus(arm.x(), arm.y(), arm.z());
    }

    public Orientation applyTo(Orientation orientation)
    {
        Matrix4x4d turned = rotation.multiply(new Matrix4x4d().eulerAnglesRotation(
            Math.toRadians(orientation.yaw()),
            Math.toRadians(orientation.pitch()),
            Math.toRadians(orientation.roll())));
        double sine = Math.max(-1.0, Math.min(1.0, turned.get(2, 0)));
        if ( Math.abs(sine) > VERTICAL_SINE ) {
            return orientationOf(Math.atan2(-turned.get(0, 1), turned.get(1, 1)), Math.asin(sine), 0.0);
        }
        return orientationOf(Math.atan2(turned.get(1, 0), turned.get(0, 0)), Math.asin(sine),
            Math.atan2(turned.get(2, 1), turned.get(2, 2)));
    }

    private static Orientation orientationOf(double yaw, double pitch, double roll)
    {
        return new Orientation(Orientation.normalized(Math.toDegrees(yaw)),
            Grid.cleaned(Math.toDegrees(pitch)), Grid.cleaned(Math.toDegrees(roll)));
    }
}
