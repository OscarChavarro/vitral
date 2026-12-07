#ifndef __SPHERICAL_HARMONIC_COEFFICIENT_LAYOUT__
#define __SPHERICAL_HARMONIC_COEFFICIENT_LAYOUT__

/**
Position of each spherical harmonic coefficient f(m, l) (order m, degree l,
|m| <= l < bandwidth) in the bandwidth * bandwidth array the transforms use
(seanindex() in SpharmonicKit 2.7 primitive_FST.c):

    f(0, 0)  f(0, 1)  f(0, 2)  ...  f(0, bw - 1)
             f(1, 1)  f(1, 2)  ...  f(1, bw - 1)
             ...
                                    f(bw - 1, bw - 1)
                                    f(-(bw - 1), bw - 1)
             ...
             f(-2, 2) ...           f(-2, bw - 1)
    f(-1, 1) f(-1, 2) ...           f(-1, bw - 1)

For a real function f(l, -m) = (-1)^m * conjugate(f(l, m)).
*/
class SphericalHarmonicCoefficientLayout {
  private:
    int bandwidth;

  public:
    explicit SphericalHarmonicCoefficientLayout(int bandwidth);

    int getBandwidth() const;
    int getNumberOfCoefficients() const;
    int getIndex(int m, int l) const;
};

#endif
