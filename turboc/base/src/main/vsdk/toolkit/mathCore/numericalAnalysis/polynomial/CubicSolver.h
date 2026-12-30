#ifndef __CUBIC_SOLVER__
#define __CUBIC_SOLVER__

class CubicSolver {
  private:
    static const double TWO_PI_3;
    static const double TWO_PI_43;
    /** Relative to the square of the cubic term of the reduced equation. */
    static const double DOUBLE_ROOT_TOLERANCE;
    /**
    Relative to the square and the cube of the second normalized coefficient.
    Below them one root is thousands of times larger than the other two.
    */
    static const double DOMINANT_ROOT_LINEAR_LIMIT;
    static const double DOMINANT_ROOT_CONSTANT_LIMIT;
    static const int DOMINANT_ROOT_ITERATIONS;
    static double absoluteValue(double x);
    /// BORROW: `rootsRef`: valid during the call; never deleted here.
    static int solveWithDominantRoot(double a, double b, double c, double *rootsRef);

  public:
    /// BORROW: `coefficientsRef`, `rootsRef`: valid during the call; never deleted here.
    static int solve(const double *coefficientsRef, double *rootsRef);
};

#endif
