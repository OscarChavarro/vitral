#include <math.h>
#include <new>
#include <stddef.h>
#include <string.h>
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/AssociatedLegendreFunctions.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/LegendreCosineTables.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/SphericalHarmonicTransform.h"

/**
Transforms of the bandwidth of the given tables, which must outlive the
instance. The instance is invalid (see isValid()) when the tables are.
*/
SphericalHarmonicTransform::SphericalHarmonicTransform(
    const LegendreCosineTables &tables) :
    tables(tables),
    bandwidth(tables.getBandwidth()),
    layout(tables.getBandwidth()),
    legendreTransform(tables.getBandwidth()),
    gridTransform(2 * tables.getBandwidth())
{
}

/**
Workspace shared, one after the other, by the grid Fourier transforms and
the Legendre transforms.
*/
int
SphericalHarmonicTransform::getScratchpadSize() const
{
    int size = gridTransform.getWorkspaceSize();

    if ( legendreTransform.getForwardWorkspaceSize() > size ) {
        size = legendreTransform.getForwardWorkspaceSize();
    }
    if ( legendreTransform.getInverseWorkspaceSize() > size ) {
        size = legendreTransform.getInverseWorkspaceSize();
    }
    return size;
}

/**
Multiplies the coefficients of order 0 by zeroOrderFactor, and all the
others (negative orders included) by factor.
*/
void
SphericalHarmonicTransform::scaleCoefficients(double *realCoefficients,
                                              double *imaginaryCoefficients,
                                              double zeroOrderFactor,
                                              double factor) const
{
    int m;
    int l;
    int index;

    for ( m = 0; m < bandwidth; m++ ) {
        for ( l = m; l < bandwidth; l++ ) {
            index = layout.getIndex(m, l);
            if ( m == 0 ) {
                realCoefficients[index] *= zeroOrderFactor;
                imaginaryCoefficients[index] *= zeroOrderFactor;
            }
            else {
                realCoefficients[index] *= factor;
                imaginaryCoefficients[index] *= factor;
            }
            // Now for the negative order coefficients
            if ( m != 0 ) {
                index = layout.getIndex(-m, l);
                realCoefficients[index] *= factor;
                imaginaryCoefficients[index] *= factor;
            }
        }
    }
}

const LegendreCosineTables &
SphericalHarmonicTransform::getTables() const
{
    return tables;
}

const SphericalHarmonicCoefficientLayout &
SphericalHarmonicTransform::getLayout() const
{
    return layout;
}

int
SphericalHarmonicTransform::getBandwidth() const
{
    return bandwidth;
}

/**
Number of samples along each side of the grid: 2 * bandwidth.
*/
int
SphericalHarmonicTransform::getGridSize() const
{
    return 2 * bandwidth;
}

/**
Number of values of each (real or imaginary) sample grid: (2 * bandwidth)^2.
*/
int
SphericalHarmonicTransform::getNumberOfSamples() const
{
    return getGridSize() * getGridSize();
}

/**
Number of values of each (real or imaginary) coefficient array:
bandwidth^2.
*/
int
SphericalHarmonicTransform::getNumberOfCoefficients() const
{
    return layout.getNumberOfCoefficients();
}

bool
SphericalHarmonicTransform::isValid() const
{
    return tables.isValid() && legendreTransform.isValid() &&
        gridTransform.isValid();
}

/**
Computes the getNumberOfCoefficients() spherical harmonic coefficients of a
function sampled on the grid (getNumberOfSamples() values per array). When
realData is true the imaginary samples must still be given (as zeroes) and
the negative order coefficients come from the symmetry of real functions,
f(l, -m) = (-1)^m * conjugate(f(l, m)), instead of being computed.
*/
bool
SphericalHarmonicTransform::forward(const double *realSamples,
                                    const double *imaginarySamples,
                                    double *realCoefficients,
                                    double *imaginaryCoefficients,
                                    bool realData) const
{
    const int size = getGridSize();
    double *workspace;
    double *realFourier;
    double *imaginaryFourier;
    double *scratchpad;
    double *realPointer;
    double *imaginaryPointer;
    double powerOfMinusOne;
    int m;
    int i;
    int j;

    if ( !isValid() ) {
        return false;
    }
    workspace = new (std::nothrow)
        double[(2 * size * size) + getScratchpadSize()];
    if ( workspace == NULL ) {
        return false;
    }

    realFourier = workspace;
    imaginaryFourier = realFourier + (size * size);
    scratchpad = imaginaryFourier + (size * size);

    // Fourier transforms along phi
    gridTransform.forward(realSamples, imaginarySamples, realFourier,
                          imaginaryFourier, scratchpad);

    realPointer = realCoefficients;
    imaginaryPointer = imaginaryCoefficients;

    for ( m = 0; m < bandwidth; m++ ) {
        legendreTransform.forward(realFourier + (m * size), m,
                                  tables.getForwardTable(m), realPointer,
                                  scratchpad);
        realPointer += bandwidth - m;

        legendreTransform.forward(imaginaryFourier + (m * size), m,
                                  tables.getForwardTable(m), imaginaryPointer,
                                  scratchpad);
        imaginaryPointer += bandwidth - m;
    }

    if ( !realData ) {
        // Negative orders: here m indexes the rows of the Fourier data,
        // and the order is really size - m
        for ( m = bandwidth + 1; m < size; m++ ) {
            legendreTransform.forward(realFourier + (m * size), size - m,
                                      tables.getForwardTable(size - m),
                                      realPointer, scratchpad);
            if ( (m % 2) != 0 ) {
                for ( i = 0; i < m - bandwidth; i++ ) {
                    realPointer[i] *= -1.0;
                }
            }
            realPointer += m - bandwidth;

            legendreTransform.forward(imaginaryFourier + (m * size), size - m,
                                      tables.getForwardTable(size - m),
                                      imaginaryPointer, scratchpad);
            if ( (m % 2) != 0 ) {
                for ( i = 0; i < m - bandwidth; i++ ) {
                    imaginaryPointer[i] *= -1.0;
                }
            }
            imaginaryPointer += m - bandwidth;
        }
    }
    else {
        // Real data: f(l, -m) = (-1)^m * conjugate(f(l, m))
        powerOfMinusOne = 1.0;
        for ( i = 1; i < bandwidth; i++ ) {
            powerOfMinusOne *= -1.0;
            for ( j = i; j < bandwidth; j++ ) {
                const int positive = layout.getIndex(i, j);
                const int negative = layout.getIndex(-i, j);
                realCoefficients[negative] =
                    powerOfMinusOne * realCoefficients[positive];
                imaginaryCoefficients[negative] =
                    -1.0 * powerOfMinusOne * imaginaryCoefficients[positive];
            }
        }
    }

    delete[] workspace;

    // The normalization introduced by SpharmonicKit 2.6
    scaleCoefficients(realCoefficients, imaginaryCoefficients,
                      2. * sqrt(AssociatedLegendreFunctions::PI),
                      sqrt(2. * AssociatedLegendreFunctions::PI));
    return true;
}

/**
Synthesizes on the grid (getNumberOfSamples() values per array) the
function with the given getNumberOfCoefficients() spherical harmonic
coefficients. When realData is true the function is known to be real: the
imaginary coefficients must still be given, but the negative orders are
taken as the conjugates of the positive ones instead of being evaluated.
*/
bool
SphericalHarmonicTransform::inverse(const double *realCoefficients,
                                    const double *imaginaryCoefficients,
                                    double *realSamples,
                                    double *imaginarySamples,
                                    bool realData) const
{
    const int size = getGridSize();
    const int numberOfCoefficients = getNumberOfCoefficients();
    double *workspace;
    double *realFourier;
    double *imaginaryFourier;
    double *realLegendre;
    double *imaginaryLegendre;
    double *sinValues;
    double *angles;
    double *realScaled;
    double *imaginaryScaled;
    double *scratchpad;
    const double *realPointer;
    const double *imaginaryPointer;
    int m;
    int i;

    if ( !isValid() ) {
        return false;
    }
    workspace = new (std::nothrow)
        double[(2 * size * size) + (4 * size) + (2 * numberOfCoefficients) +
               getScratchpadSize()];
    if ( workspace == NULL ) {
        return false;
    }

    realFourier = workspace;
    imaginaryFourier = realFourier + (size * size);
    realLegendre = imaginaryFourier + (size * size);
    imaginaryLegendre = realLegendre + size;
    sinValues = imaginaryLegendre + size;
    angles = sinValues + size;
    realScaled = angles + size;
    imaginaryScaled = realScaled + numberOfCoefficients;
    scratchpad = imaginaryScaled + numberOfCoefficients;

    AssociatedLegendreFunctions::computeChebyshevNodeAngles(size, angles);
    for ( i = 0; i < size; i++ ) {
        sinValues[i] = sin(angles[i]);
    }

    // Undo the normalization introduced by SpharmonicKit 2.6, on a copy
    // (the original changed the input coefficients)
    memcpy(realScaled, realCoefficients,
           sizeof(double) * numberOfCoefficients);
    memcpy(imaginaryScaled, imaginaryCoefficients,
           sizeof(double) * numberOfCoefficients);
    scaleCoefficients(realScaled, imaginaryScaled,
                      1. / (2. * sqrt(AssociatedLegendreFunctions::PI)),
                      1. / sqrt(2. * AssociatedLegendreFunctions::PI));

    // All the inverse Legendre transforms
    realPointer = realScaled;
    imaginaryPointer = imaginaryScaled;
    for ( m = 0; m < bandwidth; m++ ) {
        legendreTransform.inverse(realPointer, m, tables.getInverseTable(m),
                                  sinValues, realLegendre, scratchpad);
        legendreTransform.inverse(imaginaryPointer, m,
                                  tables.getInverseTable(m), sinValues,
                                  imaginaryLegendre, scratchpad);

        // Stored by rows, transposed before the inverse Fourier transform
        memcpy(realFourier + (m * size), realLegendre, sizeof(double) * size);
        memcpy(imaginaryFourier + (m * size), imaginaryLegendre,
               sizeof(double) * size);

        realPointer += bandwidth - m;
        imaginaryPointer += bandwidth - m;
    }

    // Order m = bandwidth is zero by definition
    memset(realFourier + (bandwidth * size), 0, sizeof(double) * size);
    memset(imaginaryFourier + (bandwidth * size), 0, sizeof(double) * size);

    if ( !realData ) {
        // Negative orders
        for ( m = bandwidth + 1; m < size; m++ ) {
            legendreTransform.inverse(realPointer, size - m,
                                      tables.getInverseTable(size - m),
                                      sinValues, realLegendre, scratchpad);
            legendreTransform.inverse(imaginaryPointer, size - m,
                                      tables.getInverseTable(size - m),
                                      sinValues, imaginaryLegendre,
                                      scratchpad);

            if ( (m % 2) != 0 ) {
                for ( i = 0; i < size; i++ ) {
                    realLegendre[i] *= -1.0;
                    imaginaryLegendre[i] *= -1.0;
                }
            }

            memcpy(realFourier + (m * size), realLegendre,
                   sizeof(double) * size);
            memcpy(imaginaryFourier + (m * size), imaginaryLegendre,
                   sizeof(double) * size);

            realPointer += bandwidth - (size - m);
            imaginaryPointer += bandwidth - (size - m);
        }
    }
    else {
        // Real data: the negative orders are the conjugates
        for ( m = bandwidth + 1; m < size; m++ ) {
            memcpy(realFourier + (m * size), realFourier + ((size - m) * size),
                   sizeof(double) * size);
            memcpy(imaginaryFourier + (m * size),
                   imaginaryFourier + ((size - m) * size),
                   sizeof(double) * size);
            for ( i = 0; i < size; i++ ) {
                imaginaryFourier[(m * size) + i] *= -1.0;
            }
        }
    }

    GridFourierTransform::transpose(realFourier, size);
    GridFourierTransform::transpose(imaginaryFourier, size);

    gridTransform.inverse(realFourier, imaginaryFourier, realSamples,
                          imaginarySamples, scratchpad);

    delete[] workspace;
    return true;
}

/**
Computes the bandwidth zonal (order 0) coefficients of a function sampled
on the grid, as convolutions use them: realCoefficients and
imaginaryCoefficients receive bandwidth values each, f(0, l) at position l.
When realData is true the imaginary coefficients are set to zero.

Unlike the original FZT_semi_disk(), which read its table from the
Semi_bw<bandwidth>.dat file, this uses the tables of the instance, and it
clears only the bandwidth imaginary values (the original cleared 2 *
bandwidth, past the end of the array).
*/
bool
SphericalHarmonicTransform::zonalForward(const double *realSamples,
                                         const double *imaginarySamples,
                                         double *realCoefficients,
                                         double *imaginaryCoefficients,
                                         bool realData) const
{
    const int size = getGridSize();
    double *workspace;
    double *realZero;
    double *imaginaryZero;
    double *scratchpad;
    double sizeAsDouble;
    double realSum;
    double imaginarySum;
    double factor;
    int i;
    int j;
    int l;
    int index;

    if ( !isValid() ) {
        return false;
    }
    workspace = new (std::nothrow)
        double[(2 * size) + legendreTransform.getForwardWorkspaceSize()];
    if ( workspace == NULL ) {
        return false;
    }

    realZero = workspace;
    imaginaryZero = realZero + size;
    scratchpad = imaginaryZero + size;

    // The order 0 Fourier components: the normalized sums of the rows
    sizeAsDouble = (double)size;
    for ( i = 0; i < size; i++ ) {
        realSum = 0.0;
        imaginarySum = 0.0;
        for ( j = 0; j < size; j++ ) {
            realSum += realSamples[(i * size) + j];
            imaginarySum += imaginarySamples[(i * size) + j];
        }
        realZero[i] = realSum / sizeAsDouble;
        imaginaryZero[i] = imaginarySum / sizeAsDouble;
    }

    legendreTransform.forward(realZero, 0, tables.getForwardTable(0),
                              realCoefficients, scratchpad);

    if ( !realData ) {
        legendreTransform.forward(imaginaryZero, 0, tables.getForwardTable(0),
                                  imaginaryCoefficients, scratchpad);
    }
    else {
        memset(imaginaryCoefficients, 0, sizeof(double) * bandwidth);
    }

    delete[] workspace;

    // The normalization introduced by SpharmonicKit 2.6
    factor = 2. * sqrt(AssociatedLegendreFunctions::PI);
    for ( l = 0; l < bandwidth; l++ ) {
        index = layout.getIndex(0, l);
        realCoefficients[index] *= factor;
        imaginaryCoefficients[index] *= factor;
    }
    return true;
}

/**
Multiplies the getNumberOfCoefficients() coefficients of a function by the
bandwidth zonal coefficients of a filter (as zonalForward() returns them),
following the convolution theorem of Driscoll and Healy:
result(m, l) = sqrt(4 pi / (2l + 1)) * filter(0, l) * data(m, l).
*/
void
SphericalHarmonicTransform::multiplyByZonalFilter(
    const double *realDataCoefficients,
    const double *imaginaryDataCoefficients,
    const double *realFilterCoefficients,
    const double *imaginaryFilterCoefficients,
    double *realResult, double *imaginaryResult) const
{
    const int size = getGridSize();
    const double *realDataPointer;
    const double *imaginaryDataPointer;
    double *realResultPointer;
    double *imaginaryResultPointer;
    int m;
    int l;

    realDataPointer = realDataCoefficients;
    imaginaryDataPointer = imaginaryDataCoefficients;
    realResultPointer = realResult;
    imaginaryResultPointer = imaginaryResult;

    for ( m = 0; m < bandwidth; m++ ) {
        for ( l = m; l < bandwidth; l++ ) {
            realResultPointer[l - m] =
                (realFilterCoefficients[l] * realDataPointer[l - m]) -
                (imaginaryFilterCoefficients[l] * imaginaryDataPointer[l - m]);
            imaginaryResultPointer[l - m] =
                (realFilterCoefficients[l] * imaginaryDataPointer[l - m]) +
                (imaginaryFilterCoefficients[l] * realDataPointer[l - m]);

            realResultPointer[l - m] *=
                sqrt(4 * AssociatedLegendreFunctions::PI / (2 * l + 1));
            imaginaryResultPointer[l - m] *=
                sqrt(4 * AssociatedLegendreFunctions::PI / (2 * l + 1));
        }
        realDataPointer += bandwidth - m;
        imaginaryDataPointer += bandwidth - m;
        realResultPointer += bandwidth - m;
        imaginaryResultPointer += bandwidth - m;
    }
    for ( m = bandwidth + 1; m < size; m++ ) {
        for ( l = size - m; l < bandwidth; l++ ) {
            realResultPointer[l - size + m] =
                (realFilterCoefficients[l] * realDataPointer[l - size + m]) -
                (imaginaryFilterCoefficients[l] *
                 imaginaryDataPointer[l - size + m]);
            imaginaryResultPointer[l - size + m] =
                (realFilterCoefficients[l] *
                 imaginaryDataPointer[l - size + m]) +
                (imaginaryFilterCoefficients[l] *
                 realDataPointer[l - size + m]);

            realResultPointer[l - size + m] *=
                sqrt(4 * AssociatedLegendreFunctions::PI / (2 * l + 1));
            imaginaryResultPointer[l - size + m] *=
                sqrt(4 * AssociatedLegendreFunctions::PI / (2 * l + 1));
        }
        realDataPointer += m - bandwidth;
        imaginaryDataPointer += m - bandwidth;
        realResultPointer += m - bandwidth;
        imaginaryResultPointer += m - bandwidth;
    }
}

/**
Convolves a real function with a real zonal filter, both sampled on the
grid, leaving the result on the grid: forward() of the data, zonalForward()
of the filter, multiplyByZonalFilter() and inverse().
*/
bool
SphericalHarmonicTransform::convolve(const double *realData,
                                     const double *imaginaryData,
                                     const double *realFilter,
                                     const double *imaginaryFilter,
                                     double *realResult,
                                     double *imaginaryResult) const
{
    const int numberOfCoefficients = getNumberOfCoefficients();
    double *workspace;
    double *realDataCoefficients;
    double *imaginaryDataCoefficients;
    double *realProduct;
    double *imaginaryProduct;
    double *realFilterCoefficients;
    double *imaginaryFilterCoefficients;
    bool success;

    if ( !isValid() ) {
        return false;
    }
    workspace = new (std::nothrow)
        double[(4 * numberOfCoefficients) + (2 * bandwidth)];
    if ( workspace == NULL ) {
        return false;
    }

    realDataCoefficients = workspace;
    imaginaryDataCoefficients = realDataCoefficients + numberOfCoefficients;
    realProduct = imaginaryDataCoefficients + numberOfCoefficients;
    imaginaryProduct = realProduct + numberOfCoefficients;
    realFilterCoefficients = imaginaryProduct + numberOfCoefficients;
    imaginaryFilterCoefficients = realFilterCoefficients + bandwidth;

    success = forward(realData, imaginaryData, realDataCoefficients,
                      imaginaryDataCoefficients, true) &&
        zonalForward(realFilter, imaginaryFilter, realFilterCoefficients,
                     imaginaryFilterCoefficients, true);
    if ( success ) {
        multiplyByZonalFilter(realDataCoefficients, imaginaryDataCoefficients,
                              realFilterCoefficients,
                              imaginaryFilterCoefficients, realProduct,
                              imaginaryProduct);
        success = inverse(realProduct, imaginaryProduct, realResult,
                          imaginaryResult, true);
    }

    delete[] workspace;
    return success;
}
