#ifndef __GRID_FOURIER_TRANSFORM__
#define __GRID_FOURIER_TRANSFORM__

#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/FastFourierTransform.h"

/**
Fourier transforms of each row of a size x size grid of complex samples,
as the spherical transforms need them along the longitudes (SpharmonicKit
2.7 fft_grids.c). This is NOT a 2D Fourier transform.

- forward() interpolates every row and transposes the result, so each row
  of the output holds one Fourier order of all the latitudes, as the
  Legendre transforms read them.
- inverse() evaluates every row (no transposition).

Immutable and without shared state: one instance can be used from many
threads at the same time, as long as each passes its own workspace.
*/
class GridFourierTransform {
  private:
    int size;
    FastFourierTransform fourierTransform;

  public:
    explicit GridFourierTransform(int size);

    int getSize() const;
    bool isValid() const;
    int getWorkspaceSize() const;

    void forward(const double *realGrid, const double *imaginaryGrid,
                 double *realMatrix, double *imaginaryMatrix,
                 double *workspace) const;
    void inverse(const double *realGrid, const double *imaginaryGrid,
                 double *realMatrix, double *imaginaryMatrix,
                 double *workspace) const;

    static void transpose(double *array, int size);
};

#endif
