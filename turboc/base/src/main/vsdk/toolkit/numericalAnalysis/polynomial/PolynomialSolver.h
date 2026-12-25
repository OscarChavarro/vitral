#ifndef __POLYNOMIAL_SOLVER__
#define __POLYNOMIAL_SOLVER__

class PolynomialSolver {
  public:
    enum { MAX_ORDER = 7 };

    PolynomialSolver();
    /// BORROW: `coefficientsRef`: valid during the call; never deleted here.
    PolynomialSolver(int order, const double *coefficientsRef);

    /// BORROW: `rootsRef`: valid during the call; never deleted here.
    int solve(double *rootsRef, double minValue, double epsilon) const;

  private:
    int order;
    double coefficients[MAX_ORDER + 1];

    static const double COEFFICIENT_LIMIT;
    enum { MAX_ITERATIONS = 50 };
    static const double POLYNOMIAL_MAX_DISTANCE;

    /// BORROW: `remainderRef`: valid during the call; never deleted here.
    int polynomialRemainder(
        const PolynomialSolver &divisor, PolynomialSolver *remainderRef) const;
    /// BORROW: `rootRef`: valid during the call; never deleted here.
    int solveByRegulaFalsi(
        double a, double b, double epsilon, double *rootRef) const;
    /// BORROW: `sturmSequenceRef`, `rootsRef`: valid during the call; never deleted here.
    void bisectRoots(int sequenceLength, const PolynomialSolver *sturmSequenceRef,
        double minimumValue, double maximumValue, int changesAtMinimum,
        int changesAtMaximum, double epsilon, double *rootsRef) const;
    /// BORROW: `sturmSequenceRef`: valid during the call; never deleted here.
    int countSignChanges(
        int sequenceLength, const PolynomialSolver *sturmSequenceRef, double value) const;
    double evaluatePolynomial(double x) const;
    /// BORROW: `sturmSequenceRef`: valid during the call; never deleted here.
    int buildSturmSequence(PolynomialSolver *sturmSequenceRef) const;
    /// BORROW: `sturmSequenceRef`, `atNegativeRef`, `atPositiveRef`: valid during the call; never
    /// deleted here.
    int countVisibleRoots(int sequenceLength, const PolynomialSolver *sturmSequenceRef,
        int *atNegativeRef, int *atPositiveRef) const;
};

#endif
