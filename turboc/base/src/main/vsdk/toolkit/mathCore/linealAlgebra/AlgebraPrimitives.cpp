#include <math.h>
#include <stdio.h>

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
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Df.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
#include "java/lang/IllegalArgumentException.h"
Vector2Df::Vector2Df(const Vector2Dd& other) : x_((float)other.x()), y_((float)other.y()) {}

BOOLEAN Vector3Dd::epsilonEquals(const Vector3Dd& other, double epsilon) const
{
    if ( epsilon < 0.0 ) throw IllegalArgumentException("epsilon must be >= 0");
    return Cpp98Support::abs(x_ - other.x_) <= epsilon && Cpp98Support::abs(y_ - other.y_) <= epsilon && Cpp98Support::abs(z_ - other.z_) <= epsilon;
}

double Vector3Dd::obtainSphericalThetaAngle() const
{
    double val = atan2(y_, x_);
    if ( val < 0 ) val += 2*M_PI;
    return val;
}

double Vector3Dd::obtainSphericalPhiAngle() const
{
    double r = length();
    if ( r < VSDK::EPSILON ) return 0.0;
    return acos(z_ / r);
}

Vector3Dd Vector3Dd::fromSpherical(double r, double theta, double phi)
{
    return Vector3Dd(r * sin(phi) * cos(theta), r * sin(phi) * sin(theta), r * cos(phi));
}

Vector3Df::Vector3Df(const Vector3Dd& other) : x_((float)other.x()), y_((float)other.y()), z_((float)other.z()) {}
Vector3Df Vector3Df::normalized() const
{
    float t = x_ * x_ + y_ * y_ + z_ * z_;
    if ( Cpp98Support::abs(t) < (float)VSDK::EPSILON ) return *this;
    if ( t != 0.0f && t != 1.0f ) t = 1.0f / sqrt(t);
    return Vector3Df(x_ * t, y_ * t, z_ * t);
}
BOOLEAN Vector3Df::epsilonEquals(const Vector3Df& other, float epsilon) const
{
    if ( epsilon < 0.0f ) throw IllegalArgumentException("epsilon must be >= 0");
    return Cpp98Support::abs(x_ - other.x_) <= epsilon && Cpp98Support::abs(y_ - other.y_) <= epsilon && Cpp98Support::abs(z_ - other.z_) <= epsilon;
}

Vector4Dd::Vector4Dd(const Vector3Dd& other) : x_(other.x()), y_(other.y()), z_(other.z()), w_(1.0) {}
Vector4Dd Vector4Dd::multiply(double a) const { return Vector4Dd(a * x_, a * y_, a * z_, a * w_); }
Vector4Dd Vector4Dd::dividedByW() const { if ( Cpp98Support::abs(w_) < VSDK::EPSILON ) return *this; return Vector4Dd(x_ / w_, y_ / w_, z_ / w_, 1.0); }
double Vector4Dd::length() const { return sqrt(x_ * x_ + y_ * y_ + z_ * z_ + w_ * w_); }
Vector4Dd Vector4Dd::add(const Vector4Dd& b) const { return Vector4Dd(x_ + b.x_, y_ + b.y_, z_ + b.z_, w_ + b.w_); }
BOOLEAN Vector4Dd::epsilonEquals(const Vector4Dd& other, double epsilon) const
{
    if ( epsilon < 0.0 ) throw IllegalArgumentException("epsilon must be >= 0");
    return Cpp98Support::abs(x_ - other.x_) <= epsilon && Cpp98Support::abs(y_ - other.y_) <= epsilon && Cpp98Support::abs(z_ - other.z_) <= epsilon && Cpp98Support::abs(w_ - other.w_) <= epsilon;
}

Vector4Df::Vector4Df(const Vector4Dd& other) : x_((float)other.x()), y_((float)other.y()), z_((float)other.z()), w_((float)other.w()) {}
Vector4Df::Vector4Df(const Vector3Df& other) : x_(other.x()), y_(other.y()), z_(other.z()), w_(1.0f) {}
Vector4Df Vector4Df::multiply(float a) const { return Vector4Df(a * x_, a * y_, a * z_, a * w_); }
Vector4Df Vector4Df::dividedByW() const { if ( Cpp98Support::abs(w_) < (float)VSDK::EPSILON ) return *this; return Vector4Df(x_ / w_, y_ / w_, z_ / w_, 1.0f); }
float Vector4Df::length() const { return sqrt(x_ * x_ + y_ * y_ + z_ * z_ + w_ * w_); }
Vector4Df Vector4Df::add(const Vector4Df& b) const { return Vector4Df(x_ + b.x_, y_ + b.y_, z_ + b.z_, w_ + b.w_); }
BOOLEAN Vector4Df::epsilonEquals(const Vector4Df& other, float epsilon) const
{
    if ( epsilon < 0.0f ) throw IllegalArgumentException("epsilon must be >= 0");
    return Cpp98Support::abs(x_ - other.x_) <= epsilon && Cpp98Support::abs(y_ - other.y_) <= epsilon && Cpp98Support::abs(z_ - other.z_) <= epsilon && Cpp98Support::abs(w_ - other.w_) <= epsilon;
}

double Quaterniond::length() const { return sqrt(lengthSquared()); }
Quaterniond Quaterniond::normalized() const
{
    double l = length();
    if ( Cpp98Support::abs(l) < VSDK::EPSILON ) return *this;
    return Quaterniond(direction_.multiply(1.0 / l), magnitude_ * (1.0 / l));
}
Quaterniond Quaterniond::axisRotation(double angle, const Vector3Dd& axis)
{
    const double norm = axis.length();
    if ( norm < VSDK::EPSILON ) return Quaterniond(Vector3Dd(0.0, 0.0, 0.0), 1.0);
    const double half = 0.5 * angle;
    return Quaterniond(axis.multiply(sin(half) / norm), cos(half));
}
Quaterniond Quaterniond::eulerAnglesRotation(double yaw, double pitch, double roll)
{
    // The product of the three turns, without its terms that are zero
    const double sinYaw = sin(0.5 * yaw);
    const double cosYaw = cos(0.5 * yaw);
    const double sinPitch = sin(0.5 * pitch);
    const double cosPitch = cos(0.5 * pitch);
    const double sinRoll = sin(0.5 * roll);
    const double cosRoll = cos(0.5 * roll);
    return Quaterniond(
        Vector3Dd(
            sinRoll * cosPitch * cosYaw + cosRoll * sinPitch * sinYaw,
            sinRoll * cosPitch * sinYaw - cosRoll * sinPitch * cosYaw,
            cosRoll * cosPitch * sinYaw + sinRoll * sinPitch * cosYaw),
        cosRoll * cosPitch * cosYaw - sinRoll * sinPitch * sinYaw);
}
BOOLEAN Quaterniond::epsilonEquals(const Quaterniond& other, double epsilon) const
{
    if ( epsilon < 0.0 ) throw IllegalArgumentException("epsilon must be >= 0");
    return direction_.epsilonEquals(other.direction_, epsilon) && Cpp98Support::abs(magnitude_ - other.magnitude_) <= epsilon;
}

Quaternionf::Quaternionf(const Quaterniond& other) : direction_(Vector3Df(other.direction())), magnitude_((float)other.magnitude()) {}
float Quaternionf::length() const { return sqrt(lengthSquared()); }
Quaternionf Quaternionf::normalized() const
{
    float l = length();
    if ( Cpp98Support::abs(l) < (float)VSDK::EPSILON ) return *this;
    float inv = 1.0f / l;
    return Quaternionf(direction_.multiply(inv), magnitude_ * inv);
}
Quaternionf Quaternionf::axisRotation(float angle, const Vector3Df& axis)
{
    // C++ port note: <math.h> has no float overloads on the legacy
    // toolchains, so each result is narrowed to float right away, as the
    // float functions of the cpp port return it
    const float norm = axis.length();
    if ( norm < (float)VSDK::EPSILON ) return Quaternionf(Vector3Df(0.0f, 0.0f, 0.0f), 1.0f);
    const float half = 0.5f * angle;
    return Quaternionf(axis.multiply((float)sin(half) / norm), (float)cos(half));
}
Quaternionf Quaternionf::eulerAnglesRotation(float yaw, float pitch, float roll)
{
    // The product of the three turns, without its terms that are zero. Each
    // sine and cosine is narrowed to float right away, as in axisRotation
    const float sinYaw = (float)sin(0.5f * yaw);
    const float cosYaw = (float)cos(0.5f * yaw);
    const float sinPitch = (float)sin(0.5f * pitch);
    const float cosPitch = (float)cos(0.5f * pitch);
    const float sinRoll = (float)sin(0.5f * roll);
    const float cosRoll = (float)cos(0.5f * roll);
    return Quaternionf(
        Vector3Df(
            sinRoll * cosPitch * cosYaw + cosRoll * sinPitch * sinYaw,
            sinRoll * cosPitch * sinYaw - cosRoll * sinPitch * cosYaw,
            cosRoll * cosPitch * sinYaw + sinRoll * sinPitch * cosYaw),
        cosRoll * cosPitch * cosYaw - sinRoll * sinPitch * sinYaw);
}
BOOLEAN Quaternionf::epsilonEquals(const Quaternionf& other, float epsilon) const
{
    if ( epsilon < 0.0f ) throw IllegalArgumentException("epsilon must be >= 0");
    return direction_.epsilonEquals(other.direction_, epsilon) && Cpp98Support::abs(magnitude_ - other.magnitude_) <= epsilon;
}

String* Vector2Dd::toString() const
{
    return new String(("<" + VSDK::formatDouble(x_) + ", " + VSDK::formatDouble(y_) + ">").c_str());
}

String* Vector2Di::toString() const
{
    char buf[64];
    sprintf(buf, "<%ld, %ld>", x_, y_);
    return new String(buf);
}

/**
C++ port note: 31 * min + max wrapped in 32 bits, as the int of the cpp port
*/
long Bounds2Di::hashCode() const
{
    unsigned long result = ((unsigned long)minimum.hashCode()) & 0xFFFFFFFFUL;
    result = (31UL * result + (((unsigned long)maximum.hashCode()) & 0xFFFFFFFFUL)) & 0xFFFFFFFFUL;
    return result >= 0x80000000UL ? -((long)(0xFFFFFFFFUL - result)) - 1L : (long)result;
}

String* Bounds2Di::toString() const
{
    char buf[160];
    sprintf(buf, "[<%ld, %ld>, <%ld, %ld>]", minimum.x(), minimum.y(), maximum.x(), maximum.y());
    return new String(buf);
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

String* Vector3Dd::toString() const
{
    return new String(("<" + VSDK::formatDouble(x_) + ", " + VSDK::formatDouble(y_) + ", " + VSDK::formatDouble(z_) + ">").c_str());
}

String* Vector4Dd::toString() const
{
    return new String(("<" + VSDK::formatDouble(x_) + ", " + VSDK::formatDouble(y_) + ", " + VSDK::formatDouble(z_) + ", " + VSDK::formatDouble(w_) + ">").c_str());
}

String* Quaterniond::toString() const
{
    /// OWN: deleted in this function.
    String* d = direction_.toString();
    char buf[256];
    snprintf(buf, sizeof(buf), "%s / %s", d->c_str(), VSDK::formatDouble(magnitude_).c_str());
    /// OWN: returned to the caller.
    String* out = new String(buf);
    delete d;
    return out;
}

String* Quaternionf::toString() const
{
    char buf[256];
    snprintf(
        buf,
        sizeof(buf),
        "<%s, %s, %s> / %s",
        VSDK::formatDouble(direction_.x()).c_str(),
        VSDK::formatDouble(direction_.y()).c_str(),
        VSDK::formatDouble(direction_.z()).c_str(),
        VSDK::formatDouble(magnitude_).c_str());
    return new String(buf);
}
