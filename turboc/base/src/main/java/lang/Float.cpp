#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "java/lang/Float.h"
#include "java/lang/_FloatingDecimal.h"
#include "vsdk/toolkit/common/Cpp98Support.h"

BOOLEAN
Float::isFinite(float a) {
    return Cpp98Support::isFinite(a);
}

float
Float::parseFloat(const String& text) {
    return ((float)(Double::parseDouble(text)));
}

BOOLEAN
Float::parseFloat(const String& text, float* outValueRef) {
    double value = 0.0;
    if ( !Double::parseDouble(text, &value) ) {
        return FALSE;
    }
    *outValueRef = ((float)(value));
    return TRUE;
}

String
Float::toString(float value) {
    return _FloatingDecimal::toString(((double)(value)), _FloatingDecimal::FLOAT_PRECISION,
        _FloatingDecimal::FLOAT_MIN_EXPONENT);
}

const float Float::MIN_VALUE = 1.40129846e-45F;
const float Float::MAX_VALUE = 3.40282347e+38F;

#ifdef VSDK_HAS_LONG_LONG
int
Float::floatToRawIntBits(float value) {
    int bits;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

int
Float::floatToIntBits(float value) {
    return Cpp98Support::isNaN(value) ? 0x7fc00000 : floatToRawIntBits(value);
}

float
Float::intBitsToFloat(int bits) {
    float value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}
#endif
