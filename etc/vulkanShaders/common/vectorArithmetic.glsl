#ifndef VECTOR_ARITHMETIC_GLSL
#define VECTOR_ARITHMETIC_GLSL

#include "common/real.glsl"

// The arithmetic of Vector3Dd with the same operations in the same order.
// `precise` forbids the fused multiply-adds of dot() and length(), which the
// CPU does not do: in double precision the results are its own, bit for bit.

real dot3(rvec3 a, rvec3 b)
{
    precise real result = a.x * b.x + a.y * b.y + a.z * b.z;
    return result;
}

real lengthSquared3(rvec3 a)
{
    precise real result = a.x * a.x + a.y * a.y + a.z * a.z;
    return result;
}

// Vector3Dd::multiplyByInverse: a / s, or a itself when |s| <= epsilon
rvec3 multiplyByInverse(rvec3 a, real s, real epsilon)
{
    precise real factor = s < -epsilon || s > epsilon ? real(1.0) / s : real(1.0);
    precise rvec3 result = rvec3(factor * a.x, factor * a.y, factor * a.z);
    return result;
}

// Vector3Dd::normalized(epsilon): a itself when its length is not above epsilon
rvec3 normalized3(rvec3 a, real epsilon)
{
    precise real squared = a.x * a.x + a.y * a.y + a.z * a.z;
    return multiplyByInverse(a, sqrt(squared), epsilon);
}

#endif
