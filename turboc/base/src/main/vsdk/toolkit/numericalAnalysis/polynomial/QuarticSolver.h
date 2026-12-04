#ifndef __QUARTIC_SOLVER__
#define __QUARTIC_SOLVER__

class QuarticSolver {
  private:
    static const double COEFFICIENT_LIMIT;
    static const double FUDGE_FACTOR1;
    static const double FUDGE_FACTOR2;
    static const double FUDGE_FACTOR3;
    /** A double root can have a negative discriminant by rounding. */
    static const double DOUBLE_ROOT_TOLERANCE;
    static int hasDifficultCoefficients(int n, const double *coefficients);

  public:
    static int solve(
        const double *coefficients, double *roots, double minValue, double epsilon);
};

#endif
