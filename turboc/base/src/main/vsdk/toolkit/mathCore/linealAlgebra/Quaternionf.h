#ifndef __QUATERNIONF__
#define __QUATERNIONF__


#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Quaterniond.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Df.h"
class Quaternionf {
    Vector3Df direction_;
    float magnitude_;

public:
    Quaternionf() : direction_(Vector3Df(0.0f, 0.0f, 0.0f)), magnitude_(0.0f) {}
    Quaternionf(const Vector3Df& direction, float magnitude) : direction_(direction), magnitude_(magnitude) {}
    Quaternionf(const Quaternionf& other) : direction_(other.direction_), magnitude_(other.magnitude_) {}
    explicit Quaternionf(const Quaterniond& other);

    static Quaternionf copyOf(const Quaternionf& other) { return Quaternionf(other); }

    /**
    The turn of `angle` radians around the axis, which can have any length. It
    is the one that changes nothing when the axis has no length, as in
    Matrix4x4f
    */
    static Quaternionf axisRotation(float angle, const Vector3Df& axis);

    /**
    The turns of Matrix4x4f::eulerAnglesRotation, in radians: first roll around
    x, then pitch, which raises the x axis to z, and last yaw around z
    */
    static Quaternionf eulerAnglesRotation(float yaw, float pitch, float roll);

    float lengthSquared() const { return magnitude_ * magnitude_ + direction_.dotProduct(direction_); }
    float length() const;
    Quaternionf normalized() const;
    Quaternionf conjugated() const { return Quaternionf(direction_.multiply(-1.0f), magnitude_); }

    /**
    The composition this(other(v)): the turn of other is the first one
    */
    inline Quaternionf multiply(const Quaternionf& other) const
    {
        return Quaternionf(
            other.direction_.multiply(magnitude_).add(direction_.multiply(other.magnitude_))
                .add(direction_.crossProduct(other.direction_)),
            magnitude_ * other.magnitude_ - direction_.dotProduct(other.direction_));
    }

    /**
    The vector after the turn, when the length of this quaternion is 1
    */
    inline Vector3Df rotate(const Vector3Df& vector) const
    {
        const Vector3Df uv = direction_.crossProduct(vector);
        const Vector3Df uuv = direction_.crossProduct(uv);
        return vector.add(uv.multiply(2.0f * magnitude_)).add(uuv.multiply(2.0f));
    }

    Quaternionf withDirection(const Vector3Df& newDirection) const { return Quaternionf(newDirection, magnitude_); }
    Quaternionf withMagnitude(float newMagnitude) const { return Quaternionf(direction_, newMagnitude); }

    Vector3Df direction() const { return direction_; }
    float magnitude() const { return magnitude_; }

    BOOLEAN epsilonEquals(const Quaternionf& other) const { return epsilonEquals(other, 1e-6f); }
    BOOLEAN epsilonEquals(const Quaternionf& other, float epsilon) const;
    /// OWN (return): new object; the caller deletes it.
    String* toString() const;
};


#endif
