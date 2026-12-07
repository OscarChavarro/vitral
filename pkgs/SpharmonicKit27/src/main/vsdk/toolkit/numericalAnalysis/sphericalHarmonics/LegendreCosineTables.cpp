#include <math.h>
#include <new>
#include <stddef.h>
#include <string.h>
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/AssociatedLegendreFunctions.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/FastCosineTransform.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/LegendreCosineTables.h"

const int LegendreCosineTables::MINIMUM_BANDWIDTH;
const int LegendreCosineTables::MAXIMUM_BANDWIDTH;

/**
Generates the tables of the given bandwidth from the L2 normed Legendre
recurrence. The instance is invalid (see isValid()) when the bandwidth is
not supported or memory runs out.
*/
LegendreCosineTables::LegendreCosineTables(int bandwidth) :
    bandwidth(bandwidth),
    forwardTables(NULL),
    inverseTables(NULL)
{
    double *workspace;
    int m;

    if ( !isSupportedBandwidth(bandwidth) ) {
        return;
    }

    const int totalSize = getTotalSize(bandwidth);
    const FastCosineTransform transform(bandwidth, bandwidth);

    forwardTables = new (std::nothrow) double[totalSize];
    inverseTables = new (std::nothrow) double[totalSize];
    workspace = new (std::nothrow) double[16 * bandwidth];
    if ( forwardTables == NULL || inverseTables == NULL ||
         workspace == NULL ) {
        delete[] workspace;
        release();
        return;
    }

    for ( m = 0; m < bandwidth; m++ ) {
        const int start = getTableStart(m, bandwidth);
        generateForwardTable(bandwidth, m, transform, forwardTables + start,
                             workspace);
        transposeTable(bandwidth, m, forwardTables + start,
                       inverseTables + start);
    }
    delete[] workspace;
}

/**
Copies the tables of the given bandwidth from forwardTables and
inverseTables, each holding getTotalSize(bandwidth) values: the tables of
orders 0, 1, ..., bandwidth - 1 one after the other. The instance is invalid
(see isValid()) when the bandwidth is not supported, an array is NULL or
memory runs out.
*/
LegendreCosineTables::LegendreCosineTables(int bandwidth,
                                           const double *forwardTables,
                                           const double *inverseTables) :
    bandwidth(bandwidth),
    forwardTables(NULL),
    inverseTables(NULL)
{
    if ( !isSupportedBandwidth(bandwidth) || forwardTables == NULL ||
         inverseTables == NULL ) {
        return;
    }

    const int totalSize = getTotalSize(bandwidth);

    this->forwardTables = new (std::nothrow) double[totalSize];
    this->inverseTables = new (std::nothrow) double[totalSize];
    if ( this->forwardTables == NULL || this->inverseTables == NULL ) {
        release();
        return;
    }
    memcpy(this->forwardTables, forwardTables, sizeof(double) * totalSize);
    memcpy(this->inverseTables, inverseTables, sizeof(double) * totalSize);
}

LegendreCosineTables::~LegendreCosineTables()
{
    release();
}

void
LegendreCosineTables::release()
{
    delete[] forwardTables;
    delete[] inverseTables;
    forwardTables = NULL;
    inverseTables = NULL;
}

bool
LegendreCosineTables::isPowerOfTwo(int value)
{
    return value > 0 && (value & (value - 1)) == 0;
}

/**
Stores in table the cosine series of P(m, m), ..., P(m, bandwidth - 1)
(Gml functions for odd m), without their zero coefficients (the original
CosPmlTableGen()). The functions are sampled at bandwidth Chebyshev nodes;
workspace needs 16 * bandwidth values.
*/
void
LegendreCosineTables::generateForwardTable(
    int bandwidth, int m, const FastCosineTransform &transform,
    double *table, double *workspace)
{
    double *previousPrevious;
    double *previous;
    double *temporal1;
    double *temporal2;
    double *temporal3;
    double *temporal4;
    double *nodes;
    double *angles;
    double *tablePointer;
    double *cosineResult;
    double *cosineWorkspace;
    double scalar;
    int i;
    int j;
    int k;

    previousPrevious = workspace;
    previous = previousPrevious + bandwidth;
    temporal1 = previous + bandwidth;
    temporal2 = temporal1 + bandwidth;
    temporal3 = temporal2 + bandwidth;
    temporal4 = temporal3 + bandwidth;
    nodes = temporal4 + bandwidth;
    angles = nodes + bandwidth;
    cosineResult = angles + bandwidth;
    cosineWorkspace = cosineResult + bandwidth;

    tablePointer = table;

    AssociatedLegendreFunctions::computeChebyshevNodes(bandwidth, nodes);
    AssociatedLegendreFunctions::computeChebyshevNodeAngles(bandwidth, angles);

    // Initial values of the first two functions
    for ( i = 0; i < bandwidth; i++ ) {
        previousPrevious[i] = 0.0;
    }
    if ( m == 0 ) {
        for ( i = 0; i < bandwidth; i++ ) {
            previous[i] = 1.0;
        }
    }
    else {
        AssociatedLegendreFunctions::evaluatePmm(m, angles, bandwidth,
                                                 previous);
    }

    if ( (m % 2) == 1 ) {
        // Divide out sin(x)
        for ( i = 0; i < bandwidth; i++ ) {
            previous[i] /= sin(angles[i]);
        }
    }

    // k is the highest degree coefficient
    if ( (m % 2) == 0 ) {
        k = m;
    }
    else {
        k = m - 1;
    }

    transform.forward(previous, cosineResult, cosineWorkspace);

    for ( i = 0; i <= k; i += 2 ) {
        tablePointer[i / 2] = cosineResult[i];
    }
    tablePointer += k / 2 + 1;

    // The remaining functions
    for ( i = 0; i < bandwidth - m - 1; i++ ) {
        scalar = AssociatedLegendreFunctions::getRecurrenceC(m, m + i);
        for ( j = 0; j < bandwidth; j++ ) {
            temporal1[j] = scalar * previousPrevious[j];
        }
        for ( j = 0; j < bandwidth; j++ ) {
            temporal2[j] = previous[j] * nodes[j];
        }
        scalar = AssociatedLegendreFunctions::getRecurrenceA(m, m + i);
        for ( j = 0; j < bandwidth; j++ ) {
            temporal3[j] = scalar * temporal2[j];
        }
        for ( j = 0; j < bandwidth; j++ ) {
            temporal4[j] = temporal3[j] + temporal1[j];
        }
        // temporal4 now holds P(m, m + i + 1)
        transform.forward(temporal4, cosineResult, cosineWorkspace);

        k++;

        // Store the decimated result
        if ( (i % 2) == 1 ) {
            for ( j = 0; j <= k; j += 2 ) {
                tablePointer[j / 2] = cosineResult[j];
            }
        }
        else {
            for ( j = 1; j <= k; j += 2 ) {
                tablePointer[j / 2] = cosineResult[j];
            }
        }
        tablePointer += k / 2 + 1;

        memcpy(previousPrevious, previous, sizeof(double) * bandwidth);
        memcpy(previous, temporal4, sizeof(double) * bandwidth);
    }
}

/**
Stores in result the forward table of order m transposed, as the inverse
transform needs it (the original Transpose_CosPmlTableGen()).
*/
void
LegendreCosineTables::transposeTable(int bandwidth, int m,
                                     const double *table, double *result)
{
    double *transposedPointer;
    const double *tablePointer;
    int i;
    int row;
    int rowSize;
    int stride;
    int offset;
    int tableOffset;

    transposedPointer = result;

    for ( row = 0; row < bandwidth; row++ ) {
        // For odd m the last row is all zeroes
        if ( row == (bandwidth - 1) && (m % 2) == 1 ) {
            return;
        }

        rowSize = getTransposedRowSize(row, m, bandwidth);

        // Where this row starts in the forward table
        if ( row <= m ) {
            if ( (row % 2) == 0 ) {
                tablePointer = table + (row / 2);
            }
            else {
                tablePointer = table + (m / 2) + 1 + (row / 2);
            }
        }
        else {
            // The highest degree coefficient of P(m, row) is the first
            // value of the row
            offset = 0;
            if ( (m % 2) == 0 ) {
                for ( i = m; i <= row; i++ ) {
                    offset += getRowSize(m, i);
                }
            }
            else {
                for ( i = m; i <= row + 1; i++ ) {
                    offset += getRowSize(m, i);
                }
            }
            offset--;

            tablePointer = table + offset;
        }

        // Distance between consecutive values of a column of the forward
        // table; it grows by 2 after each value
        if ( row <= m ) {
            stride = m + 2 - (m % 2) + (row % 2);
        }
        else {
            stride = row + 2;
        }

        tableOffset = 0;
        for ( i = 0; i < rowSize; i++ ) {
            transposedPointer[i] = tablePointer[tableOffset];
            tableOffset += stride;
            stride += 2;
        }

        transposedPointer += rowSize;
    }
}

int
LegendreCosineTables::getBandwidth() const
{
    return bandwidth;
}

bool
LegendreCosineTables::isValid() const
{
    return forwardTables != NULL && inverseTables != NULL;
}

/**
Number of values in all the forward (or inverse) tables together.
*/
int
LegendreCosineTables::getNumberOfValues() const
{
    if ( !isValid() ) {
        return 0;
    }
    return getTotalSize(bandwidth);
}

/**
Forward table of order m (0 <= m < bandwidth), with getTableSize(m,
bandwidth) values; NULL when the instance is invalid or m out of range.
*/
const double *
LegendreCosineTables::getForwardTable(int m) const
{
    if ( !isValid() || m < 0 || m >= bandwidth ) {
        return NULL;
    }
    return forwardTables + getTableStart(m, bandwidth);
}

/**
Inverse (transposed) table of order m (0 <= m < bandwidth), with
getTableSize(m, bandwidth) values; NULL when the instance is invalid or m out
of range.
*/
const double *
LegendreCosineTables::getInverseTable(int m) const
{
    if ( !isValid() || m < 0 || m >= bandwidth ) {
        return NULL;
    }
    return inverseTables + getTableStart(m, bandwidth);
}

/**
True for the powers of two between MINIMUM_BANDWIDTH and MAXIMUM_BANDWIDTH,
the bandwidths for which there are quadrature weights.
*/
bool
LegendreCosineTables::isSupportedBandwidth(int bandwidth)
{
    return isPowerOfTwo(bandwidth) && bandwidth >= MINIMUM_BANDWIDTH &&
        bandwidth <= MAXIMUM_BANDWIDTH;
}

/**
Number of values of the table of order m (the original TableSize()).
*/
int
LegendreCosineTables::getTableSize(int m, int bandwidth)
{
    return (((bandwidth / 2) * ((bandwidth / 2) + 1)) -
            ((m / 2) * ((m / 2) + 1)) - ((bandwidth / 2) * (m % 2)));
}

/**
Number of values of the tables of all the orders 0 .. bandwidth - 1.
*/
int
LegendreCosineTables::getTotalSize(int bandwidth)
{
    return getTableStart(bandwidth, bandwidth);
}

/**
Position of the table of order m when the tables of orders 0, 1, ... are
stored one after the other.
*/
int
LegendreCosineTables::getTableStart(int m, int bandwidth)
{
    int start = 0;
    int i;

    for ( i = 0; i < m; i++ ) {
        start += getTableSize(i, bandwidth);
    }
    return start;
}

/**
Position, inside the forward table of order m, of the cosine series of
P(m, l) (the original NewTableOffset()).
*/
int
LegendreCosineTables::getDegreeOffset(int m, int l)
{
    int offset;
    int tm;
    int tl;

    if ( (m % 2) == 1 ) {
        tl = l - 1;
        tm = m - 1;
    }
    else {
        tl = l;
        tm = m;
    }

    offset = ((tl / 2) * ((tl / 2) + 1)) - ((tm / 2) * ((tm / 2) + 1));
    if ( tl % 2 == 1 ) {
        offset += (tl / 2) + 1;
    }

    return offset;
}

/**
Number of values the forward table stores for P(m, l) (the original
RowSize()).
*/
int
LegendreCosineTables::getRowSize(int m, int l)
{
    if ( l < m ) {
        return 0;
    }
    if ( (m % 2) == 0 ) {
        return ((l / 2) + 1);
    }
    return (((l - 1) / 2) + 1);
}

/**
Number of values of the given row of the inverse table of order m (the
original Transpose_RowSize()).
*/
int
LegendreCosineTables::getTransposedRowSize(int row, int m, int bandwidth)
{
    if ( row >= bandwidth ) {
        return 0;
    }
    if ( (m % 2) == 0 ) {
        if ( row <= m ) {
            return (((bandwidth - m) / 2));
        }
        return (((bandwidth - row - 1) / 2) + 1);
    }
    if ( row == (bandwidth - 1) ) {
        return 0;
    }
    if ( row >= m ) {
        return (getTransposedRowSize(row + 1, m - 1, bandwidth));
    }
    return (getTransposedRowSize(row + 1, m - 1, bandwidth) - (row % 2));
}
