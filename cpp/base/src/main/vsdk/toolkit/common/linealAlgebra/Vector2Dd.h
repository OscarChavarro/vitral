#ifndef __VECTOR_2_DD__
#define __VECTOR_2_DD__


#include <cmath>
#include <cstring>

#include "java/lang/String.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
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
    double length() const { return std::sqrt(x_ * x_ + y_ * y_); }
    Vector2Dd add(const Vector2Dd& b) const { return Vector2Dd(x_ + b.x_, y_ + b.y_); }
    Vector2Dd subtract(const Vector2Dd& b) const { return Vector2Dd(x_ - b.x_, y_ - b.y_); }

    /**
    Square of the length (the dot product with itself)
    */
    double lengthSquared() const { return x_ * x_ + y_ * y_; }

    Vector2Dd withX(double nx) const { return Vector2Dd(nx, y_); }
    Vector2Dd withY(double ny) const { return Vector2Dd(x_, ny); }

    bool epsilonEquals(const Vector2Dd& other) const { return epsilonEquals(other, 1e-6); }
    bool epsilonEquals(const Vector2Dd& other, double epsilon) const {
        if ( epsilon < 0.0 ) {
            Logger::reportMessage("Vector2Dd", Logger::ERROR, "epsilonEquals", "epsilon must be >= 0");
            throw VSDKFatalException("epsilon must be >= 0");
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
};


#endif
