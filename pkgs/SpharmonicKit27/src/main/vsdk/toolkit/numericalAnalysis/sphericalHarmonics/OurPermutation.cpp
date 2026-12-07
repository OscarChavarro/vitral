#include <stddef.h>
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/OurPermutation.h"

/**
Returns the permutation of the given size, or NULL when size is not a power
of two between MINIMUM_SIZE and MAXIMUM_SIZE.
*/
const int *
OurPermutation::getPermutation(int size)
{
    switch ( size ) {
      case 4: return PERMUTATION_4;
      case 8: return PERMUTATION_8;
      case 16: return PERMUTATION_16;
      case 32: return PERMUTATION_32;
      case 64: return PERMUTATION_64;
      case 128: return PERMUTATION_128;
      case 256: return PERMUTATION_256;
      case 512: return PERMUTATION_512;
      case 1024: return PERMUTATION_1024;
      case 2048: return PERMUTATION_2048;
      case 4096: return PERMUTATION_4096;
      default: return NULL;
    }
}

/**
Stores result[i] = data[permutation[i]] for the permutation of the given
size (data and result must not overlap). Returns false, leaving result
untouched, when there is no permutation of that size.
*/
bool
OurPermutation::permute(const double *data, double *result, int size)
{
    const int *permutation = getPermutation(size);
    int i;

    if ( permutation == NULL ) {
        return false;
    }
    for ( i = 0; i < size; i++ ) {
        result[i] = data[permutation[i]];
    }
    return true;
}

const int OurPermutation::MINIMUM_SIZE;
const int OurPermutation::MAXIMUM_SIZE;
