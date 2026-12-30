#include <cmath>
#include <cstring>

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/String.h"
#include "java/lang/StringBuilder.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/VectorNDd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/exceptions/MatrixExceptions.h"
void VectorNDd::throwInvalidPosition()
{
    throw MatrixIndexOutOfBoundsException("Invalid vector position");
}

void VectorNDd::validateSameSize(const VectorNDd& other) const
{
    if ( numComponents_ != other.numComponents_ ) {
        throw MatrixDimensionMismatchException("Both vectors must have the same number of components");
    }
}

VectorNDd::VectorNDd(int n)
{
    if ( n <= 0 ) {
        throw MatrixDimensionMismatchException("Invalid vector size: number of components must be > 0");
    }
    numComponents_ = n;
    components_ = new double[n];
    for ( int i = 0; i < n; ++i ) components_[i] = 0.0;
}

VectorNDd::VectorNDd(int n, const double* values)
{
    if ( n <= 0 ) {
        throw MatrixDimensionMismatchException("Invalid vector size: number of components must be > 0");
    }
    numComponents_ = n;
    components_ = new double[n];
    for ( int i = 0; i < n; ++i ) components_[i] = values[i];
}

VectorNDd::VectorNDd(const VectorNDd& other)
{
    numComponents_ = other.numComponents_;
    components_ = new double[numComponents_];
    for ( int i = 0; i < numComponents_; ++i ) components_[i] = other.components_[i];
}

VectorNDd::~VectorNDd()
{
    delete[] components_;
    components_ = 0;
}

VectorNDd& VectorNDd::operator=(const VectorNDd& other)
{
    if ( this == &other ) return *this;
    /// OWN: handed to `components_`.
    double* replacement = new double[other.numComponents_];
    for ( int i = 0; i < other.numComponents_; ++i ) replacement[i] = other.components_[i];
    delete[] components_;
    components_ = replacement;
    numComponents_ = other.numComponents_;
    return *this;
}

VectorNDd::VectorNDd(VectorNDd&& other) noexcept :
    numComponents_(other.numComponents_), components_(other.components_)
{
    other.numComponents_ = 0;
    other.components_ = nullptr;
}

VectorNDd& VectorNDd::operator=(VectorNDd&& other) noexcept
{
    if ( this == &other ) return *this;
    delete[] components_;
    numComponents_ = other.numComponents_;
    components_ = other.components_;
    other.numComponents_ = 0;
    other.components_ = nullptr;
    return *this;
}

VectorNDd VectorNDd::copyOf(const VectorNDd& other)
{
    return VectorNDd(other);
}

VectorNDd VectorNDd::withVal(int i, double val) const
{
    if ( i < 0 || i >= numComponents_ ) {
        throwInvalidPosition();
    }
    VectorNDd r(*this);
    r.components_[i] = val;
    return r;
}

VectorNDd VectorNDd::add(const VectorNDd& other) const
{
    validateSameSize(other);
    VectorNDd r(numComponents_);
    for ( int i = 0; i < numComponents_; ++i ) r.components_[i] = components_[i] + other.components_[i];
    return r;
}

VectorNDd VectorNDd::subtract(const VectorNDd& other) const
{
    validateSameSize(other);
    VectorNDd r(numComponents_);
    for ( int i = 0; i < numComponents_; ++i ) r.components_[i] = components_[i] - other.components_[i];
    return r;
}

VectorNDd VectorNDd::multiply(double a) const
{
    VectorNDd r(numComponents_);
    for ( int i = 0; i < numComponents_; ++i ) r.components_[i] = a * components_[i];
    return r;
}

double VectorNDd::dotProduct(const VectorNDd& other) const
{
    validateSameSize(other);
    double accum = 0;
    for ( int i = 0; i < numComponents_; ++i ) accum += components_[i] * other.components_[i];
    return accum;
}

double VectorNDd::length() const { return std::sqrt(lengthSquared()); }

double VectorNDd::lengthSquared() const { return dotProduct(*this); }

VectorNDd VectorNDd::normalized() const
{
    double t = lengthSquared();
    if ( t <= VSDK::EPSILON * VSDK::EPSILON ) return *this;
    return multiply(1.0 / std::sqrt(t));
}

java::String* VectorNDd::toString() const
{
    java::StringBuilder msg;
    msg.append("<");
    for ( int i = 0; i < numComponents_; ++i ) {
        if ( i > 0 ) msg.append(", ");
        msg.append(VSDK::formatDouble(components_[i]));
    }
    msg.append(">");
    return new java::String(msg.toString());
}

bool VectorNDd::epsilonEquals(const VectorNDd& other) const { return epsilonEquals(other, 1e-6); }

bool VectorNDd::epsilonEquals(const VectorNDd& other, double epsilon) const
{
    if ( epsilon < 0.0 ) {
        Logger::reportMessage("VectorNDd", Logger::ERROR, "epsilonEquals", "epsilon must be >= 0");
        throw java::IllegalArgumentException("epsilon must be >= 0");
    }
    if ( numComponents_ != other.numComponents_ ) return false;
    for ( int i = 0; i < numComponents_; ++i ) {
        if ( std::abs(components_[i] - other.components_[i]) > epsilon ) return false;
    }
    return true;
}

bool VectorNDd::operator==(const VectorNDd& other) const
{
    if ( numComponents_ != other.numComponents_ ) return false;
    for ( int i = 0; i < numComponents_; ++i ) if ( components_[i] != other.components_[i] ) return false;
    return true;
}

static unsigned int hashDouble(double val) {
    unsigned char bytes[sizeof(double)];
    memcpy(bytes, &val, sizeof(double));
    unsigned int h = 0u;
    for (int i = 0; i < (int)sizeof(double); ++i)
        h = h * 31u + static_cast<unsigned int>(bytes[i]);
    return h;
}

int VectorNDd::hashCode() const
{
    unsigned int result = 1u;
    for ( int i = 0; i < numComponents_; ++i ) {
        result = 31u * result + hashDouble(components_[i]);
    }
    return (int)result;
}
