#include "java/lang/IllegalArgumentException.h"
#include <cmath>
#include <cstdio>

#include "java/lang/String.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Bounds2Di.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Quaterniond.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Quaternionf.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Df.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Df.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Di.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Df.h"
Vector2Df::Vector2Df(const Vector2Dd& other) : x_((float)other.x()), y_((float)other.y()) {}

bool Vector3Dd::epsilonEquals(const Vector3Dd& other, double epsilon) const
{
    if ( epsilon < 0.0 ) throw java::IllegalArgumentException("epsilon must be >= 0");
    return std::abs(x_ - other.x_) <= epsilon && std::abs(y_ - other.y_) <= epsilon && std::abs(z_ - other.z_) <= epsilon;
}

double Vector3Dd::obtainSphericalThetaAngle() const
{
    double val = std::atan2(y_, x_);
    if ( val < 0 ) val += 2*M_PI;
    return val;
}

double Vector3Dd::obtainSphericalPhiAngle() const
{
    double r = length();
    if ( r < VSDK::EPSILON ) return 0.0;
    return std::acos(z_ / r);
}

Vector3Dd Vector3Dd::fromSpherical(double r, double theta, double phi)
{
    return Vector3Dd(r * std::sin(phi) * std::cos(theta), r * std::sin(phi) * std::sin(theta), r * std::cos(phi));
}

Vector3Df::Vector3Df(const Vector3Dd& other) : components{(float)other.x(), (float)other.y(), (float)other.z()} {}
Vector3Df Vector3Df::normalized() const
{
    float t = components[0] * components[0] + components[1] * components[1] + components[2] * components[2];
    if ( std::abs(t) < (float)VSDK::EPSILON ) return *this;
    if ( t != 0.0f && t != 1.0f ) t = 1.0f / std::sqrt(t);
    return Vector3Df(components[0] * t, components[1] * t, components[2] * t);
}
bool Vector3Df::epsilonEquals(const Vector3Df& other, float epsilon) const
{
    if ( epsilon < 0.0f ) throw java::IllegalArgumentException("epsilon must be >= 0");
    return std::abs(components[0] - other.components[0]) <= epsilon && std::abs(components[1] - other.components[1]) <= epsilon && std::abs(components[2] - other.components[2]) <= epsilon;
}

Vector4Dd::Vector4Dd(const Vector3Dd& other) : x_(other.x()), y_(other.y()), z_(other.z()), w_(1.0) {}
Vector4Dd Vector4Dd::multiply(double a) const { return Vector4Dd(a * x_, a * y_, a * z_, a * w_); }
Vector4Dd Vector4Dd::dividedByW() const { if ( std::abs(w_) < VSDK::EPSILON ) return *this; return Vector4Dd(x_ / w_, y_ / w_, z_ / w_, 1.0); }
double Vector4Dd::length() const { return std::sqrt(x_ * x_ + y_ * y_ + z_ * z_ + w_ * w_); }
Vector4Dd Vector4Dd::add(const Vector4Dd& b) const { return Vector4Dd(x_ + b.x_, y_ + b.y_, z_ + b.z_, w_ + b.w_); }
bool Vector4Dd::epsilonEquals(const Vector4Dd& other, double epsilon) const
{
    if ( epsilon < 0.0 ) throw java::IllegalArgumentException("epsilon must be >= 0");
    return std::abs(x_ - other.x_) <= epsilon && std::abs(y_ - other.y_) <= epsilon && std::abs(z_ - other.z_) <= epsilon && std::abs(w_ - other.w_) <= epsilon;
}

Vector4Df::Vector4Df(const Vector4Dd& other) : x_((float)other.x()), y_((float)other.y()), z_((float)other.z()), w_((float)other.w()) {}
Vector4Df::Vector4Df(const Vector3Df& other) : x_(other.x()), y_(other.y()), z_(other.z()), w_(1.0f) {}
Vector4Df Vector4Df::multiply(float a) const { return Vector4Df(a * x_, a * y_, a * z_, a * w_); }
Vector4Df Vector4Df::dividedByW() const { if ( std::abs(w_) < (float)VSDK::EPSILON ) return *this; return Vector4Df(x_ / w_, y_ / w_, z_ / w_, 1.0f); }
float Vector4Df::length() const { return std::sqrt(x_ * x_ + y_ * y_ + z_ * z_ + w_ * w_); }
Vector4Df Vector4Df::add(const Vector4Df& b) const { return Vector4Df(x_ + b.x_, y_ + b.y_, z_ + b.z_, w_ + b.w_); }
bool Vector4Df::epsilonEquals(const Vector4Df& other, float epsilon) const
{
    if ( epsilon < 0.0f ) throw java::IllegalArgumentException("epsilon must be >= 0");
    return std::abs(x_ - other.x_) <= epsilon && std::abs(y_ - other.y_) <= epsilon && std::abs(z_ - other.z_) <= epsilon && std::abs(w_ - other.w_) <= epsilon;
}

double Quaterniond::length() const { return std::sqrt(lengthSquared()); }
Quaterniond Quaterniond::normalized() const
{
    double l = length();
    if ( std::abs(l) < VSDK::EPSILON ) return *this;
    return Quaterniond(direction_.multiply(1.0 / l), magnitude_ * (1.0 / l));
}
Quaterniond Quaterniond::axisRotation(double angle, const Vector3Dd& axis)
{
    const double norm = axis.length();
    if ( norm < VSDK::EPSILON ) return Quaterniond(Vector3Dd(), 1.0);
    const double half = 0.5 * angle;
    return Quaterniond(axis.multiply(std::sin(half) / norm), std::cos(half));
}
Quaterniond Quaterniond::eulerAnglesRotation(double yaw, double pitch, double roll)
{
    // The product of the three turns, without its terms that are zero
    const double sinYaw = std::sin(0.5 * yaw);
    const double cosYaw = std::cos(0.5 * yaw);
    const double sinPitch = std::sin(0.5 * pitch);
    const double cosPitch = std::cos(0.5 * pitch);
    const double sinRoll = std::sin(0.5 * roll);
    const double cosRoll = std::cos(0.5 * roll);
    return Quaterniond(
        Vector3Dd(
            sinRoll * cosPitch * cosYaw + cosRoll * sinPitch * sinYaw,
            sinRoll * cosPitch * sinYaw - cosRoll * sinPitch * cosYaw,
            cosRoll * cosPitch * sinYaw + sinRoll * sinPitch * cosYaw),
        cosRoll * cosPitch * cosYaw - sinRoll * sinPitch * sinYaw);
}
bool Quaterniond::epsilonEquals(const Quaterniond& other, double epsilon) const
{
    if ( epsilon < 0.0 ) throw java::IllegalArgumentException("epsilon must be >= 0");
    return direction_.epsilonEquals(other.direction_, epsilon) && std::abs(magnitude_ - other.magnitude_) <= epsilon;
}

Quaternionf::Quaternionf(const Quaterniond& other) : direction_(Vector3Df(other.direction())), magnitude_((float)other.magnitude()) {}
float Quaternionf::length() const { return std::sqrt(lengthSquared()); }
Quaternionf Quaternionf::normalized() const
{
    float l = length();
    if ( std::abs(l) < (float)VSDK::EPSILON ) return *this;
    float inv = 1.0f / l;
    return Quaternionf(direction_.multiply(inv), magnitude_ * inv);
}
Quaternionf Quaternionf::axisRotation(float angle, const Vector3Df& axis)
{
    const float norm = axis.length();
    if ( norm < (float)VSDK::EPSILON ) return Quaternionf(Vector3Df(), 1.0f);
    const float half = 0.5f * angle;
    return Quaternionf(axis.multiply(std::sin(half) / norm), std::cos(half));
}
Quaternionf Quaternionf::eulerAnglesRotation(float yaw, float pitch, float roll)
{
    // The product of the three turns, without its terms that are zero
    const float sinYaw = std::sin(0.5f * yaw);
    const float cosYaw = std::cos(0.5f * yaw);
    const float sinPitch = std::sin(0.5f * pitch);
    const float cosPitch = std::cos(0.5f * pitch);
    const float sinRoll = std::sin(0.5f * roll);
    const float cosRoll = std::cos(0.5f * roll);
    return Quaternionf(
        Vector3Df(
            sinRoll * cosPitch * cosYaw + cosRoll * sinPitch * sinYaw,
            sinRoll * cosPitch * sinYaw - cosRoll * sinPitch * cosYaw,
            cosRoll * cosPitch * sinYaw + sinRoll * sinPitch * cosYaw),
        cosRoll * cosPitch * cosYaw - sinRoll * sinPitch * sinYaw);
}
bool Quaternionf::epsilonEquals(const Quaternionf& other, float epsilon) const
{
    if ( epsilon < 0.0f ) throw java::IllegalArgumentException("epsilon must be >= 0");
    return direction_.epsilonEquals(other.direction_, epsilon) && std::abs(magnitude_ - other.magnitude_) <= epsilon;
}

java::String* Vector2Dd::toString() const
{
    return new java::String(("<" + VSDK::formatDouble(x_) + ", " + VSDK::formatDouble(y_) + ">").c_str());
}

java::String* Vector2Di::toString() const
{
    char buf[64];
    std::snprintf(buf, sizeof(buf), "<%d, %d>", x_, y_);
    return new java::String(buf);
}

java::String* Vector3Di::toString() const
{
    char buf[96];
    std::snprintf(buf, sizeof(buf), "<%d, %d, %d>", x_, y_, z_);
    return new java::String(buf);
}

java::String* Bounds2Di::toString() const
{
    char buf[160];
    std::snprintf(buf, sizeof(buf), "[<%d, %d>, <%d, %d>]", minimum.x(), minimum.y(), maximum.x(), maximum.y());
    return new java::String(buf);
}

float* Vector3Dd::exportToFloatArrayVector() const
{
    /// OWN: returned to the caller.
    float* out = new float[4];
    out[0] = (float)x_;
    out[1] = (float)y_;
    out[2] = (float)z_;
    out[3] = 1.0f;
    return out;
}

java::String* Vector3Dd::toString() const
{
    return new java::String(("<" + VSDK::formatDouble(x_) + ", " + VSDK::formatDouble(y_) + ", " + VSDK::formatDouble(z_) + ">").c_str());
}

java::String* Vector4Dd::toString() const
{
    return new java::String(("<" + VSDK::formatDouble(x_) + ", " + VSDK::formatDouble(y_) + ", " + VSDK::formatDouble(z_) + ", " + VSDK::formatDouble(w_) + ">").c_str());
}

java::String* Quaterniond::toString() const
{
    /// OWN: deleted in this function.
    java::String* d = direction_.toString();
    char buf[256];
    std::snprintf(buf, sizeof(buf), "%s / %s", d->c_str(), VSDK::formatDouble(magnitude_).c_str());
    /// OWN: returned to the caller.
    java::String* out = new java::String(buf);
    delete d;
    return out;
}

java::String* Quaternionf::toString() const
{
    char buf[256];
    std::snprintf(
        buf,
        sizeof(buf),
        "<%s, %s, %s> / %s",
        VSDK::formatDouble(direction_.x()).c_str(),
        VSDK::formatDouble(direction_.y()).c_str(),
        VSDK::formatDouble(direction_.z()).c_str(),
        VSDK::formatDouble(magnitude_).c_str());
    return new java::String(buf);
}
