#ifndef __ROOTS_OF_UNITY__
#define __ROOTS_OF_UNITY__

/**
The 4096th roots of unity in bit reversed order, as interleaved (real,
imaginary) pairs (SpharmonicKit 2.7 permroots.c). By subrecursion the first
n pairs are the nth roots of unity in bit reversed order, for any power of
two n up to MAXIMUM_ORDER, which is what the fast Fourier transforms use.

The table is constant, so it is safe to share among threads.
*/
class RootsOfUnity {
  private:
    static const double BIT_REVERSED_ROOTS_4096[8192];

  public:
    static const int MAXIMUM_ORDER = 4096;

    static const double *getBitReversedRoots();
};

/**
Returns the MAXIMUM_ORDER roots as 2 * MAXIMUM_ORDER interleaved values.
*/
inline const double *
RootsOfUnity::getBitReversedRoots()
{
    return BIT_REVERSED_ROOTS_4096;
}

#endif
