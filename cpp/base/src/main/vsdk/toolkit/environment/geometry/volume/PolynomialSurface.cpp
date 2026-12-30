#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/PolynomialSolver.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/QuadraticSolver.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/QuarticSolver.h"
#include "vsdk/toolkit/environment/geometry/volume/PolynomialSurface.h"

static_assert(PolynomialSurface::MAXIMUM_ORDER == PolynomialSolver::MAX_ORDER,
    "polynomial order limit must match the solver");

static constexpr double COEFFICIENT_LIMIT = 1.0e-20;

const int PolynomialSurface::TERM_COUNTS[MAXIMUM_ORDER + 1] = {1, 4, 10, 20, 35, 56, 84, 120};
const int PolynomialSurface::BINOMIAL[11][12] = {{0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 1, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 1, 3, 3, 1, 0, 0, 0, 0, 0, 0, 0}, {0, 1, 4, 6, 4, 1, 0, 0, 0, 0, 0, 0},
    {0, 1, 5, 10, 10, 5, 1, 0, 0, 0, 0, 0},
    {0, 1, 6, 15, 20, 15, 6, 1, 0, 0, 0, 0},
    {0, 1, 7, 21, 35, 35, 21, 7, 1, 0, 0, 0},
    {0, 1, 8, 28, 56, 70, 56, 28, 8, 1, 0, 0},
    {0, 1, 9, 36, 84, 126, 126, 84, 36, 9, 1, 0},
    {0, 1, 10, 45, 120, 210, 252, 210, 120, 45, 10, 1}};
const int PolynomialSurface::FACTORIALS[MAXIMUM_ORDER + 1] = {1, 1, 2, 6, 24, 120, 720, 5040};

PolynomialSurface::PolynomialSurface(int initialOrder, bool useSturmSequences) :
    order(initialOrder), sturm(useSturmSequences), coefficients()
{
    if (!isValidOrder(initialOrder))
        throw java::IllegalArgumentException("PolynomialSurface order must be in [2, 7]");
}

Geometry* PolynomialSurface::copyGeometry() const { return new PolynomialSurface(*this); }

bool PolynomialSurface::isValidOrder(int value)
{
    return value >= MINIMUM_ORDER && value <= MAXIMUM_ORDER;
}

int PolynomialSurface::getTermCount(int value)
{
    return value >= 0 && value <= MAXIMUM_ORDER ? TERM_COUNTS[value] : 0;
}

int PolynomialSurface::rollTerm(int order, int x, int y, int z)
{
    const int xstart = BINOMIAL[order - x + 2][order - x];
    order = order - x;
    const int ystart = BINOMIAL[order - y + 1][order - y];
    order = order - y;
    const int zstart = BINOMIAL[order - z][order - z];
    return xstart + ystart + zstart;
}

int PolynomialSurface::getTermIndex(int value, int x, int y, int z)
{
    if (value < 0 || value > MAXIMUM_ORDER || x < 0 || y < 0 || z < 0 || x + y + z > value)
        return -1;
    return rollTerm(value, x, y, z);
}

void PolynomialSurface::getTermPowers(int order, int index, int& x, int& y, int& z, int& w)
{
    int i;
    int torder;
    if (index == 0) {
        x = order; y = 0; z = 0; w = 0;
        return;
    }
    if (order == 1) {
        if (index == 1) {
            x = 0; y = 1; z = 0; w = 0;
            return;
        }
        x = 0; y = 0; z = 3 - index;
        w = order - (x + y + z);
        return;
    }
    for (i = 0; BINOMIAL[3 + i][i + 1] <= index; i++) {
    }
    torder = order;
    x = torder - i;
    index -= BINOMIAL[2 + i][i];
    torder = i;
    if (index == 0) {
        y = torder; z = 0; w = 0;
        return;
    }
    if (torder == 1) {
        y = 0; z = 2 - index;
        w = order - (x + y + z);
        return;
    }
    for (i = 0; BINOMIAL[2 + i][i + 1] <= index; i++) {
    }
    y = torder - i;
    index -= BINOMIAL[1 + i][i];
    torder = i;
    z = torder - index;
    w = order - (x + y + z);
}

double PolynomialSurface::partialTerm(const Matrix4x4d* qRef, int row, int pwr, int i, int j, int k, int l)
{
    double result = (double)(FACTORIALS[pwr] / (FACTORIALS[i] * FACTORIALS[j] *
        FACTORIALS[k] * FACTORIALS[l]));
    for (int n = 0; n < i; n++) result *= qRef->get(0, row);
    for (int n = 0; n < j; n++) result *= qRef->get(1, row);
    for (int n = 0; n < k; n++) result *= qRef->get(2, row);
    for (int n = 0; n < l; n++) result *= qRef->get(3, row);
    return result;
}

// Substitutes the linear map q into the polynomial coeffs of the given order.
void PolynomialSurface::transform(int order, double* coeffsRef, Matrix4x4d* qRef, double cutoff)
{
    int termIndex;
    int partialIndex;
    int ip;
    int i;
    int i0;
    int i1;
    int i2;
    int i3;
    int jp;
    int j;
    int j0;
    int j1;
    int j2;
    int j3;
    int kp;
    int k;
    int k0;
    int k1;
    int k2;
    int k3;
    int wp;
    double b[MAXIMUM_TERMS];
    double term;
    double tempx;
    double tempy;
    double tempz;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            if (qRef->get(i, j) > -COEFFICIENT_LIMIT && qRef->get(i, j) < COEFFICIENT_LIMIT) {
                *qRef = qRef->withVal(i, j, 0.0);
            }
        }
    }

    for (i = 0; i < TERM_COUNTS[order]; i++) {
        b[i] = 0.0;
    }
    for (termIndex = 0; termIndex < TERM_COUNTS[order]; termIndex++) {
        if (coeffsRef[termIndex] != 0.0) {
            getTermPowers(order, termIndex, ip, jp, kp, wp);
            // Step through terms in: (q[0][0]*x+q[0][1]*y+q[0][2]*z+q[0][3])^i
            for (i = 0; i < TERM_COUNTS[ip]; i++) {
                getTermPowers(ip, i, i0, i1, i2, i3);
                tempx =
                    partialTerm(qRef, 0, ip, i0, i1, i2, i3);
                if (tempx != 0.0) {

                    // Step through terms in:
                    // (q[1][0]*x+q[1][1]*y+q[1][2]*z+q[1][3])^j
                    for (j = 0; j < TERM_COUNTS[jp]; j++) {
                        getTermPowers(jp, j, j0, j1, j2, j3);
                        tempy = partialTerm(
                            qRef, 1, jp, j0, j1, j2, j3);
                        if (tempy != 0.0) {

                            // Step through terms in:
                            // (q[2][0]*x+q[2][1]*y+q[2][2]*z+q[2][3])^k
                            for (k = 0; k < TERM_COUNTS[kp]; k++) {
                                getTermPowers(
                                    kp, k, k0, k1, k2, k3);
                                tempz = partialTerm(
                                    qRef, 2, kp, k0, k1, k2, k3);
                                if (tempz != 0.0) {
                                    // Figure out it's index, and add into
                                    // result
                                    partialIndex = rollTerm(order,
                                        i0 + j0 + k0, i1 + j1 + k1,
                                        i2 + j2 + k2);
                                    term = coeffsRef[termIndex] * tempx *
                                                  tempy * tempz;
                                    b[partialIndex] += term;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    for (i = 0; i < TERM_COUNTS[order]; i++) {
        if (b[i] > -cutoff && b[i] < cutoff) {
            coeffsRef[i] = 0.0;
        } else {
            coeffsRef[i] = b[i];
        }
    }
}


void PolynomialSurface::getRayPolynomial(const Vector3Dd& origin, const Vector3Dd& direction,
    double* resultRef, double cutoff) const
{
    double a[MAXIMUM_TERMS];
    for (int i = 0; i < TERM_COUNTS[order]; i++) a[i] = coefficients[i];
    Matrix4x4d q = Matrix4x4d::identityMatrix().multiply(0.0);
    q = q.withVal(0, 0, direction.x());
    q = q.withVal(3, 0, origin.x());
    q = q.withVal(0, 1, direction.y());
    q = q.withVal(3, 1, origin.y());
    q = q.withVal(0, 2, direction.z());
    q = q.withVal(3, 2, origin.z());
    transform(order, a, &q, cutoff);
    // The polynomial is now in x alone: x^(order-i) holds the t^(order-i) term.
    for (int i = 0; i <= order; i++) resultRef[i] = a[BINOMIAL[3 + i][4] - 1];
}

int PolynomialSurface::intersectGeneral(const Vector3Dd& origin, const Vector3Dd& direction,
    double minimumDistance, double* depthsRef, double cutoff) const
{
    double t[MAXIMUM_ORDER + 1];
    int i;
    int j;
    getRayPolynomial(origin, direction, t, cutoff);
    for (i = 0; i <= order; i++) {
        if (t[i] > -COEFFICIENT_LIMIT && t[i] < COEFFICIENT_LIMIT) {
            t[i] = 0.0;
        }
    }
    for (i = 0, j = order; i <= order; i++) {
        if (t[i] != 0.0) {
            break;
        }
        j -= 1;
    }
    if (j > 2) {
        PolynomialSolver polynomialSolver(j, &t[i]);
        return polynomialSolver.solve(depthsRef, minimumDistance, SOLVER_EPSILON);
    }
    // The three lowest coefficients; leading entries are zero when j < 2.
    if (j > 0) {
        return QuadraticSolver::solve(&t[order - 2], depthsRef);
    }
    return 0;
}

void PolynomialSurface::getQuarticRayPolynomial(const Vector3Dd& origin,
    const Vector3Dd& direction, double* resultRef) const
{
    /// BORROW: array `coefficients`; valid in this function; never deleted here.
    const double* aRef = coefficients;
    const double x = origin.x();
    const double y = origin.y();
    const double z = origin.z();
    const double xx = direction.x();
    const double yy = direction.y();
    const double zz = direction.z();
    const double x2 = x * x;
    const double y2 = y * y;
    const double z2 = z * z;
    const double x3 = x * x2;
    const double y3 = y * y2;
    const double z3 = z * z2;
    const double x4 = x * x3;
    const double y4 = y * y3;
    const double z4 = z * z3;
    const double xx2 = xx * xx;
    const double yy2 = yy * yy;
    const double zz2 = zz * zz;
    const double xx3 = xx * xx2;
    const double yy3 = yy * yy2;
    const double zz3 = zz * zz2;
    const double xx4 = xx * xx3;
    const double yy4 = yy * yy3;
    const double zz4 = zz * zz3;
    const double xZ = x * z;
    const double xZz = x * zz;
    const double xxZ = xx * z;
    const double xxZz = xx * zz;
    const double xY = x * y;
    const double xYy = x * yy;
    const double xxY = xx * y;
    const double xxYy = xx * yy;
    const double yZ = y * z;
    const double yZz = y * zz;
    const double yyZ = yy * z;
    const double yyZz = yy * zz;

    /**
    Determine the coefficients of t^n, where the line is represented
    as (x,y,z) + (xx,yy,zz)*t.
    */
    double temp = aRef[0] * xx4;
    temp += aRef[1] * xx3 * yy;
    temp += aRef[2] * xx3 * zz;
    temp += aRef[4] * xx2 * yy2;
    temp += aRef[5] * xx2 * yyZz;
    temp += aRef[7] * xx2 * zz2;
    temp += aRef[10] * xx * yy3;
    temp += aRef[11] * xxZz * yy2;
    temp += aRef[13] * xxYy * zz2;
    temp += aRef[16] * xx * zz3;
    temp += aRef[20] * yy4;
    temp += aRef[21] * yy3 * zz;
    temp += aRef[23] * yy2 * zz2;
    temp += aRef[26] * yy * zz3;
    temp += aRef[30] * zz4;

    resultRef[0] = temp;

    temp = 4 * aRef[0] * x * xx3;
    temp += aRef[1] * (3 * xx2 * xYy + xx3 * y);
    temp += aRef[2] * (3 * xx2 * xZz + xx3 * z);
    temp += aRef[3] * xx3;
    temp += aRef[4] * (2 * x * xx * yy2 + 2 * xx2 * y * yy);
    temp += aRef[5] * (xx2 * (yZz + yyZ) + 2 * xYy * xxZz);
    temp += aRef[6] * xx2 * yy;
    temp += aRef[7] * (2 * x * xx * zz2 + 2 * xx2 * z * zz);
    temp += aRef[8] * xx2 * zz;
    temp += aRef[10] * (x * yy3 + 3 * xxY * yy2);
    temp += aRef[11] * (xx * (2 * y * yyZz + yy2 * z) + xZz * yy2);
    temp += aRef[12] * xx * yy2;
    temp += aRef[13] * (xx * (y * zz2 + 2 * yyZ * zz) + xYy * zz2);
    temp += aRef[14] * xxYy * zz;
    temp += aRef[16] * (x * zz3 + 3 * xxZ * zz2);
    temp += aRef[17] * xx * zz2;
    temp += 4 * aRef[20] * y * yy3;
    temp += aRef[21] * (3 * yy2 * yZz + yy3 * z);
    temp += aRef[22] * yy3;
    temp += zz * (2 * aRef[23] * yy * (yZz + yyZ) + aRef[24] * yy2 +
                     zz * (aRef[26] * (yZz + 3 * yyZ) + aRef[27] * yy +
                              zz * (4 * aRef[30] * z + aRef[31])));
    resultRef[1] = temp;

    temp = 6 * aRef[0] * x2 * xx2;
    temp += 3 * aRef[1] * x * xx * (xYy + xxY);
    temp += 3 * aRef[2] * x * xx * (xZz + xxZ);
    temp += 3 * aRef[3] * x * xx2;
    temp += aRef[4] * (x2 * yy2 + 4 * xYy * xxY + xx2 * y2);
    temp += aRef[5] * (x2 * yyZz + 2 * x * xx * (yZz + yyZ) + xx2 * yZ);
    temp += aRef[6] * (2 * x * xxYy + xx2 * y);
    temp += aRef[7] * (x2 * zz2 + 4 * xZz * xxZ + xx2 * z2);
    temp += aRef[8] * (2 * x * xxZz + xx2 * z);
    temp += aRef[9] * xx2;
    temp += aRef[10] * (3 * xY * yy2 + 3 * xxYy * y2);
    temp += aRef[11] * (xYy * (2 * yZz + yyZ) + xx * (y2 * zz + 2 * y * yyZ));
    temp += aRef[12] * (x * yy2 + 2 * xxY * yy);
    temp += aRef[13] * (xZz * (yZz + 2 * yyZ) + xx * (2 * yZ * zz + yy * z2));
    temp += aRef[14] * (xYy * zz + xx * (yZz + yyZ));
    temp += aRef[15] * xxYy;
    temp += aRef[16] * (3 * xZ * zz2 + 3 * xxZz * z2);
    temp += aRef[17] * (x * zz2 + 2 * xxZ * zz);
    temp += aRef[18] * xxZz;
    temp += 6 * aRef[20] * y2 * yy2;
    temp += 3 * aRef[21] * y * yy * (yZz + yyZ);
    temp += 3 * aRef[22] * y * yy2;
    temp += aRef[23] * (y2 * zz2 + 4 * yZz * yyZ + yy2 * z2);
    temp += aRef[24] * (2 * y * yyZz + yy2 * z);
    temp += aRef[25] * yy2;
    temp += zz * (3 * aRef[26] * z * (yZz + yyZ) + aRef[27] * (yZz + 2 * yyZ) +
                     aRef[28] * yy + 6 * aRef[30] * z2 * zz + 3 * aRef[31] * z * zz +
                     aRef[32] * zz);
    resultRef[2] = temp;

    temp = 4 * aRef[0] * x3 * xx;
    temp += aRef[1] * x2 * (xYy + 3 * xxY);
    temp += aRef[2] * x2 * (xZz + 3 * xxZ);
    temp += 3 * aRef[3] * x2 * xx;
    temp += 2 * aRef[4] * xY * (xYy + xxY);
    temp += aRef[5] * x * (x * (yZz + yyZ) + 2 * xxY * z);
    temp += aRef[6] * x * (xYy + 2 * xxY);
    temp += 2 * aRef[7] * xZ * (xZz + xxZ);
    temp += aRef[8] * x * (xZz + 2 * xxZ);
    temp += 2 * aRef[9] * x * xx;
    temp += aRef[10] * (3 * xYy * y2 + xx * y3);
    temp += aRef[11] * (xY * (yZz + 2 * yyZ) + xxZ * y2);
    temp += aRef[12] * (2 * xY * yy + xx * y2);
    temp += aRef[13] * (xZ * (2 * yZz + yyZ) + xxY * z2);
    temp += aRef[14] * (x * (yZz + yyZ) + xxY * z);
    temp += aRef[15] * (xYy + xxY);
    temp += aRef[16] * (3 * xZz * z2 + xx * z3);
    temp += aRef[17] * (2 * xZ * zz + xx * z2);
    temp += aRef[18] * (xZz + xxZ);
    temp += aRef[19] * xx;
    temp += 4 * aRef[20] * y3 * yy;
    temp += aRef[21] * y2 * (yZz + 3 * yyZ);
    temp += 3 * aRef[22] * y2 * yy;
    temp += 2 * aRef[23] * yZ * (yZz + yyZ);
    temp += aRef[24] * y * (yZz + 2 * yyZ);
    temp += 2 * aRef[25] * y * yy;
    temp += aRef[26] * (3 * yZz * z2 + yy * z3);
    temp += aRef[27] * (2 * yZ * zz + yy * z2);
    temp += aRef[28] * (yZz + yyZ);
    temp += aRef[29] * yy;
    temp += zz * (4 * aRef[30] * z3 + 3 * aRef[31] * z2 + 2 * aRef[32] * z + aRef[33]);
    resultRef[3] = temp;

    temp = aRef[0] * x4;
    temp += aRef[1] * x3 * y;
    temp += aRef[2] * x3 * z;
    temp += aRef[3] * x3;
    temp += aRef[4] * x2 * y2;
    temp += aRef[5] * x2 * yZ;
    temp += aRef[6] * x2 * y;
    temp += aRef[7] * x2 * z2;
    temp += aRef[8] * x2 * z;
    temp += aRef[9] * x2;
    temp += aRef[10] * x * y3;
    temp += aRef[11] * x * y2 * z;
    temp += aRef[12] * x * y2;
    temp += aRef[13] * xY * z2;
    temp += aRef[14] * xY * z;
    temp += aRef[15] * xY;
    temp += aRef[16] * x * z3;
    temp += aRef[17] * x * z2;
    temp += aRef[18] * xZ;
    temp += aRef[19] * x;
    temp += aRef[20] * y4;
    temp += aRef[21] * y3 * z;
    temp += aRef[22] * y3;
    temp += aRef[23] * y2 * z2;
    temp += aRef[24] * y2 * z;
    temp += aRef[25] * y2;
    temp += aRef[26] * y * z3;
    temp += aRef[27] * y * z2;
    temp += aRef[28] * yZ;
    temp += aRef[29] * y;
    temp += aRef[30] * z4;
    temp += aRef[31] * z3;
    temp += aRef[32] * z2;
    temp += aRef[33] * z;
    temp += aRef[34];
    resultRef[4] = temp;
}

int PolynomialSurface::intersectQuartic(const Vector3Dd& origin, const Vector3Dd& direction,
    double minimumDistance, double* depthsRef) const
{
    double t[5];
    getQuarticRayPolynomial(origin, direction, t);
    if (sturm) {
        if (t[0] == 0.0) {
            if (t[1] == 0.0) {
                return QuadraticSolver::solve(&t[2], depthsRef);
            }
            PolynomialSolver cubicSolver(3, &t[1]);
            return cubicSolver.solve(depthsRef, minimumDistance, SOLVER_EPSILON);
        }
        PolynomialSolver quarticSolver(4, &t[0]);
        return quarticSolver.solve(depthsRef, minimumDistance, SOLVER_EPSILON);
    }
    return QuarticSolver::solve(&t[0], depthsRef, minimumDistance, SOLVER_EPSILON);
}

int PolynomialSurface::intersect(const Vector3Dd& origin, const Vector3Dd& unitDirection,
    double minimumDistance, double* depthsRef) const
{
    if (order == 4) return intersectQuartic(origin, unitDirection, minimumDistance, depthsRef);
    return intersectGeneral(origin, unitDirection, minimumDistance, depthsRef, POVRAY_EXPANSION_CUTOFF);
}

double PolynomialSurface::evaluate(const Vector3Dd& point) const
{
    double x[MAXIMUM_ORDER + 1];
    double y[MAXIMUM_ORDER + 1];
    double z[MAXIMUM_ORDER + 1];
    int k0, k1, k2, k3;
    x[0] = 1.0;
    y[0] = 1.0;
    z[0] = 1.0;
    x[1] = point.x();
    y[1] = point.y();
    z[1] = point.z();
    for (int i = 2; i <= MAXIMUM_ORDER; i++) {
        x[i] = x[1] * x[i - 1];
        y[i] = y[1] * y[i - 1];
        z[i] = z[1] * z[i - 1];
    }
    double result = 0.0;
    for (int i = 0; i < TERM_COUNTS[order]; i++) {
        getTermPowers(order, i, k0, k1, k2, k3);
        result += coefficients[i] * x[k0] * y[k1] * z[k2];
    }
    return result;
}

Vector3Dd PolynomialSurface::quarticGradient(const Vector3Dd& point) const
{
    /// BORROW: array `coefficients`; valid in this function; never deleted here.
    const double* aRef = coefficients;
    const double x = point.x();
    const double y = point.y();
    const double z = point.z();
    const double x2 = x * x;
    const double y2 = y * y;
    const double z2 = z * z;
    const double x3 = x * x2;
    const double y3 = y * y2;
    const double z3 = z * z2;
    const double nx =
        4 * aRef[0] * x3 + 3 * x2 * (aRef[1] * y + aRef[2] * z + aRef[3]) +
        2 * x *
            (aRef[4] * y2 + y * (aRef[5] * z + aRef[6]) + aRef[7] * z2 + aRef[8] * z + aRef[9]) +
        aRef[10] * y3 + y2 * (aRef[11] * z + aRef[12]) +
        y * (aRef[13] * z2 + aRef[14] * z + aRef[15]) + aRef[16] * z3 + aRef[17] * z2 +
        aRef[18] * z + aRef[19];

    const double ny = aRef[1] * x3 + x2 * (2 * aRef[4] * y + aRef[5] * z + aRef[6]) +
                x * (3 * aRef[10] * y2 + 2 * y * (aRef[11] * z + aRef[12]) + aRef[13] * z2 +
                        aRef[14] * z + aRef[15]) +
                4 * aRef[20] * y3 + 3 * y2 * (aRef[21] * z + aRef[22]) +
                2 * y * (aRef[23] * z2 + aRef[24] * z + aRef[25]) + aRef[26] * z3 +
                aRef[27] * z2 + aRef[28] * z + aRef[29];

    const double nz = aRef[2] * x3 + x2 * (aRef[5] * y + 2 * aRef[7] * z + aRef[8]) +
                x * (aRef[11] * y2 + y * (2 * aRef[13] * z + aRef[14]) + 3 * aRef[16] * z2 +
                        2 * aRef[17] * z + aRef[18]) +
                aRef[21] * y3 + y2 * (2 * aRef[23] * z + aRef[24]) +
                y * (3 * aRef[26] * z2 + 2 * aRef[27] * z + aRef[28]) + 4 * aRef[30] * z3 +
                3 * aRef[31] * z2 + 2 * aRef[32] * z + aRef[33];
    return Vector3Dd(nx, ny, nz);
}

Vector3Dd PolynomialSurface::gradient(const Vector3Dd& point) const
{
    if (order == 4) return quarticGradient(point);
    int xp, yp, zp, wp;
    double x[MAXIMUM_ORDER + 1];
    double y[MAXIMUM_ORDER + 1];
    double z[MAXIMUM_ORDER + 1];
    x[0] = 1.0;
    y[0] = 1.0;
    z[0] = 1.0;
    x[1] = point.x();
    y[1] = point.y();
    z[1] = point.z();
    for (int i = 2; i <= order; i++) {
        x[i] = point.x() * x[i - 1];
        y[i] = point.y() * y[i - 1];
        z[i] = point.z() * z[i - 1];
    }
    /// BORROW: array `coefficients`; valid in this function; never deleted here.
    const double* aRef = coefficients;
    double rx = 0.0;
    double ry = 0.0;
    double rz = 0.0;
    for (int i = 0; i < TERM_COUNTS[order]; i++) {
        getTermPowers(order, i, xp, yp, zp, wp);
        if (xp >= 1) {
            rx += xp * aRef[i] * x[xp - 1] * y[yp] * z[zp];
        }
        if (yp >= 1) {
            ry += yp * aRef[i] * x[xp] * y[yp - 1] * z[zp];
        }
        if (zp >= 1) {
            rz += zp * aRef[i] * x[xp] * y[yp] * z[zp - 1];
        }
    }
    return Vector3Dd(rx, ry, rz);
}

FloatingInterval PolynomialSurface::power(const FloatingInterval& value, int exponent)
{
    if (exponent == 0) return FloatingInterval::exact(1.0);
    if (exponent == 1) return value;
    if (exponent % 2 == 0) return power(value.square(), exponent / 2);
    return value.multiply(power(value, exponent - 1));
}

FloatingInterval PolynomialSurface::encloseField(const FloatingInterval& x,
    const FloatingInterval& y, const FloatingInterval& z) const
{
    if (!x.isValid() || !y.isValid() || !z.isValid()) return FloatingInterval();
    FloatingInterval result = FloatingInterval::exact(0.0);
    int xp, yp, zp, wp;
    for (int i = 0; i < TERM_COUNTS[order]; i++) {
        if (coefficients[i] == 0.0) continue;
        if (!java::Double::isFinite(coefficients[i])) return FloatingInterval();
        getTermPowers(order, i, xp, yp, zp, wp);
        result = result.add(FloatingInterval::exact(coefficients[i]).multiply(
            power(x, xp).multiply(power(y, yp)).multiply(power(z, zp))));
    }
    return result;
}

bool PolynomialSurface::encloseFieldGradient(const FloatingInterval& x,
    const FloatingInterval& y, const FloatingInterval& z, FloatingInterval& gx,
    FloatingInterval& gy, FloatingInterval& gz) const
{
    if (!x.isValid() || !y.isValid() || !z.isValid()) return false;
    gx = gy = gz = FloatingInterval::exact(0.0);
    int xp, yp, zp, wp;
    for (int i = 0; i < TERM_COUNTS[order]; i++) {
        if (coefficients[i] == 0.0) continue;
        if (!java::Double::isFinite(coefficients[i])) return false;
        getTermPowers(order, i, xp, yp, zp, wp);
        const FloatingInterval c = FloatingInterval::exact(coefficients[i]);
        if (xp > 0) gx = gx.add(c.multiply(FloatingInterval::exact(xp)).multiply(
            power(x, xp - 1).multiply(power(y, yp)).multiply(power(z, zp))));
        if (yp > 0) gy = gy.add(c.multiply(FloatingInterval::exact(yp)).multiply(
            power(x, xp).multiply(power(y, yp - 1)).multiply(power(z, zp))));
        if (zp > 0) gz = gz.add(c.multiply(FloatingInterval::exact(zp)).multiply(
            power(x, xp).multiply(power(y, yp)).multiply(power(z, zp - 1))));
    }
    return gx.isValid() && gy.isValid() && gz.isValid();
}

bool PolynomialSurface::findRayRoots(const Vector3Dd& origin, const Vector3Dd& unitDirection,
    double, java::ArrayList<double>& distances) const
{
    for (int i = 0; i < TERM_COUNTS[order]; i++)
        if (!java::Double::isFinite(coefficients[i])) return false;
    double depths[MAXIMUM_ORDER];
    // The typed queries keep every expanded coefficient.
    const int count = order == 4 ? intersectQuartic(origin, unitDirection, 0.0, depths) :
        intersectGeneral(origin, unitDirection, 0.0, depths, 0.0);
    for (int i = 0; i < count; i++) distances.add(depths[i]);
    return true;
}

void PolynomialSurface::getBounds(GeometryBounds& result) const
{
    for (int i = 0; i < TERM_COUNTS[order]; i++)
        if (!java::Double::isFinite(coefficients[i])) { result.setIndeterminate(); return; }
    result.setUnbounded();
}

//= Bounds of the field, [KALR1989] ========================================

SignedDistanceQuality PolynomialSurface::getSignedDistanceQuality() const
{
    for ( int i = 0; i < TERM_COUNTS[order]; i++ ) {
        if ( !java::Double::isFinite(coefficients[i]) ) {
            return SignedDistanceQuality::Unsupported;
        }
    }
    return SignedDistanceQuality::Bound;
}

double PolynomialSurface::signedDistance(const Vector3Dd& point) const
{
    return getSignedDistanceQuality() == SignedDistanceQuality::Unsupported ?
        java::Double::NaN : signedDistanceBound(point);
}

double PolynomialSurface::fieldAt(const Vector3Dd& point) const { return evaluate(point); }
Vector3Dd PolynomialSurface::fieldGradientAt(const Vector3Dd& point) const { return gradient(point); }

/**
Bounds of the first and second derivatives in a ball: the polynomial is a sum
of terms, so its bound is the sum of theirs ([KALR1989], appendix A.1). The
largest value of a derivative of a term is at the largest |x|, |y| and |z|.
*/
void PolynomialSurface::boundDerivatives(const Vector3Dd& center, double radius, double& outGradient,
    double& outHessian) const
{
    double powers[MAXIMUM_ORDER + 1][3];
    const double largest[3] = {java::Math::abs(center.x()) + radius, java::Math::abs(center.y()) + radius,
        java::Math::abs(center.z()) + radius};
    for ( int axis = 0; axis < 3; axis++ ) {
        powers[0][axis] = 1;
        for ( int p = 1; p <= order; p++ ) {
            powers[p][axis] = powers[p - 1][axis] * largest[axis];
        }
    }
    double first[3] = {0, 0, 0};
    double second[3] = {0, 0, 0}; // xx, yy, zz
    double crossed[3] = {0, 0, 0}; // yz, xz, xy
    for ( int i = 0; i < TERM_COUNTS[order]; i++ ) {
        const double c = java::Math::abs(coefficients[i]);
        if ( c == 0 ) {
            continue;
        }
        int e[3];
        int rest;
        getTermPowers(order, i, e[0], e[1], e[2], rest);
        double value[3];
        double derivative[3];
        double curvature[3];
        for ( int axis = 0; axis < 3; axis++ ) {
            value[axis] = powers[e[axis]][axis];
            derivative[axis] = e[axis] > 0 ? e[axis] * powers[e[axis] - 1][axis] : 0;
            curvature[axis] = e[axis] > 1 ? e[axis] * (e[axis] - 1) * powers[e[axis] - 2][axis] : 0;
        }
        for ( int axis = 0; axis < 3; axis++ ) {
            const int a = (axis + 1) % 3;
            const int b = (axis + 2) % 3;
            first[axis] += c * derivative[axis] * value[a] * value[b];
            second[axis] += c * curvature[axis] * value[a] * value[b];
            crossed[axis] += c * value[axis] * derivative[a] * derivative[b];
        }
    }
    outGradient = java::Math::sqrt(first[0] * first[0] + first[1] * first[1] + first[2] * first[2]);
    outHessian = java::Math::sqrt(second[0] * second[0] + second[1] * second[1] + second[2] * second[2] +
        2 * (crossed[0] * crossed[0] + crossed[1] * crossed[1] + crossed[2] * crossed[2]));
}

double PolynomialSurface::lipschitzConstant(const Vector3Dd& center, double radius) const
{
    double gradientBound;
    double hessianBound;
    boundDerivatives(center, radius, gradientBound, hessianBound);
    // The second one is better in small balls, where the terms cancel each other
    return java::Math::min(gradientBound, gradient(center).length() + radius * hessianBound);
}

double PolynomialSurface::gradientLipschitzConstant(const Vector3Dd& center, double radius) const
{
    double gradientBound;
    double hessianBound;
    boundDerivatives(center, radius, gradientBound, hessianBound);
    return hessianBound;
}
