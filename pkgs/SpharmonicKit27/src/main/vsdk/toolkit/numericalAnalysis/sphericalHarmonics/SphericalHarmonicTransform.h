#ifndef __SPHERICAL_HARMONIC_TRANSFORM__
#define __SPHERICAL_HARMONIC_TRANSFORM__

#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/GridFourierTransform.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/SemiNaiveLegendreTransform.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/SphericalHarmonicCoefficientLayout.h"

class LegendreCosineTables;

/**
Seminaive spherical harmonic transforms of SpharmonicKit 2.7
(FST_semi_disk.c) for the bandwidth of the given LegendreCosineTables.

A function on the sphere is sampled on a size x size grid, size = 2 *
bandwidth, stored row after row: sample [i * size + j] is taken at
colatitude theta_i = (2i + 1) * pi / (4 * bandwidth) and longitude
phi_j = 2 * pi * j / size. Its bandwidth * bandwidth spherical harmonic
coefficients are stored as SphericalHarmonicCoefficientLayout describes.
Real and imaginary parts always travel in separate arrays.

- forward() samples -> coefficients (the original FST_semi_disk()).
- inverse() coefficients -> samples (InvFST_semi_disk()).
- zonalForward() samples -> the bandwidth coefficients of order 0
  (FZT_semi_disk()).
- multiplyByZonalFilter() multiplies coefficients by those of a zonal
  filter (TransMult()), the dual of a convolution.
- convolve() convolves a function with a zonal filter
  (Conv2Sphere_semi_disk()).

The transforms take their workspace from the heap on each call and touch no
shared state, so one instance can be used from many threads at the same
time. The tables must outlive the instance. Input arrays are never modified
and must not overlap output arrays. The methods returning bool return false,
leaving the outputs undefined, when the instance is invalid or memory runs
out.
*/
class SphericalHarmonicTransform {
  private:
    const LegendreCosineTables &tables;
    int bandwidth;
    SphericalHarmonicCoefficientLayout layout;
    SemiNaiveLegendreTransform legendreTransform;
    GridFourierTransform gridTransform;

    int getScratchpadSize() const;
    void scaleCoefficients(double *realCoefficients,
                           double *imaginaryCoefficients,
                           double zeroOrderFactor, double factor) const;

  public:
    explicit SphericalHarmonicTransform(const LegendreCosineTables &tables);

    const LegendreCosineTables &getTables() const;
    const SphericalHarmonicCoefficientLayout &getLayout() const;
    int getBandwidth() const;
    int getGridSize() const;
    int getNumberOfSamples() const;
    int getNumberOfCoefficients() const;
    bool isValid() const;

    bool forward(const double *realSamples, const double *imaginarySamples,
                 double *realCoefficients, double *imaginaryCoefficients,
                 bool realData) const;
    bool inverse(const double *realCoefficients,
                 const double *imaginaryCoefficients, double *realSamples,
                 double *imaginarySamples, bool realData) const;
    bool zonalForward(const double *realSamples,
                      const double *imaginarySamples,
                      double *realCoefficients,
                      double *imaginaryCoefficients, bool realData) const;
    void multiplyByZonalFilter(const double *realDataCoefficients,
                               const double *imaginaryDataCoefficients,
                               const double *realFilterCoefficients,
                               const double *imaginaryFilterCoefficients,
                               double *realResult,
                               double *imaginaryResult) const;
    bool convolve(const double *realData, const double *imaginaryData,
                  const double *realFilter, const double *imaginaryFilter,
                  double *realResult, double *imaginaryResult) const;
};

#endif
