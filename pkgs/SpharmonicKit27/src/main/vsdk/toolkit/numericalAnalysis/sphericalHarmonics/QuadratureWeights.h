#ifndef __QUADRATURE_WEIGHTS__
#define __QUADRATURE_WEIGHTS__

/**
Quadrature weights used by the seminaive Legendre transform to integrate a
function sampled at the 2 * bandwidth Chebyshev nodes (SpharmonicKit 2.7
weights.c and oddweights.c). Even orders m use the plain weights; odd orders
use weights that already carry the sin(theta) factor which the odd order
associated Legendre functions (Gml functions) have factored out.

Only the bandwidths 4, 8, 16, ..., 1024 have weights. An instance just points
to constant tables, so it is cheap to copy and safe to share among threads.
*/
class QuadratureWeights {
  private:
    static const double EVEN_ORDER_WEIGHTS_4[8];
    static const double EVEN_ORDER_WEIGHTS_8[16];
    static const double EVEN_ORDER_WEIGHTS_16[32];
    static const double EVEN_ORDER_WEIGHTS_32[64];
    static const double EVEN_ORDER_WEIGHTS_64[128];
    static const double EVEN_ORDER_WEIGHTS_128[256];
    static const double EVEN_ORDER_WEIGHTS_256[512];
    static const double EVEN_ORDER_WEIGHTS_512[1024];
    static const double EVEN_ORDER_WEIGHTS_1024[2048];
    static const double ODD_ORDER_WEIGHTS_4[8];
    static const double ODD_ORDER_WEIGHTS_8[16];
    static const double ODD_ORDER_WEIGHTS_16[32];
    static const double ODD_ORDER_WEIGHTS_32[64];
    static const double ODD_ORDER_WEIGHTS_64[128];
    static const double ODD_ORDER_WEIGHTS_128[256];
    static const double ODD_ORDER_WEIGHTS_256[512];
    static const double ODD_ORDER_WEIGHTS_512[1024];
    static const double ODD_ORDER_WEIGHTS_1024[2048];

    int bandwidth;
    const double *evenOrderWeights;
    const double *oddOrderWeights;

    static const double *findEvenOrderWeights(int bandwidth);
    static const double *findOddOrderWeights(int bandwidth);

  public:
    explicit QuadratureWeights(int bandwidth);

    int getBandwidth() const;
    bool isValid() const;
    int getNumberOfWeights() const;
    const double *getEvenOrderWeights() const;
    const double *getOddOrderWeights() const;
    const double *getWeightsForOrder(int m) const;
};

#endif
