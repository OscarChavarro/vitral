#ifndef __POLYNOMIAL_SURFACE__
#define __POLYNOMIAL_SURFACE__

#include "vsdk/toolkit/common/VSDK.h"

#include "vsdk/toolkit/environment/geometry/volume/ImplicitSolid.h"

// Implicit solid F(x,y,z) < 0 of a polynomial of order 2 to 7 in x, y and z.
// Coefficients are stored in the PovRay term order: decreasing powers of x,
// then of y, then of z, so a quartic's 35 terms run from x^4 (index 0) down to
// the constant (index 34). getTermIndex and getTermPowers convert between term
// indices and powers. Ray roots come from the Sturm-sequence solver, or for
// quartics from the closed-form solver unless Sturm sequences are requested.
// The surface is generally unbounded; bound it by composition when needed.
class PolynomialSurface : public ImplicitSolid {
public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;
    enum { MINIMUM_ORDER = 2 };
    enum { MAXIMUM_ORDER = 7 };
    enum { MAXIMUM_TERMS = 120 };
    // Root solver tolerance of PovRay polynomial shapes.
    static const double SOLVER_EPSILON;
    // PovRay drops expanded ray coefficients of magnitude below this value.
    static const double POVRAY_EXPANSION_CUTOFF;
private:
    static const int TERM_COUNTS[MAXIMUM_ORDER + 1];
    static const int BINOMIAL[11][12];
    static const int FACTORIALS[MAXIMUM_ORDER + 1];
    int order;
    BOOLEAN sturm;
    double coefficients[MAXIMUM_TERMS];
    static int rollTerm(int order, int x, int y, int z);
    /// BORROW: `coeffsRef`, `qRef`: valid during the call; never deleted here.
    static void transform(int order, double* coeffsRef, Matrix4x4d* qRef, double cutoff);
    /// BORROW: `qRef`: valid during the call; never deleted here.
    static double partialTerm(const Matrix4x4d* qRef, int row, int power, int i, int j, int k, int l);
    /// BORROW: `depthsRef`: valid during the call; never deleted here.
    int intersectGeneral(const Vector3Dd& origin, const Vector3Dd& direction,
        double minimumDistance, double* depthsRef, double cutoff) const;
    /// BORROW: `depthsRef`: valid during the call; never deleted here.
    int intersectQuartic(const Vector3Dd& origin, const Vector3Dd& direction,
        double minimumDistance, double* depthsRef) const;
    Vector3Dd quarticGradient(const Vector3Dd& point) const;
    static FloatingInterval power(const FloatingInterval& value, int exponent);
public:
    // All coefficients start at zero. Throws java::IllegalArgumentException
    // for an order outside [MINIMUM_ORDER, MAXIMUM_ORDER].
    PolynomialSurface(int order, BOOLEAN useSturmSequences);
    static BOOLEAN isValidOrder(int order);
    static int getTermCount(int order);
    // Term index of x^xPower y^yPower z^zPower, or -1 when the powers are
    // negative or add up to more than order.
    static int getTermIndex(int order, int xPower, int yPower, int zPower);
    // Powers of term index; constantPower is order minus the other three.
    static void getTermPowers(int order, int index, int& xPower, int& yPower,
        int& zPower, int& constantPower);
    int getOrder() const { return order; }
    BOOLEAN usesSturmSequences() const { return sturm; }
    /// BORROW (return): array `coefficients`; never deleted by the caller.
    double* getCoefficients() { return coefficients; }
    /// BORROW (return): array `coefficients`; never deleted by the caller.
    const double* getCoefficients() const { return coefficients; }
    // PovRay ray roots: distances d >= minimumDistance along the unit direction
    // where the surface is crossed, in solver order; returns their count (at
    // most order). Orders other than 4 drop expanded coefficients below
    // POVRAY_EXPANSION_CUTOFF; the typed queries keep them.
    /// BORROW: `depthsRef`: valid during the call; never deleted here.
    int intersect(const Vector3Dd& origin, const Vector3Dd& unitDirection,
        double minimumDistance, double* depthsRef) const;
    // Coefficients of t^order down to t^0 of F(origin + t*direction), by
    // general term expansion, zeroing those below cutoff in magnitude; the
    // quartic solver path uses its own expansion.
    /// BORROW: `resultRef`: valid during the call; never deleted here.
    void getRayPolynomial(const Vector3Dd& origin, const Vector3Dd& direction,
        double* resultRef, double cutoff) const;
    /// BORROW: `resultRef`: valid during the call; never deleted here.
    void getQuarticRayPolynomial(const Vector3Dd& origin, const Vector3Dd& direction,
        double* resultRef) const;
    double evaluate(const Vector3Dd& point) const;
    Vector3Dd gradient(const Vector3Dd& point) const;

    /// OWN (return): new object; the caller deletes it.
    virtual Geometry* copyGeometry() const;
    virtual double evaluateField(const Vector3Dd& point) const { return evaluate(point); }
    virtual Vector3Dd evaluateFieldGradient(const Vector3Dd& point) const { return gradient(point); }
    virtual FloatingInterval encloseField(const FloatingInterval& x, const FloatingInterval& y,
        const FloatingInterval& z) const;
    virtual BOOLEAN encloseFieldGradient(const FloatingInterval& x, const FloatingInterval& y,
        const FloatingInterval& z, FloatingInterval& gx, FloatingInterval& gy,
        FloatingInterval& gz) const;
    virtual BOOLEAN findRayRoots(const Vector3Dd& origin, const Vector3Dd& unitDirection,
        double maximumDistance, ArrayList<double>& distances) const;
    virtual void getBounds(GeometryBounds& result) const;
};
#endif
