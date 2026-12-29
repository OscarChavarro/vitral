//= References:                                                             =
//= [KALR1989] Kalra, Devendra and Barr, Alan H. "Guaranteed Ray            =
//=     Intersections with Implicit Surfaces", Computer Graphics 23(3),     =
//=     SIGGRAPH '89 Proceedings, 1989.                                     =
//=     PDF: doc/references/[KALR1989]_*.pdf                                =
#ifndef __POLYNOMIAL_SURFACE__
#define __POLYNOMIAL_SURFACE__

#include "vsdk/toolkit/environment/geometry/element/IntervalField.h"
#include "vsdk/toolkit/environment/geometry/volume/ImplicitSolid.h"

// Implicit solid F(x,y,z) < 0 of a polynomial of order 2 to 7 in x, y and z.
// Coefficients are stored in the PovRay term order: decreasing powers of x,
// then of y, then of z, so a quartic's 35 terms run from x^4 (index 0) down to
// the constant (index 34). getTermIndex and getTermPowers convert between term
// indices and powers. Ray roots come from the Sturm-sequence solver, or for
// quartics from the closed-form solver unless Sturm sequences are requested.
// The surface is generally unbounded; bound it by composition when needed.
class PolynomialSurface : public ImplicitSolid, public IntervalField {
public:
    static constexpr int MINIMUM_ORDER = 2;
    static constexpr int MAXIMUM_ORDER = 7;
    static constexpr int MAXIMUM_TERMS = 120;
    // Root solver tolerance of PovRay polynomial shapes.
    static constexpr double SOLVER_EPSILON = 1.0e-10;
    // PovRay drops expanded ray coefficients of magnitude below this value.
    static constexpr double POVRAY_EXPANSION_CUTOFF = 1.0e-4;
private:
    static const int TERM_COUNTS[MAXIMUM_ORDER + 1];
    static const int BINOMIAL[11][12];
    static const int FACTORIALS[MAXIMUM_ORDER + 1];
    int order;
    bool sturm;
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
    void boundDerivatives(const Vector3Dd& center, double radius, double& gradient, double& hessian) const;
public:
    // All coefficients start at zero. Throws java::IllegalArgumentException
    // for an order outside [MINIMUM_ORDER, MAXIMUM_ORDER].
    PolynomialSurface(int order, bool useSturmSequences);
    static bool isValidOrder(int order);
    static int getTermCount(int order);
    // Term index of x^xPower y^yPower z^zPower, or -1 when the powers are
    // negative or add up to more than order.
    static int getTermIndex(int order, int xPower, int yPower, int zPower);
    // Powers of term index; constantPower is order minus the other three.
    static void getTermPowers(int order, int index, int& xPower, int& yPower,
        int& zPower, int& constantPower);
    int getOrder() const { return order; }
    bool usesSturmSequences() const { return sturm; }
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
    Geometry* copyGeometry() const override;
    double evaluateField(const Vector3Dd& point) const override { return evaluate(point); }
    Vector3Dd evaluateFieldGradient(const Vector3Dd& point) const override { return gradient(point); }
    FloatingInterval encloseField(const FloatingInterval& x, const FloatingInterval& y,
        const FloatingInterval& z) const override;
    bool encloseFieldGradient(const FloatingInterval& x, const FloatingInterval& y,
        const FloatingInterval& z, FloatingInterval& gx, FloatingInterval& gy,
        FloatingInterval& gz) const override;
    bool findRayRoots(const Vector3Dd& origin, const Vector3Dd& unitDirection,
        double maximumDistance, java::ArrayList<double>& distances) const override;
    void getBounds(GeometryBounds& result) const override;

    /** `Bound` with finite coefficients */
    SignedDistanceQuality getSignedDistanceQuality() const override;
    double signedDistance(const Vector3Dd& point) const override;
    double getSignedDistanceSpread() const override { return DISTANCE_SPREAD; }

    // Bounds of the field, see `LipschitzField` and `IntervalField`
    /// BORROW (return): this geometry; never deleted by the caller.
    const LipschitzField* getLipschitzField() const override { return this; }
    double fieldAt(const Vector3Dd& point) const override;
    Vector3Dd fieldGradientAt(const Vector3Dd& point) const override;
    double lipschitzConstant(const Vector3Dd& center, double radius) const override;
    double gradientLipschitzConstant(const Vector3Dd& center, double radius) const override;
    /// BORROW (return): this geometry; never deleted by the caller.
    const IntervalField* getIntervalField() const override { return this; }
};
#endif
