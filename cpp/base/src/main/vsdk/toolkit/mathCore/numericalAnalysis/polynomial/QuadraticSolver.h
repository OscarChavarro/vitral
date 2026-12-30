#ifndef __QUADRATIC_SOLVER__
#define __QUADRATIC_SOLVER__

class QuadraticSolver {
  public:
    /// BORROW: `coefficientsRef`, `rootsRef`: valid during the call; never deleted here.
    static int solve(const double *coefficientsRef, double *rootsRef);
};

#endif
