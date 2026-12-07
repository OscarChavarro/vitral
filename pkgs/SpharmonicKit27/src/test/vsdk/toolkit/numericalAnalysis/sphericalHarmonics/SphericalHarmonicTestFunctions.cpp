#include <math.h>
#include <new>
#include <string.h>
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/SphericalHarmonicCoefficientLayout.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/SphericalHarmonicTestFunctions.h"

const int SphericalHarmonicTestFunctions::GOLDEN_BANDWIDTH;
const double SphericalHarmonicTestFunctions::PI = 3.14159265358979323846;

DoubleBuffer::DoubleBuffer(int size) :
    values(new double[size]()),
    size(size)
{
}

DoubleBuffer::~DoubleBuffer()
{
    delete[] values;
}

double *
DoubleBuffer::get()
{
    return values;
}

const double *
DoubleBuffer::get() const
{
    return values;
}

int
DoubleBuffer::getSize() const
{
    return size;
}

double &
DoubleBuffer::operator[](int index)
{
    return values[index];
}

double
DoubleBuffer::operator[](int index) const
{
    return values[index];
}

PseudoRandomSequence::PseudoRandomSequence(unsigned int seed) :
    state(seed)
{
}

double
PseudoRandomSequence::next()
{
    state = state * 1103515245u + 12345u;
    return ((state >> 8) & 0xffff) / 65536.0 - 0.5;
}

void
PseudoRandomSequence::fill(double *values, int count)
{
    int i;

    for ( i = 0; i < count; i++ ) {
        values[i] = next();
    }
}

/**
Colatitude of the samples of the given grid row: (2 row + 1) pi / (4 bw).
*/
double
SphericalHarmonicTestFunctions::getColatitude(int row, int bandwidth)
{
    return (2 * row + 1) * PI / (4 * bandwidth);
}

/**
Longitude of the samples of the given grid column: 2 pi column / (2 bw).
*/
double
SphericalHarmonicTestFunctions::getLongitude(int column, int bandwidth)
{
    return 2 * PI * column / (2 * bandwidth);
}

/**
Samples function(colatitude, longitude) on the (2 bw) x (2 bw) grid.
*/
void
SphericalHarmonicTestFunctions::sample(int bandwidth,
                                       double (*function)(double, double),
                                       double *samples)
{
    const int size = 2 * bandwidth;
    int i;
    int j;

    for ( i = 0; i < size; i++ ) {
        for ( j = 0; j < size; j++ ) {
            samples[i * size + j] = function(getColatitude(i, bandwidth),
                                             getLongitude(j, bandwidth));
        }
    }
}

double
SphericalHarmonicTestFunctions::maximumDifference(const double *a,
                                                  const double *b, int count)
{
    double maximum = 0.0;
    int i;

    for ( i = 0; i < count; i++ ) {
        if ( fabs(a[i] - b[i]) > maximum ) {
            maximum = fabs(a[i] - b[i]);
        }
    }
    return maximum;
}

double
SphericalHarmonicTestFunctions::maximumAbsolute(const double *values,
                                                int count)
{
    double maximum = 0.0;
    int i;

    for ( i = 0; i < count; i++ ) {
        if ( fabs(values[i]) > maximum ) {
            maximum = fabs(values[i]);
        }
    }
    return maximum;
}

bool
SphericalHarmonicTestFunctions::sameBits(const double *a, const double *b,
                                         int count)
{
    return memcmp(a, b, sizeof(double) * count) == 0;
}

/**
The 64 x 64 binary image of the old SpharmonicKit27 Java test program: 0 on
the quadrants x < 32, y < 32 and x > 32, y > 32, 1 elsewhere.
*/
void
SphericalHarmonicTestFunctions::fillCheckerboard(double *samples)
{
    int x;
    int y;

    for ( y = 0; y < 64; y++ ) {
        for ( x = 0; x < 64; x++ ) {
            if ( (x < 32 && y < 32) || (x > 32 && y > 32) ) {
                samples[y * 64 + x] = 0.0;
            }
            else {
                samples[y * 64 + x] = 1.0;
            }
        }
    }
}

/**
The same image as fillCheckerboard(), as the Java program passed it: 0 and
-1 bytes.
*/
void
SphericalHarmonicTestFunctions::fillCheckerboardBytes(signed char *pixels)
{
    int x;
    int y;

    for ( y = 0; y < 64; y++ ) {
        for ( x = 0; x < 64; x++ ) {
            if ( (x < 32 && y < 32) || (x > 32 && y > 32) ) {
                pixels[y * 64 + x] = 0;
            }
            else {
                pixels[y * 64 + x] = -1;
            }
        }
    }
}

/**
64 x 64 grid with exactly representable values: ((7y + 13x) mod 17) / 16.
*/
void
SphericalHarmonicTestFunctions::fillIntegerPattern(double *samples)
{
    int x;
    int y;

    for ( y = 0; y < 64; y++ ) {
        for ( x = 0; x < 64; x++ ) {
            samples[y * 64 + x] = ((y * 7 + x * 13) % 17) / 16.0;
        }
    }
}

/**
64 x 64 grid with exactly representable values: ((5y + 3x) mod 11) / 10.
*/
void
SphericalHarmonicTestFunctions::fillSecondIntegerPattern(double *samples)
{
    int x;
    int y;

    for ( y = 0; y < 64; y++ ) {
        for ( x = 0; x < 64; x++ ) {
            samples[y * 64 + x] = ((y * 5 + x * 3) % 11) / 10.0;
        }
    }
}

/**
64 x 64 filter grid: ((3y + x) mod 5) / 4 on the first 8 rows, 0 elsewhere.
*/
void
SphericalHarmonicTestFunctions::fillZonalFilter(double *samples)
{
    int x;
    int y;

    for ( y = 0; y < 64; y++ ) {
        for ( x = 0; x < 64; x++ ) {
            if ( y < 8 ) {
                samples[y * 64 + x] = ((y * 3 + x) % 5) / 4.0;
            }
            else {
                samples[y * 64 + x] = 0.0;
            }
        }
    }
}

/**
Random coefficients of a function of the given bandwidth. For a real
function the negative orders follow f(l, -m) = (-1)^m conjugate(f(l, m))
and the order 0 coefficients are real.
*/
void
SphericalHarmonicTestFunctions::fillRandomCoefficients(
    int bandwidth, unsigned int seed, bool realFunction,
    double *realCoefficients, double *imaginaryCoefficients)
{
    const SphericalHarmonicCoefficientLayout layout(bandwidth);
    PseudoRandomSequence random(seed);
    int m;
    int l;

    for ( m = 1 - bandwidth; m < bandwidth; m++ ) {
        for ( l = (m < 0 ? -m : m); l < bandwidth; l++ ) {
            realCoefficients[layout.getIndex(m, l)] = random.next();
            imaginaryCoefficients[layout.getIndex(m, l)] = random.next();
        }
    }
    if ( !realFunction ) {
        return;
    }
    for ( l = 0; l < bandwidth; l++ ) {
        imaginaryCoefficients[layout.getIndex(0, l)] = 0.0;
    }
    for ( m = 1; m < bandwidth; m++ ) {
        const double sign = (m % 2) == 0 ? 1.0 : -1.0;
        for ( l = m; l < bandwidth; l++ ) {
            realCoefficients[layout.getIndex(-m, l)] =
                sign * realCoefficients[layout.getIndex(m, l)];
            imaginaryCoefficients[layout.getIndex(-m, l)] =
                -sign * imaginaryCoefficients[layout.getIndex(m, l)];
        }
    }
}

/**
First 16 real coefficients of fillCheckerboard(), as the original C
SpharmonicKit27 library computed them (its imaginary parts are all 0).
*/
const double *
SphericalHarmonicTestFunctions::getCheckerboardRealCoefficients()
{
    static const double COEFFICIENTS[16] = {
        1.8422790176070085, -0.025779866752618279, -0.047018307941980746,
        0.013269358342937096, 0.047111639578262407, -0.012169762371591527,
        -0.046870681924153779, 0.012925767675385226, 0.046472058598606328,
        -0.014324169344632787, -0.045946823087130662, 0.016008770188350289,
        0.045304714704090532, -0.01783394749270794, -0.044550406465554027,
        0.01972717393496037
    };
    return COEFFICIENTS;
}
