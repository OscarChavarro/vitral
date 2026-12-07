#include <string.h>
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/FastFourierTransform.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/RootsOfUnity.h"

const int FastFourierTransform::MINIMUM_SIZE;
const int FastFourierTransform::MAXIMUM_SIZE;

/**
The transform is valid (see isValid()) only for a power of two size between
MINIMUM_SIZE and MAXIMUM_SIZE.
*/
FastFourierTransform::FastFourierTransform(int size) :
    size(size),
    log2Size(computeLog2(size))
{
}

/**
Returns log2(value) for a power of two value up to 65536, -1 otherwise.
*/
int
FastFourierTransform::computeLog2(int value)
{
    int exponent;

    for ( exponent = 0; exponent <= 16; exponent++ ) {
        if ( value == (1 << exponent) ) {
            return exponent;
        }
    }
    return -1;
}

/**
Index whose log2(size) bits are those of index in reverse order (the bit
reverse permutation of the original indextables.c tables).
*/
int
FastFourierTransform::getBitReversedIndex(int index) const
{
    int reversed = 0;
    int bit;

    for ( bit = 0; bit < log2Size; bit++ ) {
        reversed = (reversed << 1) | ((index >> bit) & 1);
    }
    return reversed;
}

/**
Bit reverse permutes data (size values) in place; workspace needs size
values.
*/
void
FastFourierTransform::bitReverse(double *data, double *workspace) const
{
    int i;

    for ( i = 0; i < size; i++ ) {
        workspace[i] = data[getBitReversedIndex(i)];
    }
    memcpy(data, workspace, sizeof(double) * size);
}

int
FastFourierTransform::getSize() const
{
    return size;
}

bool
FastFourierTransform::isValid() const
{
    return log2Size >= 1 && size >= MINIMUM_SIZE && size <= MAXIMUM_SIZE &&
        size <= RootsOfUnity::MAXIMUM_ORDER;
}

/**
Number of doubles evaluate() needs as workspace: 2 * size.
*/
int
FastFourierTransform::getEvaluateWorkspaceSize() const
{
    return 2 * size;
}

/**
Number of doubles interpolate() needs as workspace: 4 * size.
*/
int
FastFourierTransform::getInterpolateWorkspaceSize() const
{
    return 4 * size;
}

/**
Evaluates the polynomial with complex coefficients (reals, imaginaries;
size each, lowest degree first) at the size roots of unity, leaving the
values in natural order in realValues and imaginaryValues (size each). The
inputs are not modified and must not overlap the outputs; workspace needs
getEvaluateWorkspaceSize() values.
*/
void
FastFourierTransform::evaluate(const double *reals, const double *imaginaries,
                               double *realValues, double *imaginaryValues,
                               double *workspace) const
{
    const double *rootPointer;
    double *realCoefficientPointer;
    double *imaginaryCoefficientPointer;
    double *realRemainderPointer;
    double *imaginaryRemainderPointer;
    double realTemporal;
    double imaginaryTemporal;
    double root0;
    double root1;
    int remainderSize;
    int j;
    int k;
    int level;
    int toggle;

    memcpy(workspace, reals, sizeof(double) * size);
    memcpy(workspace + size, imaginaries, sizeof(double) * size);

    rootPointer = RootsOfUnity::getBitReversedRoots();
    remainderSize = size / 2;
    realCoefficientPointer = workspace;
    imaginaryCoefficientPointer = workspace + size;
    realRemainderPointer = realValues;
    imaginaryRemainderPointer = imaginaryValues;
    toggle = 0;

    for ( level = 0; level < log2Size; level++ ) {
        for ( k = 0; k < size; k += remainderSize ) {
            root0 = rootPointer[0];
            root1 = rootPointer[1];
            for ( j = 0; j < remainderSize; j++ ) {
                realTemporal =
                    (root0 * realCoefficientPointer[remainderSize + j]) -
                    (root1 * imaginaryCoefficientPointer[remainderSize + j]);
                imaginaryTemporal =
                    (root0 * imaginaryCoefficientPointer[remainderSize + j]) +
                    (root1 * realCoefficientPointer[remainderSize + j]);
                realRemainderPointer[j] =
                    realTemporal + realCoefficientPointer[j];
                imaginaryRemainderPointer[j] =
                    imaginaryTemporal + imaginaryCoefficientPointer[j];
            }
            realRemainderPointer += remainderSize;
            imaginaryRemainderPointer += remainderSize;
            rootPointer += 2;
            toggle++;
            if ( (toggle % 2) == 0 ) {
                // On the first level there is a single dividend, which
                // every pair of remainders shares
                if ( level != 0 ) {
                    realCoefficientPointer += 2 * remainderSize;
                    imaginaryCoefficientPointer += 2 * remainderSize;
                }
                else {
                    realCoefficientPointer = workspace;
                    imaginaryCoefficientPointer = workspace + size;
                }
            }
        }

        if ( (level % 2) == 0 ) {
            realCoefficientPointer = realValues;
            imaginaryCoefficientPointer = imaginaryValues;
            realRemainderPointer = workspace;
            imaginaryRemainderPointer = workspace + size;
        }
        else {
            realCoefficientPointer = workspace;
            imaginaryCoefficientPointer = workspace + size;
            realRemainderPointer = realValues;
            imaginaryRemainderPointer = imaginaryValues;
        }

        remainderSize /= 2;
        rootPointer = RootsOfUnity::getBitReversedRoots();
    }
    if ( (level % 2) == 0 ) {
        memcpy(realValues, workspace, sizeof(double) * size);
        memcpy(imaginaryValues, workspace + size, sizeof(double) * size);
    }

    bitReverse(realValues, workspace);
    bitReverse(imaginaryValues, workspace);
}

/**
Interpolates size samples (reals, imaginaries, given in natural order) at
the roots of unity, leaving the size normalized coefficients, lowest degree
first, in realCoefficients and imaginaryCoefficients (size each). The inputs
are not modified and must not overlap the outputs; workspace needs
getInterpolateWorkspaceSize() values.
*/
void
FastFourierTransform::interpolate(const double *reals,
                                  const double *imaginaries,
                                  double *realCoefficients,
                                  double *imaginaryCoefficients,
                                  double *workspace) const
{
    const double *rootPointer;
    double *realHighPointer;
    double *imaginaryHighPointer;
    double *realLowPointer;
    double *imaginaryLowPointer;
    double realTemporal0;
    double imaginaryTemporal0;
    double realTemporal1;
    double imaginaryTemporal1;
    double root0;
    double root1;
    double root2;
    double root3;
    double sizeAsDouble;
    int degree;
    int j;
    int k;
    int level;
    int toggle;
    int upperLimit;

    sizeAsDouble = (double)size;

    // Normalize and bring the samples to bit reversed order
    for ( j = 0; j < size; j++ ) {
        workspace[j] = reals[j] / sizeAsDouble;
        workspace[j + size] = imaginaries[j] / sizeAsDouble;
    }
    bitReverse(workspace, workspace + (2 * size));
    bitReverse(workspace + size, workspace + (2 * size));

    rootPointer = RootsOfUnity::getBitReversedRoots();
    degree = 1;
    realLowPointer = workspace;
    imaginaryLowPointer = workspace + size;
    realHighPointer = realCoefficients;
    imaginaryHighPointer = imaginaryCoefficients;
    toggle = 0;

    for ( level = 1; level <= log2Size; level++ ) {
        upperLimit = size / (2 * degree);
        for ( k = 0; k < upperLimit; k++ ) {
            for ( j = 0; j < degree; j++ ) {
                realHighPointer[j] =
                    realLowPointer[j] + realLowPointer[j + degree];
                imaginaryHighPointer[j] =
                    imaginaryLowPointer[j] + imaginaryLowPointer[j + degree];
            }
            realHighPointer += degree;
            imaginaryHighPointer += degree;

            root0 = rootPointer[0];
            root1 = rootPointer[1];
            root2 = rootPointer[2];
            root3 = rootPointer[3];

            for ( j = 0; j < degree; j++ ) {
                realTemporal0 = (root0 * realLowPointer[j]) -
                    (-root1 * imaginaryLowPointer[j]);
                imaginaryTemporal0 = (root0 * imaginaryLowPointer[j]) +
                    (-root1 * realLowPointer[j]);
                realTemporal1 = (root2 * realLowPointer[j + degree]) -
                    (-root3 * imaginaryLowPointer[j + degree]);
                imaginaryTemporal1 =
                    (root2 * imaginaryLowPointer[j + degree]) +
                    (-root3 * realLowPointer[j + degree]);
                realHighPointer[j] = realTemporal0 + realTemporal1;
                imaginaryHighPointer[j] =
                    imaginaryTemporal0 + imaginaryTemporal1;
            }

            realHighPointer += degree;
            imaginaryHighPointer += degree;
            realLowPointer += (2 * degree);
            imaginaryLowPointer += (2 * degree);
            rootPointer += 4;
        }

        if ( (level % 2) != 0 ) {
            realLowPointer = realCoefficients;
            imaginaryLowPointer = imaginaryCoefficients;
            realHighPointer = workspace;
            imaginaryHighPointer = workspace + size;
        }
        else {
            realHighPointer = realCoefficients;
            imaginaryHighPointer = imaginaryCoefficients;
            realLowPointer = workspace;
            imaginaryLowPointer = workspace + size;
        }
        degree *= 2;
        rootPointer = RootsOfUnity::getBitReversedRoots();
        toggle++;
    }

    if ( (toggle % 2) == 0 ) {
        memcpy(realCoefficients, workspace, sizeof(double) * size);
        memcpy(imaginaryCoefficients, workspace + size, sizeof(double) * size);
    }
}
