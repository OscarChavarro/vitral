#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/LegendreCosineTables.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/SemiNaiveLegendreTransform.h"

/**
The transform is valid (see isValid()) for the bandwidths that
LegendreCosineTables supports.
*/
SemiNaiveLegendreTransform::SemiNaiveLegendreTransform(int bandwidth) :
    bandwidth(bandwidth),
    weights(bandwidth),
    cosineTransform(2 * bandwidth, bandwidth)
{
}

int
SemiNaiveLegendreTransform::getBandwidth() const
{
    return bandwidth;
}

bool
SemiNaiveLegendreTransform::isValid() const
{
    return LegendreCosineTables::isSupportedBandwidth(bandwidth) &&
        weights.isValid() && cosineTransform.isValid();
}

/**
Number of doubles forward() needs as workspace: 9 * bandwidth.
*/
int
SemiNaiveLegendreTransform::getForwardWorkspaceSize() const
{
    return 9 * bandwidth;
}

/**
Number of doubles inverse() needs as workspace: 5 * bandwidth.
*/
int
SemiNaiveLegendreTransform::getInverseWorkspaceSize() const
{
    return 5 * bandwidth;
}

/**
Computes the bandwidth - m Legendre coefficients of order m (the one of
P(m, m) first) of 2 * bandwidth samples taken at the Chebyshev nodes.
forwardTable is LegendreCosineTables::getForwardTable(m); workspace needs
getForwardWorkspaceSize() values. The samples are not modified.
*/
void
SemiNaiveLegendreTransform::forward(const double *samples, int m,
                                    const double *forwardTable,
                                    double *coefficients,
                                    double *workspace) const
{
    int i;
    int j;
    int n;
    const double *orderWeights;
    double *weightedData;
    double *cosineData;
    double *scratchpad;
    double *cosineEven;
    double *cosineOdd;
    double evenResult0;
    double evenResult1;
    double evenResult2;
    double evenResult3;
    double oddResult0;
    double oddResult1;
    const double *evenTablePointer;
    const double *oddTablePointer;
    int counter;
    double bandwidthAsDouble;

    n = 2 * bandwidth;
    bandwidthAsDouble = (double)bandwidth;

    weightedData = workspace;
    cosineData = workspace + (2 * bandwidth);
    scratchpad = cosineData + (2 * bandwidth);
    cosineEven = scratchpad + (4 * bandwidth);
    cosineOdd = cosineEven + (bandwidth / 2);

    // Apply the quadrature weights (the odd order ones already include
    // the sin factor) and take the cosine transform
    orderWeights = weights.getWeightsForOrder(m);
    for ( i = 0; i < n; ++i ) {
        weightedData[i] = samples[i] * orderWeights[i];
    }

    cosineTransform.forward(weightedData, cosineData, scratchpad);

    // Normalize the data for this problem
    if ( m == 0 ) {
        for ( i = 0; i < bandwidth; i++ ) {
            cosineData[i] *= (bandwidthAsDouble * 0.5);
        }
    }
    else {
        for ( i = 0; i < bandwidth; i++ ) {
            cosineData[i] *= bandwidthAsDouble;
        }
    }

    cosineData[0] *= 2.0;

    // Separate even and odd indexed values
    counter = 0;
    for ( i = 0; i < bandwidth; i += 2 ) {
        cosineEven[counter] = cosineData[i];
        cosineOdd[counter] = cosineData[i + 1];
        counter++;
    }

    // Projections: the table has all its zeroes stripped out. The loop
    // computes two coefficients at a time
    for ( i = 0; i < (bandwidth - m) - ((bandwidth - m) % 2); i += 2 ) {
        evenTablePointer = forwardTable +
            LegendreCosineTables::getDegreeOffset(m, m + i);
        oddTablePointer = forwardTable +
            LegendreCosineTables::getDegreeOffset(m, m + i + 1);

        evenResult0 = 0.0;
        evenResult1 = 0.0;
        oddResult0 = 0.0;
        oddResult1 = 0.0;

        for ( j = 0; j < (((m + i) / 2) + 1) % 2; ++j ) {
            evenResult0 += cosineEven[j] * evenTablePointer[j];
            oddResult0 += cosineOdd[j] * oddTablePointer[j];
        }
        for ( ; j < ((m + i) / 2) + 1; j += 2 ) {
            evenResult0 += cosineEven[j] * evenTablePointer[j];
            evenResult1 += cosineEven[j + 1] * evenTablePointer[j + 1];
            oddResult0 += cosineOdd[j] * oddTablePointer[j];
            oddResult1 += cosineOdd[j + 1] * oddTablePointer[j + 1];
        }

        coefficients[i] = evenResult0 + evenResult1;
        coefficients[i + 1] = oddResult0 + oddResult1;
    }

    // With an odd number of coefficients in this order, the last one
    if ( ((bandwidth - m) % 2) == 1 ) {
        evenTablePointer = forwardTable +
            LegendreCosineTables::getDegreeOffset(m, bandwidth - 1);

        evenResult0 = 0.0;
        evenResult1 = 0.0;
        evenResult2 = 0.0;
        evenResult3 = 0.0;

        for ( j = 0; j < (((bandwidth - 1) / 2) + 1) % 4; ++j ) {
            evenResult0 += cosineEven[j] * evenTablePointer[j];
        }

        for ( ; j < ((bandwidth - 1) / 2) + 1; j += 4 ) {
            evenResult0 += cosineEven[j] * evenTablePointer[j];
            evenResult1 += cosineEven[j + 1] * evenTablePointer[j + 1];
            evenResult2 += cosineEven[j + 2] * evenTablePointer[j + 2];
            evenResult3 += cosineEven[j + 3] * evenTablePointer[j + 3];
        }
        coefficients[bandwidth - m - 1] =
            evenResult0 + evenResult1 + evenResult2 + evenResult3;
    }
}

/**
Evaluates the Legendre series of order m (bandwidth - m coefficients, the
one of P(m, m) first) at the 2 * bandwidth Chebyshev nodes, into samples.
inverseTable is LegendreCosineTables::getInverseTable(m), sinValues the
sines of the 2 * bandwidth node angles (used for odd m, whose functions
have the sin factor taken out); workspace needs getInverseWorkspaceSize()
values. The coefficients are not modified.
*/
void
SemiNaiveLegendreTransform::inverse(const double *coefficients, int m,
                                    const double *inverseTable,
                                    const double *sinValues,
                                    double *samples, double *workspace) const
{
    double *cosineSeries;
    const double *tablePointer;
    double *scratchpad;
    const double *seriesPointer;
    int i;
    int j;
    int n;
    int rowSize;
    double cosine0;
    double cosine1;
    double cosine2;
    double cosine3;

    cosineSeries = workspace;
    scratchpad = cosineSeries + bandwidth;

    tablePointer = inverseTable;

    // Compute each value of the cosine series; the table has all its
    // zeroes stripped out
    for ( i = 0; i <= m; i++ ) {
        rowSize = LegendreCosineTables::getTransposedRowSize(i, m, bandwidth);

        seriesPointer = coefficients + (i % 2);

        cosine0 = 0.0;
        cosine1 = 0.0;
        cosine2 = 0.0;
        cosine3 = 0.0;

        for ( j = 0; j < rowSize % 4; ++j ) {
            cosine0 += seriesPointer[2 * j] * tablePointer[j];
        }

        for ( ; j < rowSize; j += 4 ) {
            cosine0 += seriesPointer[2 * j] * tablePointer[j];
            cosine1 += seriesPointer[2 * (j + 1)] * tablePointer[j + 1];
            cosine2 += seriesPointer[2 * (j + 2)] * tablePointer[j + 2];
            cosine3 += seriesPointer[2 * (j + 3)] * tablePointer[j + 3];
        }

        cosineSeries[i] = cosine0 + cosine1 + cosine2 + cosine3;

        tablePointer += rowSize;
    }

    for ( i = m + 1; i < bandwidth - 1; i++ ) {
        rowSize = LegendreCosineTables::getTransposedRowSize(i, m, bandwidth);

        seriesPointer = coefficients + (i - m) + (m % 2);

        cosine0 = 0.0;
        cosine1 = 0.0;
        cosine2 = 0.0;
        cosine3 = 0.0;

        for ( j = 0; j < rowSize % 4; ++j ) {
            cosine0 += seriesPointer[2 * j] * tablePointer[j];
        }

        for ( ; j < rowSize; j += 4 ) {
            cosine0 += seriesPointer[2 * j] * tablePointer[j];
            cosine1 += seriesPointer[2 * (j + 1)] * tablePointer[j + 1];
            cosine2 += seriesPointer[2 * (j + 2)] * tablePointer[j + 2];
            cosine3 += seriesPointer[2 * (j + 3)] * tablePointer[j + 3];
        }
        cosineSeries[i] = cosine0 + cosine1 + cosine2 + cosine3;

        tablePointer += rowSize;
    }

    if ( (m % 2) == 1 ) {
        // For odd m the last row is all zeroes
        cosineSeries[bandwidth - 1] = 0.0;
    }
    else {
        rowSize = LegendreCosineTables::getTransposedRowSize(bandwidth - 1, m,
                                                             bandwidth);

        seriesPointer = coefficients + (bandwidth - 1 - m) + (m % 2);

        cosine0 = 0.0;
        cosine1 = 0.0;
        cosine2 = 0.0;
        cosine3 = 0.0;

        for ( j = 0; j < rowSize % 4; ++j ) {
            cosine0 += seriesPointer[2 * j] * tablePointer[j];
        }

        for ( ; j < rowSize; j += 4 ) {
            cosine0 += seriesPointer[2 * j] * tablePointer[j];
            cosine1 += seriesPointer[2 * (j + 1)] * tablePointer[j + 1];
            cosine2 += seriesPointer[2 * (j + 2)] * tablePointer[j + 2];
            cosine3 += seriesPointer[2 * (j + 3)] * tablePointer[j + 3];
        }

        cosineSeries[bandwidth - 1] = cosine0 + cosine1 + cosine2 + cosine3;
    }

    // Evaluate the cosine series at the 2 * bandwidth Chebyshev nodes
    cosineTransform.inverse(cosineSeries, samples, scratchpad);

    // For odd m, multiply by sin(x) at the nodes
    if ( (m % 2) == 1 ) {
        n = 2 * bandwidth;

        for ( j = 0; j < n; j++ ) {
            samples[j] *= sinValues[j];
        }
    }
}
