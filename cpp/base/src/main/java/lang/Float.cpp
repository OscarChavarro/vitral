#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "java/lang/Float.h"
#include "java/lang/_FloatingDecimal.h"
namespace java {

bool
Float::isFinite(float a) {
    return std::isfinite(a);
}

float
Float::parseFloat(const java::String& text) {
    // Not through a `double`, which would round the number twice
    return static_cast<float>(_FloatingDecimal::parse(text, true));
}

java::String
Float::toString(float value) {
    return _FloatingDecimal::toString(static_cast<double>(value), _FloatingDecimal::FLOAT_PRECISION,
        _FloatingDecimal::FLOAT_MIN_EXPONENT);
}

int
Float::floatToRawIntBits(float value) {
    int bits;
    std::memcpy(&bits, &value, sizeof(bits));
    return bits;
}

int
Float::floatToIntBits(float value) {
    return std::isnan(value) ? 0x7fc00000 : floatToRawIntBits(value);
}

float
Float::intBitsToFloat(int bits) {
    float value;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

}
