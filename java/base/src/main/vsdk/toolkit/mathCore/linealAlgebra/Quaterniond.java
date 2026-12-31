package vsdk.toolkit.mathCore.linealAlgebra;

import java.io.Serial;
import java.util.Objects;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.FundamentalEntity;

/**
Represents a quaternion in vector-scalar form.

<p>For rotation use cases the quaternion is expected to have unit length.
*/
public final class Quaterniond extends FundamentalEntity
{
    @Serial
    private static final long serialVersionUID = 20260419L;

    private final Vector3Dd direction;
    private final double magnitude;

    public Quaterniond()
    {
        this(new Vector3Dd(0, 0, 0), 0);
    }

    public Quaterniond(Vector3Dd direction, double magnitude)
    {
        this.direction = Vector3Dd.copyOf(Objects.requireNonNull(direction, "Quaterniond direction cannot be null"));
        this.magnitude = magnitude;
    }

    public Quaterniond(Quaterniond other)
    {
        this(Objects.requireNonNull(other, "Quaterniond to copy cannot be null").direction,
             other.magnitude);
    }

    private Quaterniond(double x, double y, double z, double magnitude)
    {
        this.direction = new Vector3Dd(x, y, z);
        this.magnitude = magnitude;
    }

    public static Quaterniond copyOf(Quaterniond other)
    {
        return new Quaterniond(Objects.requireNonNull(other, "Quaterniond to copy cannot be null"));
    }

    /**
    The turn around an axis of any length. When the length of the axis is
    under `VSDK.EPSILON` nothing turns; in `Matrix4x4d.axisRotation` that
    happens only when the length is zero.

    @param angle angle of the turn, in radians
    @param axis axis of the turn
    @return quaternion of unit length
    */
    public static Quaterniond axisRotation(double angle, Vector3Dd axis)
    {
        final double norm = axis.length();
        if ( norm < VSDK.EPSILON ) {
            return new Quaterniond(0.0, 0.0, 0.0, 1.0);
        }
        final double half = 0.5 * angle;
        return new Quaterniond(axis.multiply(Math.sin(half) / norm), Math.cos(half));
    }

    /**
    The turns of `Matrix4x4d.eulerAnglesRotation`: first roll around x, then
    pitch, which raises the x axis to z, and last yaw around z.

    @param yaw angle around z, in radians
    @param pitch angle around -y, in radians
    @param roll angle around x, in radians
    @return quaternion of unit length
    */
    public static Quaterniond eulerAnglesRotation(double yaw, double pitch, double roll)
    {
        // The product of the three turns, without its terms that are zero
        final double sinYaw = Math.sin(0.5 * yaw);
        final double cosYaw = Math.cos(0.5 * yaw);
        final double sinPitch = Math.sin(0.5 * pitch);
        final double cosPitch = Math.cos(0.5 * pitch);
        final double sinRoll = Math.sin(0.5 * roll);
        final double cosRoll = Math.cos(0.5 * roll);
        return new Quaterniond(
            sinRoll * cosPitch * cosYaw + cosRoll * sinPitch * sinYaw,
            sinRoll * cosPitch * sinYaw - cosRoll * sinPitch * cosYaw,
            cosRoll * cosPitch * sinYaw + sinRoll * sinPitch * cosYaw,
            cosRoll * cosPitch * cosYaw - sinRoll * sinPitch * sinYaw);
    }

    /**
    @return the squared Euclidean norm of this quaternion
    */
    public double lengthSquared()
    {
        return magnitude * magnitude + direction.dotProduct(direction);
    }

    /**
    @return the Euclidean norm of this quaternion
    */
    public double length()
    {
        return Math.sqrt(lengthSquared());
    }

    /**
    @return a normalized quaternion, or this quaternion if its norm is near zero
    */
    public Quaterniond normalized()
    {
        double l = length();
        if ( Math.abs(l) < VSDK.EPSILON ) {
            return this;
        }
        return new Quaterniond(direction.multiply(1/l), magnitude * (1/l));
    }

    /**
    @return the quaternion conjugate
    */
    public Quaterniond conjugated()
    {
        return new Quaterniond(direction.multiply(-1), magnitude);
    }

    /**
    The composition this(other(v)): the turn of `other` is the first one.

    <p>It works on the components, so it creates no intermediate vectors.

    @param other the turn that is done first
    @return the product of both quaternions
    */
    public Quaterniond multiply(Quaterniond other)
    {
        return new Quaterniond(
            magnitude * other.direction.x() + other.magnitude * direction.x()
                + (direction.y() * other.direction.z() - direction.z() * other.direction.y()),
            magnitude * other.direction.y() + other.magnitude * direction.y()
                + (direction.z() * other.direction.x() - direction.x() * other.direction.z()),
            magnitude * other.direction.z() + other.magnitude * direction.z()
                + (direction.x() * other.direction.y() - direction.y() * other.direction.x()),
            magnitude * other.magnitude - direction.dotProduct(other.direction));
    }

    /**
    Rotates the given vector by this quaternion.

    <p>This method assumes the quaternion has unit length. Callers on hot
    paths should normalize once when caching the quaternion and reuse it.

    @param vector vector to rotate
    @return rotated vector
    */
    public Vector3Dd rotate(Vector3Dd vector)
    {
        Vector3Dd normalizedAxis = direction;
        Vector3Dd uv = normalizedAxis.crossProduct(
            Objects.requireNonNull(vector, "Vector to rotate cannot be null"));
        Vector3Dd uuv = normalizedAxis.crossProduct(uv);

        return vector.add(uv.multiply(2 * magnitude)).add(uuv.multiply(2));
    }

    public Quaterniond withDirection(Vector3Dd newDirection)
    {
        return new Quaterniond(newDirection, magnitude);
    }

    public Quaterniond withMagnitude(double newMagnitude)
    {
        return new Quaterniond(direction, newMagnitude);
    }

    public Vector3Dd direction()
    {
        return direction;
    }

    public double magnitude()
    {
        return magnitude;
    }

    public boolean epsilonEquals(Quaterniond other)
    {
        return epsilonEquals(other, VSDK.EPSILON);
    }

    public boolean epsilonEquals(Quaterniond other, double epsilon)
    {
        if ( other == null ) {
            return false;
        }
        if ( epsilon < 0.0 ) {
            throw new IllegalArgumentException("epsilon must be >= 0");
        }
        return direction.epsilonEquals(other.direction, epsilon) &&
               Math.abs(magnitude - other.magnitude) <= epsilon;
    }

    @Override
    public String toString()
    {
        String msg;
        msg = direction + " / " + VSDK.formatDouble(magnitude);
        return msg;
    }
}
