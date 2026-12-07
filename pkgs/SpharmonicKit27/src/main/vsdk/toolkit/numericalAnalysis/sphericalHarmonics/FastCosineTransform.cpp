#include <string.h>
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/ChebyshevSupermoduli.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/FastCosineTransform.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/OurPermutation.h"

const int FastCosineTransform::MINIMUM_SIZE;
const int FastCosineTransform::MAXIMUM_SIZE;

/**
The transform is valid (see isValid()) only for power of two sizes with
MINIMUM_SIZE <= numberOfCoefficients <= numberOfSamples <= MAXIMUM_SIZE.
*/
FastCosineTransform::FastCosineTransform(int numberOfSamples,
                                         int numberOfCoefficients) :
    numberOfSamples(numberOfSamples),
    numberOfCoefficients(numberOfCoefficients)
{
}

bool
FastCosineTransform::isPowerOfTwo(int value)
{
    return value > 0 && (value & (value - 1)) == 0;
}

/**
Stores in output the n values of input in reverse order (n even, input and
output not overlapping), with the unrolling of the original reverse_it().
*/
void
FastCosineTransform::reverse(const double *input, double *output, int n)
{
    int i;
    int half;

    half = n / 2;

    if ( half >= 4 ) {
        for ( i = 0; i < (half % 4); ++i ) {
            output[i] = input[n - 1 - i];
            output[n - 1 - i] = input[i];
        }
        for ( ; i < half; i += 4 ) {
            output[i] = input[n - i - 1];
            output[i + 1] = input[n - i - 2];
            output[i + 2] = input[n - i - 3];
            output[i + 3] = input[n - i - 4];

            output[n - i - 1] = input[i];
            output[n - i - 2] = input[i + 1];
            output[n - i - 3] = input[i + 2];
            output[n - i - 4] = input[i + 3];
        }
    }
    else if ( half == 2 ) {
        output[0] = input[n - 1];
        output[1] = input[n - 2];
        output[n - 1] = input[0];
        output[n - 2] = input[1];
    }
    else if ( half == 3 ) {
        output[0] = input[n - 1];
        output[1] = input[n - 2];
        output[2] = input[n - 3];
        output[n - 1] = input[0];
        output[n - 2] = input[1];
        output[n - 3] = input[2];
    }
    else {
        output[0] = input[n - 1];
        output[n - 1] = input[0];
    }
}

/**
Adds up, for every i < k, the values data[i], data[i + k], data[i + 2k],
... (n values in data), into result[i].
*/
void
FastCosineTransform::partitionAdd(const double *data, double *result, int n,
                                  int k)
{
    int i;
    int j;
    double sum;

    for ( i = 0; i < k; i++ ) {
        sum = 0.0;
        for ( j = i; j < n; j += k ) {
            sum += data[j];
        }
        result[i] = sum;
    }
}

/**
Remainder of dividing the Chebyshev series dividend (n coefficients, from
high to low degree) by the modulus T_(n/2) + modulus * T_0, as n / 2
coefficients from high to low degree (the original ChebyDivRem()).
*/
void
FastCosineTransform::divideChebyshevSeries(const double *dividend,
                                           double modulus, double *remainder,
                                           int n)
{
    int remainderSize;
    int d;
    int floorIndex;
    int halfRemainderSize;
    double twiceModulus;

    remainderSize = n / 2;
    twiceModulus = 2.0 * modulus;
    floorIndex = (remainderSize - 1) / 2;
    halfRemainderSize = remainderSize / 2;

    for ( d = 0; d < floorIndex; d++ ) {
        remainder[d] = -twiceModulus * dividend[d] -
            dividend[remainderSize - d - 2] + dividend[remainderSize + d];
        remainder[d + halfRemainderSize] =
            -dividend[halfRemainderSize - 2 - d] -
            twiceModulus * dividend[d + halfRemainderSize] +
            dividend[remainderSize + d + halfRemainderSize];
    }
    remainder[floorIndex] = dividend[floorIndex + remainderSize] -
        dividend[floorIndex] - (twiceModulus * dividend[floorIndex]);

    remainder[remainderSize - 1] =
        dividend[n - 1] - (modulus * dividend[remainderSize - 1]);
}

int
FastCosineTransform::getNumberOfSamples() const
{
    return numberOfSamples;
}

int
FastCosineTransform::getNumberOfCoefficients() const
{
    return numberOfCoefficients;
}

bool
FastCosineTransform::isValid() const
{
    return isPowerOfTwo(numberOfSamples) &&
        isPowerOfTwo(numberOfCoefficients) &&
        numberOfCoefficients >= MINIMUM_SIZE &&
        numberOfCoefficients <= numberOfSamples &&
        numberOfSamples <= MAXIMUM_SIZE &&
        numberOfSamples <= OurPermutation::MAXIMUM_SIZE &&
        numberOfSamples <= ChebyshevSupermoduli::MAXIMUM_LEVEL_SIZE;
}

/**
Number of doubles forward() and inverse() need as workspace:
2 * numberOfSamples.
*/
int
FastCosineTransform::getWorkspaceSize() const
{
    return 2 * numberOfSamples;
}

/**
Computes the first numberOfCoefficients Chebyshev coefficients (lowest
degree first) of numberOfSamples samples taken at the Chebyshev nodes. The
samples are not modified and must not overlap coefficients; workspace needs
getWorkspaceSize() values.
*/
void
FastCosineTransform::forward(const double *samples, double *coefficients,
                             double *workspace) const
{
    const int n = numberOfSamples;
    const int k = numberOfCoefficients;
    double *lowPolynomial;
    double *highPolynomial;
    double *lowPointer;
    double *highPointer;
    double *top;
    const double *modulusPointer;
    double twoOverN;
    double modulus0;
    double e0;
    double e1;
    double f0;
    double f1;
    int p2;
    int p3;
    int i;
    int j;
    int levelSize;
    int highSize;
    int lowSize;
    int loopCounter;

    lowPolynomial = workspace;
    lowPointer = lowPolynomial;
    highPolynomial = workspace + n;
    highPointer = highPolynomial;

    levelSize = n;
    modulusPointer = ChebyshevSupermoduli::getSupermoduli(levelSize);

    OurPermutation::permute(samples, lowPolynomial, n);

    // In what follows, modulusPointer[i + 1] = -modulusPointer[i] for even i

    // First level of interpolation
    for ( i = 0; i < n; i += 2 ) {
        *highPointer++ = *lowPointer + *(lowPointer + 1);
        *highPointer++ = *modulusPointer * (*(lowPointer + 1) - *lowPointer);
        modulusPointer += 2;
        lowPointer += 2;
    }

    lowPointer = highPolynomial;
    highPointer = lowPolynomial;
    loopCounter = 0;

    // Higher order interpolations
    if ( k > 2 ) {
        levelSize /= 2;
        modulusPointer = ChebyshevSupermoduli::getSupermoduli(levelSize);
        highSize = 4;
        lowSize = 2;

        p2 = lowSize - 1;
        p3 = 1;

        while ( highSize <= k ) {
            for ( j = 0; j < n; j += highSize ) {
                // Low order coefficients first
                for ( i = 0; i < lowSize; i++ ) {
                    *highPointer++ = lowPointer[i] + lowPointer[i + lowSize];
                }

                // Now the higher order ones
                modulus0 = modulusPointer[0];
                *highPointer++ = modulus0 * (lowPointer[lowSize] - lowPointer[0]);
                modulus0 *= 2.0;

                e0 = modulus0 * (lowPointer[p3 + lowSize] - lowPointer[p3]);
                e1 = lowPointer[p2 + lowSize] + lowPointer[p2];
                *highPointer++ = e0 - e1;
                p2--;
                p3++;

                for ( i = 0; i < (lowSize - 2); i += 2 ) {
                    e0 = -lowPointer[p3] + lowPointer[p3 + lowSize];
                    f0 = -lowPointer[p3 + 1] + lowPointer[p3 + lowSize + 1];
                    f1 = lowPointer[p2 - 1] + lowPointer[p2 + lowSize - 1];
                    e1 = lowPointer[p2] + lowPointer[p2 + lowSize];
                    *highPointer++ = modulus0 * e0 - e1;
                    *highPointer++ = modulus0 * f0 - f1;
                    p2 -= 2;
                    p3 += 2;
                }

                lowPointer += highSize;
                modulusPointer += 2;
                p2 = lowSize - 1;
                p3 = 1;
            }

            levelSize /= 2;
            modulusPointer = ChebyshevSupermoduli::getSupermoduli(levelSize);
            highSize *= 2;
            lowSize *= 2;
            p2 = lowSize - 1;
            p3 = 1;

            if ( (loopCounter % 2) == 0 ) {
                lowPointer = lowPolynomial;
                highPointer = highPolynomial;
            }
            else {
                lowPointer = highPolynomial;
                highPointer = lowPolynomial;
            }
            loopCounter++;
        }
    }

    // Find where the top level polynomials are
    if ( !(loopCounter % 2) ) {
        top = highPolynomial;
    }
    else {
        top = lowPolynomial;
    }

    if ( k < n ) {
        partitionAdd(top, coefficients, n, k);
    }
    else {
        memcpy(coefficients, top, sizeof(double) * n);
    }

    // Normalize
    twoOverN = 2.0 / ((double)n);
    coefficients[0] /= ((double)n);
    for ( i = 1; i < k; i++ ) {
        coefficients[i] *= twoOverN;
    }
}

/**
Evaluates the Chebyshev series coefficients (numberOfCoefficients values,
lowest degree first) at the numberOfSamples Chebyshev nodes, into samples
(natural order). The coefficients are not modified and must not overlap
samples; workspace needs getWorkspaceSize() values.
*/
void
FastCosineTransform::inverse(const double *coefficients, double *samples,
                             double *workspace) const
{
    const int n = numberOfSamples;
    const int k = numberOfCoefficients;
    int j;
    int loopCounter;
    int levelSize;
    int divisorSize;
    double *dividend;
    double *remainder;
    const double *modulusPointer;
    double *dividendPointer;
    double *remainderPointer;
    double dividend0;
    double dividend1;
    double dividend2;
    double dividend3;
    double modulus;
    double twiceModulus;

    remainder = workspace;
    dividend = workspace + n;

    // Order the Chebyshev series from high to low degree
    reverse(coefficients, dividend, k);

    // levelSize is the number of supermoduli at the first level of
    // division, and divisorSize the size of each divisor
    levelSize = 2 * (n / k);
    divisorSize = k;
    modulusPointer = ChebyshevSupermoduli::getSupermoduli(levelSize);
    dividendPointer = dividend;
    remainderPointer = remainder;
    loopCounter = 0;

    for ( j = 0; j < levelSize; j += 2 ) {
        divideChebyshevSeries(dividendPointer, modulusPointer[j],
                              remainderPointer, divisorSize);
        remainderPointer += (divisorSize >> 1);
        divideChebyshevSeries(dividendPointer, modulusPointer[j + 1],
                              remainderPointer, divisorSize);
        remainderPointer += (divisorSize >> 1);
    }

    dividendPointer = remainder;
    remainderPointer = dividend;

    loopCounter++;
    divisorSize /= 2;
    levelSize *= 2;
    modulusPointer = ChebyshevSupermoduli::getSupermoduli(levelSize);

    while ( divisorSize > 4 ) {
        for ( j = 0; j < levelSize; j += 2 ) {
            divideChebyshevSeries(dividendPointer, modulusPointer[j],
                                  remainderPointer, divisorSize);
            remainderPointer += (divisorSize >> 1);
            divideChebyshevSeries(dividendPointer, modulusPointer[j + 1],
                                  remainderPointer, divisorSize);
            remainderPointer += (divisorSize >> 1);
            dividendPointer += divisorSize;
        }

        if ( (loopCounter % 2) == 0 ) {
            dividendPointer = remainder;
            remainderPointer = dividend;
        }
        else {
            dividendPointer = dividend;
            remainderPointer = remainder;
        }

        loopCounter++;
        divisorSize /= 2;
        levelSize *= 2;
        modulusPointer = ChebyshevSupermoduli::getSupermoduli(levelSize);
    }

    // In what follows, modulusPointer[i + 1] = -modulusPointer[i] for even i

    if ( divisorSize == 4 ) {
        for ( j = 0; j < levelSize; j += 2 ) {
            dividend0 = dividendPointer[0];
            dividend1 = dividendPointer[1];
            dividend2 = dividendPointer[2];
            dividend3 = dividendPointer[3];
            modulus = modulusPointer[j];
            twiceModulus = 2.0 * modulusPointer[j];
            remainderPointer[0] =
                dividend2 - dividend0 - (twiceModulus * dividend0);
            remainderPointer[1] = (dividend3 - (modulus * dividend1));
            remainderPointer[2] =
                dividend2 - dividend0 + (twiceModulus * dividend0);
            remainderPointer[3] = (dividend3 + (modulus * dividend1));

            remainderPointer += 4;
            dividendPointer += 4;
        }

        if ( (loopCounter % 2) == 0 ) {
            dividendPointer = remainder;
            remainderPointer = dividend;
        }
        else {
            dividendPointer = dividend;
            remainderPointer = remainder;
        }
        loopCounter++;
        divisorSize /= 2;
        levelSize *= 2;
        modulusPointer = ChebyshevSupermoduli::getSupermoduli(levelSize);
    }

    if ( divisorSize == 2 ) {
        for ( j = 0; j < levelSize; j += 2 ) {
            dividend0 = dividendPointer[0];
            dividend1 = dividendPointer[1];

            remainderPointer[0] = dividend1 - (modulusPointer[j] * dividend0);
            remainderPointer[1] = dividend1 + (modulusPointer[j] * dividend0);

            remainderPointer += 2;
            dividendPointer += divisorSize;
        }

        if ( (loopCounter % 2) == 0 ) {
            dividendPointer = remainder;
            remainderPointer = dividend;
        }
        else {
            dividendPointer = dividend;
            remainderPointer = remainder;
        }
    }

    // dividendPointer now points to the result, in OUR permuted order
    OurPermutation::permute(dividendPointer, samples, n);
}
