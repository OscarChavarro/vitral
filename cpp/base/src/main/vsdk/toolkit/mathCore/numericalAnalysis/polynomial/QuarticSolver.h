#ifndef __QUARTIC_SOLVER__
#define __QUARTIC_SOLVER__

class QuarticSolver {
  private:
    static constexpr double COEFFICIENT_LIMIT = 1.0e-20;
    static constexpr double FUDGE_FACTOR1 = 1.0e11;
    static constexpr double FUDGE_FACTOR2 = -1.0e-5;
    static constexpr double FUDGE_FACTOR3 = 1.0e-7;
    /** A double root can have a negative discriminant by rounding. */
    static constexpr double DOUBLE_ROOT_TOLERANCE = 1.0e-13;
    /// BORROW: `coefficientsRef`: valid during the call; never deleted here.
    static int hasDifficultCoefficients(int n, const double *coefficientsRef);

  public:
    /// BORROW: `coefficientsRef`, `rootsRef`: valid during the call; never deleted here.
    static int solve(
        const double *coefficientsRef, double *rootsRef, double minValue, double epsilon);
};

#endif
