#ifndef __CHEBYSHEV_SUPERMODULI__
#define __CHEBYSHEV_SUPERMODULI__

/**
Zero degree coefficients of the Chebyshev "supermoduli" used by the fast
cosine transforms of SpharmonicKit 2.7 (OURmods.c, see Sean Moore's Ph.D.
thesis). The array for a level of n moduli holds n values, ordered so that
value[i + 1] = -value[i] (up to rounding of the last digit) for every
even i. Levels 2, 4, 8, ..., 4096 exist.

The tables are constant, so they are safe to share among threads.
*/
class ChebyshevSupermoduli {
  private:
    static const double SUPERMODULI_2[2];
    static const double SUPERMODULI_4[4];
    static const double SUPERMODULI_8[8];
    static const double SUPERMODULI_16[16];
    static const double SUPERMODULI_32[32];
    static const double SUPERMODULI_64[64];
    static const double SUPERMODULI_128[128];
    static const double SUPERMODULI_256[256];
    static const double SUPERMODULI_512[512];
    static const double SUPERMODULI_1024[1024];
    static const double SUPERMODULI_2048[2048];
    static const double SUPERMODULI_4096[4096];

  public:
    static const int MAXIMUM_LEVEL_SIZE = 4096;

    static const double *getSupermoduli(int levelSize);
};

#endif
