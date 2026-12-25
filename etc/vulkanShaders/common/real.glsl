#ifndef REAL_GLSL
#define REAL_GLSL

// The number type of the geometry modules and of the integrators: `float`,
// or `double` with DOUBLE_PRECISION (the variant that separates the errors
// of an algorithm from those of its arithmetic; the CPU works in double).
// Constants that `float` does not hold exactly are written real(0.1LF).
//
// GLSL has no transcendental functions of doubles: the ones below refine
// the single precision result until it has double precision.

#ifdef DOUBLE_PRECISION
#define real double
#define rvec2 dvec2
#define rvec3 dvec3
#define rvec4 dvec4
const real REAL_MAX = 1.0e300LF;
const real REAL_EPSILON = 2.220446049250313e-16LF;
#else
#define real float
#define rvec2 vec2
#define rvec3 vec3
#define rvec4 vec4
const real REAL_MAX = 1.0e37;
const real REAL_EPSILON = 1.1920929e-7;
#endif

const real REAL_PI = real(3.141592653589793238LF);

#ifdef DOUBLE_PRECISION
double rexp(double x)
{
    const double ln2 = 0.693147180559945309LF;
    double k = roundEven(x / ln2);
    if ( k < -1000.0LF ) return 0.0LF;
    double r = x - k * ln2;
    double sum = 1.0LF;
    for ( int i = 16; i > 0; i-- ) {
        sum = 1.0LF + sum * r / double(i);
    }
    return ldexp(sum, int(k));
}

double rlog(double x)
{
    double y = double(log(float(x)));
    double e = x * rexp(-y) - 1.0LF;
    return y + e - e * e / 2.0LF + e * e * e / 3.0LF;
}

double rpow(double x, double y)
{
    return x <= 0.0LF ? 0.0LF : rexp(y * rlog(x));
}

double sinOfReduced(double r)
{
    double r2 = r * r;
    double sum = 1.0LF;
    for ( int i = 10; i > 0; i-- ) {
        sum = 1.0LF - sum * r2 / double((2 * i) * (2 * i + 1));
    }
    return r * sum;
}

double cosOfReduced(double r)
{
    double r2 = r * r;
    double sum = 1.0LF;
    for ( int i = 10; i > 0; i-- ) {
        sum = 1.0LF - sum * r2 / double((2 * i - 1) * (2 * i));
    }
    return sum;
}

double rsin(double x)
{
    double k = roundEven(x / (0.5LF * REAL_PI));
    double r = x - k * (0.5LF * REAL_PI);
    int quadrant = int(k) & 3;
    double value = (quadrant & 1) == 0 ? sinOfReduced(r) : cosOfReduced(r);
    return (quadrant & 2) == 0 ? value : -value;
}

double rcos(double x)
{
    return rsin(x + 0.5LF * REAL_PI);
}

double ratan2(double y, double x)
{
    double length = sqrt(x * x + y * y);
    if ( length == 0.0LF ) return 0.0LF;
    double a = double(atan(float(y / length), float(x / length)));
    // Sine of the angle that is still missing
    double s = (y * rcos(a) - x * rsin(a)) / length;
    return a + s + s * s * s / 6.0LF;
}

double racos(double x)
{
    double c = clamp(x, -1.0LF, 1.0LF);
    return ratan2(sqrt(max(0.0LF, (1.0LF - c) * (1.0LF + c))), c);
}

double rcbrt(double x)
{
    if ( x == 0.0LF ) return 0.0LF;
    double a = abs(x);
    double y = rexp(rlog(a) / 3.0LF);
    y -= (y * y * y - a) / (3.0LF * y * y);
    return x < 0.0LF ? -y : y;
}
#else
float rexp(float x) { return exp(x); }
float rlog(float x) { return log(x); }
float rpow(float x, float y) { return x <= 0.0 ? 0.0 : pow(x, y); }
float rsin(float x) { return sin(x); }
float rcos(float x) { return cos(x); }
float ratan2(float y, float x) { return x == 0.0 && y == 0.0 ? 0.0 : atan(y, x); }
float racos(float x) { return acos(clamp(x, -1.0, 1.0)); }
float rcbrt(float x)
{
    if ( x == 0.0 ) return 0.0;
    float a = abs(x);
    float y = pow(a, 1.0 / 3.0);
    y -= (y * y * y - a) / (3.0 * y * y);
    return x < 0.0 ? -y : y;
}
#endif

#endif
