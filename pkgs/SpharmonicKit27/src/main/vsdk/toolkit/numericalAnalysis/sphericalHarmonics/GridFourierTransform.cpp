#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/GridFourierTransform.h"

/**
The transform is valid (see isValid()) for the sizes FastFourierTransform
supports.
*/
GridFourierTransform::GridFourierTransform(int size) :
    size(size),
    fourierTransform(size)
{
}

int
GridFourierTransform::getSize() const
{
    return size;
}

bool
GridFourierTransform::isValid() const
{
    return fourierTransform.isValid();
}

/**
Number of doubles forward() and inverse() need as workspace: 4 * size.
*/
int
GridFourierTransform::getWorkspaceSize() const
{
    return fourierTransform.getInterpolateWorkspaceSize();
}

/**
Interpolates each row of the size x size grid (realGrid, imaginaryGrid),
storing the Fourier coefficients transposed in realMatrix and
imaginaryMatrix (size x size each): row m of the output holds the
coefficient of order m of every input row. The grids are not modified and
must not overlap the matrices; workspace needs getWorkspaceSize() values.
*/
void
GridFourierTransform::forward(const double *realGrid,
                              const double *imaginaryGrid,
                              double *realMatrix, double *imaginaryMatrix,
                              double *workspace) const
{
    int i;

    for ( i = 0; i < size; i++ ) {
        fourierTransform.interpolate(realGrid + (i * size),
                                     imaginaryGrid + (i * size),
                                     realMatrix + (i * size),
                                     imaginaryMatrix + (i * size),
                                     workspace);
    }

    transpose(realMatrix, size);
    transpose(imaginaryMatrix, size);
}

/**
Evaluates each row of Fourier coefficients of the size x size grid
(realGrid, imaginaryGrid) into realMatrix and imaginaryMatrix (size x size
each, not transposed). The grids are not modified and must not overlap the
matrices; workspace needs getWorkspaceSize() values.
*/
void
GridFourierTransform::inverse(const double *realGrid,
                              const double *imaginaryGrid,
                              double *realMatrix, double *imaginaryMatrix,
                              double *workspace) const
{
    int i;

    for ( i = 0; i < size; i++ ) {
        fourierTransform.evaluate(realGrid + (i * size),
                                  imaginaryGrid + (i * size),
                                  realMatrix + (i * size),
                                  imaginaryMatrix + (i * size),
                                  workspace);
    }
}

/**
Transposes in place the size x size array (size even), two rows and two
columns at a time.
*/
void
GridFourierTransform::transpose(double *array, int size)
{
    int i;
    int j;
    double t1;
    double t2;
    double t3;
    double t4;

    for ( i = 0; i < size; i += 2 ) {
        t1 = array[(i * size) + i + 1];
        array[(i * size) + i + 1] = array[((i + 1) * size) + i];
        array[((i + 1) * size) + i] = t1;
        for ( j = (i + 2); j < size; j += 2 ) {
            t1 = array[(i * size) + j];
            t2 = array[(i * size) + j + 1];
            t3 = array[((i + 1) * size) + j];
            t4 = array[((i + 1) * size) + j + 1];
            array[(i * size) + j] = array[(j * size) + i];
            array[(i * size) + j + 1] = array[((j + 1) * size) + i];
            array[((i + 1) * size) + j] = array[(j * size) + i + 1];
            array[((i + 1) * size) + j + 1] = array[((j + 1) * size) + i + 1];
            array[(j * size) + i] = t1;
            array[((j + 1) * size) + i] = t2;
            array[(j * size) + i + 1] = t3;
            array[((j + 1) * size) + i + 1] = t4;
        }
    }
}
