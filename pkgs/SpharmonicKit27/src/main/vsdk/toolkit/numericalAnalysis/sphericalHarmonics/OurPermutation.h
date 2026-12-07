#ifndef __OUR_PERMUTATION__
#define __OUR_PERMUTATION__

/**
The "OUR" permutations of SpharmonicKit 2.7 (OURperms.c, see Sean Moore's
Ph.D. thesis): self inverting permutations of n elements used by the fast
cosine transforms. Sizes 4, 8, 16, ..., 4096 exist.

The tables are constant, so they are safe to share among threads.
*/
class OurPermutation {
  private:
    static const int PERMUTATION_4[4];
    static const int PERMUTATION_8[8];
    static const int PERMUTATION_16[16];
    static const int PERMUTATION_32[32];
    static const int PERMUTATION_64[64];
    static const int PERMUTATION_128[128];
    static const int PERMUTATION_256[256];
    static const int PERMUTATION_512[512];
    static const int PERMUTATION_1024[1024];
    static const int PERMUTATION_2048[2048];
    static const int PERMUTATION_4096[4096];

  public:
    static const int MINIMUM_SIZE = 4;
    static const int MAXIMUM_SIZE = 4096;

    static const int *getPermutation(int size);
    static bool permute(const double *data, double *result, int size);
};

#endif
