#ifndef LIPSCHITZ_DISTANCE_GLSL
#define LIPSCHITZ_DISTANCE_GLSL

#include "common/real.glsl"

// `LipschitzField::signedDistanceBound` for the field of a module: the largest
// radius r with |f| >= L(r) r, as in figure 4 of [KALR1989], found with a
// relative error of 20 %. GLSL has no pointers to functions, so each module
// asks for its own copy.

#ifdef DOUBLE_PRECISION
const real LARGEST_FIELD_DISTANCE = 1.0e12LF;
#else
// The seventh power of a coordinate has to be a `float` too
const real LARGEST_FIELD_DISTANCE = 1.0e5;
#endif
const real FIELD_BRACKET_RATIO = real(1.2LF);
const int FIELD_BRACKET_STEPS = 24;

#define DEFINE_FIELD_DISTANCE(NAME) \
real NAME##SignedDistance(GeometryRecord g, rvec3 p) \
{ \
    real value = NAME##Field(g, p); \
    real magnitude = abs(value); \
    if ( magnitude == real(0) ) return value; \
    real slope = length(NAME##FieldGradient(g, p)); \
    real high = slope * LARGEST_FIELD_DISTANCE > magnitude ? magnitude / slope : LARGEST_FIELD_DISTANCE; \
    real low = real(0); \
    for ( int i = 0; i < FIELD_BRACKET_STEPS && low * FIELD_BRACKET_RATIO < high; i++ ) { \
        real radius = low > real(0) ? sqrt(low * high) : high; \
        real bound = NAME##FieldBounds(g, p, radius, slope).x; \
        real safe = bound > real(0) ? magnitude / bound : LARGEST_FIELD_DISTANCE; \
        if ( safe >= radius ) low = radius; \
        else { \
            low = max(low, safe > real(0) ? safe : real(1.0) / REAL_MAX); \
            high = radius; \
        } \
    } \
    return value < real(0) ? -low : low; \
}

#endif
