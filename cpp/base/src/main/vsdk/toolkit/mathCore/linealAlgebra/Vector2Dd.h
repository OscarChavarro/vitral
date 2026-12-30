#ifndef __VECTOR_2_DD__
#define __VECTOR_2_DD__


#include <cmath>
#include <cstring>

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/logging/Logger.h"
class Vector2Dd {
private:
    double x_;
    double y_;

private:
    static unsigned int hashDouble(double val) {
        unsigned char bytes[sizeof(double)];
        memcpy(bytes, &val, sizeof(double));
        unsigned int h = 0u;
        for (int i = 0; i < (int)sizeof(double); ++i)
            h = h * 31u + static_cast<unsigned int>(bytes[i]);
        return h;
    }

public:
    Vector2Dd() : x_(0.0), y_(0.0) {}
    Vector2Dd(double x, double y) : x_(x), y_(y) {}

    static Vector2Dd copyOf(const Vector2Dd& other) { return Vector2Dd(other); }

    Vector2Dd multiply(double a) const { return Vector2Dd(a * x_, a * y_); }
    Vector2Dd multiply(const Vector2Dd& other) const { return Vector2Dd(x_ * other.x_, y_ * other.y_); }

    /**
    Divides each component by a. It is not the same as multiply(1 / a), which
    rounds twice
    */
    Vector2Dd divide(double a) const { return Vector2Dd(x_ / a, y_ / a); }
    Vector2Dd midpoint(const Vector2Dd& other) const { return Vector2Dd(0.5 * (x_ + other.x_), 0.5 * (y_ + other.y_)); }

    /**
    The z component of the cross product of both vectors in the plane z = 0:
    the signed area of their parallelogram, positive when the turn from this
    vector to other is counterclockwise
    */
    double crossProduct(const Vector2Dd& other) const { return x_ * other.y_ - y_ * other.x_; }
    double dotProduct(const Vector2Dd& other) const { return x_ * other.x_ + y_ * other.y_; }

    /**
    The unit vector, or this vector unchanged when its length is not over
    VSDK::EPSILON
    */
    Vector2Dd normalized() const {
        double t = x_ * x_ + y_ * y_;
        if ( t <= VSDK::EPSILON * VSDK::EPSILON ) {
            return *this;
        }
        if ( t != 0.0 && t != 1.0 ) {
            t = 1.0 / std::sqrt(t);
        }
        return Vector2Dd(x_ * t, y_ * t);
    }

    /**
    Each component divided by the length, without any check of the length
    */
    Vector2Dd normalizedFast() const {
        const double vTemp = std::sqrt(x_ * x_ + y_ * y_);
        return Vector2Dd(x_ / vTemp, y_ / vTemp);
    }
    double length() const { return std::sqrt(x_ * x_ + y_ * y_); }
    Vector2Dd add(const Vector2Dd& b) const { return Vector2Dd(x_ + b.x_, y_ + b.y_); }
    Vector2Dd subtract(const Vector2Dd& b) const { return Vector2Dd(x_ - b.x_, y_ - b.y_); }

    /**
    Square of the length (the dot product with itself)
    */
    double lengthSquared() const { return x_ * x_ + y_ * y_; }

    /**
    Sum of the absolute values of the components (the L1 norm)
    */
    double manhattanLength() const { return absolute(x_) + absolute(y_); }

    static double distance(const Vector2Dd& a, const Vector2Dd& b) { return b.subtract(a).length(); }

    /**
    Distance to the given point: the length of (other - this)
    */
    double distance(const Vector2Dd& other) const { return other.subtract(*this).length(); }

    /**
    Square of the distance to the given point
    */
    double distanceSquared(const Vector2Dd& other) const { return other.subtract(*this).lengthSquared(); }

    /**
    Scales by 1 / s, or returns this vector unchanged when s is within
    [-epsilon, epsilon]. The factor 1 / s is computed once and multiplies
    each component
    */
    Vector2Dd multiplyByInverse(double s, double epsilon) const {
        const double factor = s < -epsilon || s > epsilon ? 1.0 / s : 1.0;
        return Vector2Dd(factor * x_, factor * y_);
    }

    /**
    Scales by the inverse of the length, or returns this vector unchanged
    when the length is within [-epsilon, epsilon]. Unlike normalized(), the
    threshold applies to the length, and a unit vector is also rescaled
    */
    Vector2Dd normalized(double epsilon) const { return multiplyByInverse(length(), epsilon); }

    /**
    Index of the component of largest absolute value: 0 for x, 1 for y; ties
    go to x
    */
    int dominantAxis() const { return absolute(x_) >= absolute(y_) ? 0 : 1; }

    /**
    The component of the given axis: 0 for x, 1 for y
    */
    double component(int axis) const { return axis == 0 ? x_ : y_; }

    /**
    This vector with another value in the component of the given axis: 0 for
    x, 1 for y
    */
    Vector2Dd withComponent(int axis, double value) const { return axis == 0 ? withX(value) : withY(value); }

    /**
    Angle from this vector to other, in radians and in [-PI, PI]: positive
    when the turn is counterclockwise. It comes from the arc cosine near the
    right angle and from the arc sine elsewhere, because each one loses
    precision where the other keeps it. NaN when a vector has no length
    */
    double angle(const Vector2Dd& other) const {
        const double d = length() * other.length();
        const double cosine = dotProduct(other) / d;
        const double sine = crossProduct(other) / d;
        if ( cosine > -M_SQRT1_2 && cosine < M_SQRT1_2 ) {
            return sine > 0.0 ? std::acos(cosine) : -std::acos(cosine);
        }
        if ( cosine > 0.0 ) {
            return std::asin(sine);
        }
        return sine > 0.0 ? M_PI - std::asin(sine) : -M_PI - std::asin(sine);
    }

    /**
    True when the angle to other is 0, PI or -PI, within angleEpsilon
    radians: opposite vectors are parallel. False when a vector has no length
    */
    bool isParallel(const Vector2Dd& other, double angleEpsilon) const {
        const double a = std::abs(angle(other));
        return a <= angleEpsilon || M_PI - a <= angleEpsilon;
    }

    /**
    True when the angle to other is PI / 2 or -PI / 2, within angleEpsilon
    radians. False when a vector has no length
    */
    bool isPerpendicular(const Vector2Dd& other, double angleEpsilon) const {
        return std::abs(M_PI_2 - std::abs(angle(other))) <= angleEpsilon;
    }

    /**
    True when the angle to other is PI or -PI, within angleEpsilon radians.
    False when a vector has no length
    */
    bool isOpposite(const Vector2Dd& other, double angleEpsilon) const {
        return M_PI - std::abs(angle(other)) <= angleEpsilon;
    }

    Vector2Dd withX(double nx) const { return Vector2Dd(nx, y_); }
    Vector2Dd withY(double ny) const { return Vector2Dd(x_, ny); }

    bool epsilonEquals(const Vector2Dd& other) const { return epsilonEquals(other, 1e-6); }
    bool epsilonEquals(const Vector2Dd& other, double epsilon) const {
        if ( epsilon < 0.0 ) {
            Logger::reportMessage("Vector2Dd", Logger::ERROR, "epsilonEquals", "epsilon must be >= 0");
            throw java::IllegalArgumentException("epsilon must be >= 0");
        }
        return std::abs(x_ - other.x_) <= epsilon && std::abs(y_ - other.y_) <= epsilon;
    }

    bool operator==(const Vector2Dd& other) const { return x_ == other.x_ && y_ == other.y_; }
    bool equals(const Vector2Dd& other) const { return (*this) == other; }
    int hashCode() const {
        unsigned int result = hashDouble(x_);
        result = 31u * result + hashDouble(y_);
        return (int)result;
    }
    /// OWN (return): new object; the caller deletes it.
    java::String* toString() const;

    double x() const { return x_; }
    void setX(double value) { x_ = value; }
    double y() const { return y_; }
    void setY(double value) { y_ = value; }

private:
    static double absolute(double a) { return a < 0.0 ? -a : a; }
};


#endif
