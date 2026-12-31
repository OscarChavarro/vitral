#ifndef __QUATERNIOND__
#define __QUATERNIOND__


#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
class Quaterniond {
    Vector3Dd direction_;
    double magnitude_;

public:
    Quaterniond() : direction_(Vector3Dd(0.0, 0.0, 0.0)), magnitude_(0.0) {}
    Quaterniond(const Vector3Dd& direction, double magnitude) : direction_(direction), magnitude_(magnitude) {}
    Quaterniond(const Quaterniond& other) : direction_(other.direction_), magnitude_(other.magnitude_) {}

    static Quaterniond copyOf(const Quaterniond& other) { return Quaterniond(other); }

    /**
    The turn of `angle` radians around the axis, which can have any length. It
    is the one that changes nothing when the axis has no length, as in
    Matrix4x4d
    */
    static Quaterniond axisRotation(double angle, const Vector3Dd& axis);

    /**
    The turns of Matrix4x4d::eulerAnglesRotation, in radians: first roll around
    x, then pitch, which raises the x axis to z, and last yaw around z
    */
    static Quaterniond eulerAnglesRotation(double yaw, double pitch, double roll);

    double lengthSquared() const { return magnitude_ * magnitude_ + direction_.dotProduct(direction_); }
    double length() const;
    Quaterniond normalized() const;
    Quaterniond conjugated() const { return Quaterniond(direction_.multiply(-1.0), magnitude_); }

    /**
    The composition this(other(v)): the turn of other is the first one
    */
    inline Quaterniond multiply(const Quaterniond& other) const
    {
        return Quaterniond(
            other.direction_.multiply(magnitude_).add(direction_.multiply(other.magnitude_))
                .add(direction_.crossProduct(other.direction_)),
            magnitude_ * other.magnitude_ - direction_.dotProduct(other.direction_));
    }

    /**
    The vector after the turn, when the length of this quaternion is 1
    */
    inline Vector3Dd rotate(const Vector3Dd& vector) const
    {
        const Vector3Dd uv = direction_.crossProduct(vector);
        const Vector3Dd uuv = direction_.crossProduct(uv);
        return vector.add(uv.multiply(2.0 * magnitude_)).add(uuv.multiply(2.0));
    }

    Quaterniond withDirection(const Vector3Dd& newDirection) const { return Quaterniond(newDirection, magnitude_); }
    Quaterniond withMagnitude(double newMagnitude) const { return Quaterniond(direction_, newMagnitude); }

    Vector3Dd direction() const { return direction_; }
    double magnitude() const { return magnitude_; }

    BOOLEAN epsilonEquals(const Quaterniond& other) const { return epsilonEquals(other, 1e-6); }
    BOOLEAN epsilonEquals(const Quaterniond& other, double epsilon) const;
    /// OWN (return): new object; the caller deletes it.
    String* toString() const;
};


#endif
