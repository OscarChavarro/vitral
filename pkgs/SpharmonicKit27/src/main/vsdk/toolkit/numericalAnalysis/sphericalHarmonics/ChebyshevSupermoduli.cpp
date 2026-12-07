#include <stddef.h>
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/ChebyshevSupermoduli.h"

/**
Returns the levelSize supermoduli of a level, or NULL when levelSize is not
a power of two between 2 and MAXIMUM_LEVEL_SIZE.
*/
const double *
ChebyshevSupermoduli::getSupermoduli(int levelSize)
{
    switch ( levelSize ) {
      case 2: return SUPERMODULI_2;
      case 4: return SUPERMODULI_4;
      case 8: return SUPERMODULI_8;
      case 16: return SUPERMODULI_16;
      case 32: return SUPERMODULI_32;
      case 64: return SUPERMODULI_64;
      case 128: return SUPERMODULI_128;
      case 256: return SUPERMODULI_256;
      case 512: return SUPERMODULI_512;
      case 1024: return SUPERMODULI_1024;
      case 2048: return SUPERMODULI_2048;
      case 4096: return SUPERMODULI_4096;
      default: return NULL;
    }
}

const int ChebyshevSupermoduli::MAXIMUM_LEVEL_SIZE;
