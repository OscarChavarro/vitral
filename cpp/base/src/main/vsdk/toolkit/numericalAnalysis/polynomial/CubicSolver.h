#ifndef __CUBIC_SOLVER__
#define __CUBIC_SOLVER__

class CubicSolver {
  private:
    static constexpr double TWO_PI_3 = 2.0943951023931954923084;
    static constexpr double TWO_PI_43 = 4.1887902047863909846168;
    /** Relative to the square of the cubic term of the reduced equation. */
    static constexpr double DOUBLE_ROOT_TOLERANCE = 1.0e-14;
    static double absoluteValue(double x);

  public:
    static int solve(const double *coefficients, double *roots);
};

#endif
