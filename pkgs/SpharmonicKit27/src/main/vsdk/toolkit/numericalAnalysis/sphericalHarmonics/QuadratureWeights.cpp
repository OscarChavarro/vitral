#include <stddef.h>
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/QuadratureWeights.h"

/**
Selects the weights of the given bandwidth; the instance is invalid when
the bandwidth has no weights (see isValid()).
*/
QuadratureWeights::QuadratureWeights(int bandwidth) :
    bandwidth(bandwidth),
    evenOrderWeights(findEvenOrderWeights(bandwidth)),
    oddOrderWeights(findOddOrderWeights(bandwidth))
{
}

const double *
QuadratureWeights::findEvenOrderWeights(int bandwidth)
{
    switch ( bandwidth ) {
      case 4: return EVEN_ORDER_WEIGHTS_4;
      case 8: return EVEN_ORDER_WEIGHTS_8;
      case 16: return EVEN_ORDER_WEIGHTS_16;
      case 32: return EVEN_ORDER_WEIGHTS_32;
      case 64: return EVEN_ORDER_WEIGHTS_64;
      case 128: return EVEN_ORDER_WEIGHTS_128;
      case 256: return EVEN_ORDER_WEIGHTS_256;
      case 512: return EVEN_ORDER_WEIGHTS_512;
      case 1024: return EVEN_ORDER_WEIGHTS_1024;
      default: return NULL;
    }
}

const double *
QuadratureWeights::findOddOrderWeights(int bandwidth)
{
    switch ( bandwidth ) {
      case 4: return ODD_ORDER_WEIGHTS_4;
      case 8: return ODD_ORDER_WEIGHTS_8;
      case 16: return ODD_ORDER_WEIGHTS_16;
      case 32: return ODD_ORDER_WEIGHTS_32;
      case 64: return ODD_ORDER_WEIGHTS_64;
      case 128: return ODD_ORDER_WEIGHTS_128;
      case 256: return ODD_ORDER_WEIGHTS_256;
      case 512: return ODD_ORDER_WEIGHTS_512;
      case 1024: return ODD_ORDER_WEIGHTS_1024;
      default: return NULL;
    }
}

int
QuadratureWeights::getBandwidth() const
{
    return bandwidth;
}

/**
True when the bandwidth is one of 4, 8, 16, ..., 1024.
*/
bool
QuadratureWeights::isValid() const
{
    return evenOrderWeights != NULL && oddOrderWeights != NULL;
}

/**
Number of values in each weights array: one per sample, 2 * bandwidth.
*/
int
QuadratureWeights::getNumberOfWeights() const
{
    return 2 * bandwidth;
}

const double *
QuadratureWeights::getEvenOrderWeights() const
{
    return evenOrderWeights;
}

const double *
QuadratureWeights::getOddOrderWeights() const
{
    return oddOrderWeights;
}

/**
Weights to use for a transform of order m: the odd order weights (which
include the sin(theta) factor) when m is odd, the plain ones otherwise.
*/
const double *
QuadratureWeights::getWeightsForOrder(int m) const
{
    if ( (m % 2) == 0 ) {
        return evenOrderWeights;
    }
    return oddOrderWeights;
}
