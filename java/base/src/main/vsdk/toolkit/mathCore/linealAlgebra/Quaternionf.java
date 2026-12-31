package vsdk.toolkit.mathCore.linealAlgebra;

import java.io.Serial;
import java.util.Objects;

import vsdk.toolkit.common.FundamentalEntity;
import vsdk.toolkit.common.VSDK;

public final class Quaternionf extends FundamentalEntity
{
    @Serial
    private static final long serialVersionUID = 20260514L;

    private final Vector3Df direction;
    private final float magnitude;

    public Quaternionf()
    {
        this(new Vector3Df(0f, 0f, 0f), 0f);
    }

    public Quaternionf(Vector3Df direction, float magnitude)
    {
        this.direction = new Vector3Df(Objects.requireNonNull(direction, "Quaternion direction cannot be null"));
        this.magnitude = magnitude;
    }

    public Quaternionf(Quaternionf other)
    {
        this(Objects.requireNonNull(other, "Quaternion to copy cannot be null").direction,
             other.magnitude);
    }

    public Quaternionf(Quaterniond other)
    {
        this(new Vector3Df(other.direction()), (float) other.magnitude());
    }

    private Quaternionf(float x, float y, float z, float magnitude)
    {
        this.direction = new Vector3Df(x, y, z);
        this.magnitude = magnitude;
    }

    public static Quaternionf copyOf(Quaternionf other)
    {
        return new Quaternionf(Objects.requireNonNull(other, "Quaternion to copy cannot be null"));
    }

    /**
    The turn around an axis of any length. When the length of the axis is
    under `VSDK.EPSILON` nothing turns, as in `Matrix4x4f.axisRotation`.

    @param angle angle of the turn, in radians
    @param axis axis of the turn
    @return quaternion of unit length
    */
    public static Quaternionf axisRotation(float angle, Vector3Df axis)
    {
        final float norm = axis.length();
        if ( norm < (float) VSDK.EPSILON ) {
            return new Quaternionf(0.0f, 0.0f, 0.0f, 1.0f);
        }
        final float half = 0.5f * angle;
        return new Quaternionf(axis.multiply((float) Math.sin(half) / norm), (float) Math.cos(half));
    }

    /**
    The turns of `Matrix4x4f.eulerAnglesRotation`: first roll around x, then
    pitch, which raises the x axis to z, and last yaw around z.

    @param yaw angle around z, in radians
    @param pitch angle around -y, in radians
    @param roll angle around x, in radians
    @return quaternion of unit length
    */
    public static Quaternionf eulerAnglesRotation(float yaw, float pitch, float roll)
    {
        // The product of the three turns, without its terms that are zero
        final float sinYaw = (float) Math.sin(0.5f * yaw);
        final float cosYaw = (float) Math.cos(0.5f * yaw);
        final float sinPitch = (float) Math.sin(0.5f * pitch);
        final float cosPitch = (float) Math.cos(0.5f * pitch);
        final float sinRoll = (float) Math.sin(0.5f * roll);
        final float cosRoll = (float) Math.cos(0.5f * roll);
        return new Quaternionf(
            sinRoll * cosPitch * cosYaw + cosRoll * sinPitch * sinYaw,
            sinRoll * cosPitch * sinYaw - cosRoll * sinPitch * cosYaw,
            cosRoll * cosPitch * sinYaw + sinRoll * sinPitch * cosYaw,
            cosRoll * cosPitch * cosYaw - sinRoll * sinPitch * sinYaw);
    }

    public float lengthSquared()
    {
        return magnitude * magnitude + direction.dotProduct(direction);
    }

    public float length()
    {
        return (float) Math.sqrt(lengthSquared());
    }

    public Quaternionf normalized()
    {
        float l = length();
        if ( Math.abs(l) < (float) VSDK.EPSILON ) {
            return this;
        }
        float inv = 1f / l;
        return new Quaternionf(direction.multiply(inv), magnitude * inv);
    }

    public Quaternionf conjugated()
    {
        return new Quaternionf(direction.multiply(-1f), magnitude);
    }

    /**
    The composition this(other(v)): the turn of `other` is the first one.

    <p>It works on the components, so it creates no intermediate vectors.

    @param other the turn that is done first
    @return the product of both quaternions
    */
    public Quaternionf multiply(Quaternionf other)
    {
        return new Quaternionf(
            magnitude * other.direction.x() + other.magnitude * direction.x()
                + (direction.y() * other.direction.z() - direction.z() * other.direction.y()),
            magnitude * other.direction.y() + other.magnitude * direction.y()
                + (direction.z() * other.direction.x() - direction.x() * other.direction.z()),
            magnitude * other.direction.z() + other.magnitude * direction.z()
                + (direction.x() * other.direction.y() - direction.y() * other.direction.x()),
            magnitude * other.magnitude - direction.dotProduct(other.direction));
    }

    public Vector3Df rotate(Vector3Df vector)
    {
        Vector3Df normalizedAxis = direction;
        Vector3Df uv = normalizedAxis.crossProduct(
            Objects.requireNonNull(vector, "Vector to rotate cannot be null"));
        Vector3Df uuv = normalizedAxis.crossProduct(uv);

        return vector.add(uv.multiply(2f * magnitude)).add(uuv.multiply(2f));
    }

    public Quaternionf withDirection(Vector3Df newDirection)
    {
        return new Quaternionf(newDirection, magnitude);
    }

    public Quaternionf withMagnitude(float newMagnitude)
    {
        return new Quaternionf(direction, newMagnitude);
    }

    public Vector3Df direction()
    {
        return direction;
    }

    public float magnitude()
    {
        return magnitude;
    }

    public boolean epsilonEquals(Quaternionf other)
    {
        return epsilonEquals(other, (float) VSDK.EPSILON);
    }

    public boolean epsilonEquals(Quaternionf other, float epsilon)
    {
        if ( other == null ) {
            return false;
        }
        if ( epsilon < 0.0f ) {
            throw new IllegalArgumentException("epsilon must be >= 0");
        }
        return direction.epsilonEquals(other.direction, epsilon) &&
               Math.abs(magnitude - other.magnitude) <= epsilon;
    }

    @Override
    public String toString()
    {
        // `Vector3Df` has no text of its own
        return "<" + VSDK.formatDouble(direction.x()) + ", " + VSDK.formatDouble(direction.y()) + ", "
            + VSDK.formatDouble(direction.z()) + "> / " + VSDK.formatDouble(magnitude);
    }
}
