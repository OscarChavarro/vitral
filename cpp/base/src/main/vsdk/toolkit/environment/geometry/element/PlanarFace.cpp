#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/geometry/element/PlanarFace.h"
#include "vsdk/toolkit/environment/geometry/element/PlanarFaceParametrization.h"

const double PlanarFace::EPSILON = PlanarFaceParametrization::EPSILON;

namespace {

// Double precision helpers, written out so that the operation order is the
// one documented by PlanarFace and does not depend on Vector3Dd's methods

inline Vector3Dd
difference(const Vector3Dd &a, const Vector3Dd &b) {
    return Vector3Dd(a.x() - b.x(), a.y() - b.y(), a.z() - b.z());
}

inline Vector3Dd
cross(const Vector3Dd &a, const Vector3Dd &b) {
    return Vector3Dd(
        a.y() * b.z() - a.z() * b.y(),
        a.z() * b.x() - a.x() * b.z(),
        a.x() * b.y() - a.y() * b.x());
}

inline double
dot(const Vector3Dd &a, const Vector3Dd &b) {
    return a.x() * b.x() + a.y() * b.y() + a.z() * b.z();
}

inline double
norm(const Vector3Dd &a) {
    return java::Math::sqrt(a.x() * a.x() + a.y() * a.y() + a.z() * a.z());
}

// (1 / s) v, or v when s is within epsilon of zero
inline Vector3Dd
inverseScaled(const double s, const Vector3Dd &v, const double epsilon) {
    const double factor = s < -epsilon || s > epsilon ? 1.0 / s : 1.0;
    return Vector3Dd(factor * v.x(), factor * v.y(), factor * v.z());
}

inline double
positionTolerance(const Vector3Dd &p, const double epsilon) {
    return epsilon * (java::Math::abs(p.x()) + java::Math::abs(p.y()) + java::Math::abs(p.z()));
}

inline Vector3Dd
pointInTriangle(const Vector3Dd &v0, const Vector3Dd &v1, const Vector3Dd &v2, const double u, const double v) {
    return Vector3Dd(
        v0.x() + u * (v1.x() - v0.x()) + v * (v2.x() - v0.x()),
        v0.y() + u * (v1.y() - v0.y()) + v * (v2.y() - v0.y()),
        v0.z() + u * (v1.z() - v0.z()) + v * (v2.z() - v0.z()));
}

inline Vector3Dd
pointInQuadrilateral(
    const Vector3Dd &v0,
    const Vector3Dd &v1,
    const Vector3Dd &v2,
    const Vector3Dd &v3,
    const double u,
    const double v)
{
    const double c = u * v;
    const double b = u - c;
    const double d = v - c;
    return Vector3Dd(
        v0.x() + b * (v1.x() - v0.x()) + c * (v2.x() - v0.x()) + d * (v3.x() - v0.x()),
        v0.y() + b * (v1.y() - v0.y()) + c * (v2.y() - v0.y()) + d * (v3.y() - v0.y()),
        v0.z() + b * (v1.z() - v0.z()) + c * (v2.z() - v0.z()) + d * (v3.z() - v0.z()));
}

}

PlanarFace::PlanarFace():
    positionX(),
    positionY(),
    positionZ(),
    normalX(),
    normalY(),
    normalZ(),
    midPointX(),
    midPointY(),
    midPointZ(),
    planeConstant(),
    tolerance(),
    area(),
    jacobianA(),
    jacobianB(),
    jacobianC(),
    numberOfVertices(),
    dominantAxis(),
    jacobianPresent(),
    status(BuildStatus::UNSUPPORTED_VERTEX_COUNT)
{
}

/**
Builds the face of the given three or four positions, in order. The face is
invalid (see getStatus) for any other vertex count or when the polygon is
degenerate (its normal cannot be computed)
*/
PlanarFace::PlanarFace(const int inNumberOfVertices, const Vector3Dd *inPositionsRef):
    PlanarFace()
{
    if ( inNumberOfVertices != 3 && inNumberOfVertices != 4 ) {
        status = BuildStatus::UNSUPPORTED_VERTEX_COUNT;
        return;
    }
    numberOfVertices = inNumberOfVertices;
    for ( int i = 0; i < numberOfVertices; i++ ) {
        positionX[i] = inPositionsRef[i].x();
        positionY[i] = inPositionsRef[i].y();
        positionZ[i] = inPositionsRef[i].z();
    }

    if ( !computeNormal() ) {
        status = BuildStatus::DEGENERATE_NORMAL;
        return;
    }
    computeAreaAndJacobian();
    computeMidPoint();
    planeConstant = -dot(getNormal(), getMidPoint());
    tolerance = computeTolerance();
    dominantAxis = dominantCoordinate(getNormal());
    status = BuildStatus::VALID;
}

/**
Newell's method; false for a degenerate polygon
*/
bool
PlanarFace::computeNormal() {
    double nx = 0.0;
    double ny = 0.0;
    double nz = 0.0;
    const int last = numberOfVertices - 1;
    double currentX = positionX[last] - positionX[0];
    double currentY = positionY[last] - positionY[0];
    double currentZ = positionZ[last] - positionZ[0];
    for ( int i = 0; i < numberOfVertices; i++ ) {
        const double previousX = currentX;
        const double previousY = currentY;
        const double previousZ = currentZ;
        currentX = positionX[i] - positionX[0];
        currentY = positionY[i] - positionY[0];
        currentZ = positionZ[i] - positionZ[0];
        nx += (previousY - currentY) * (previousZ + currentZ);
        ny += (previousZ - currentZ) * (previousX + currentX);
        nz += (previousX - currentX) * (previousY + currentY);
    }

    const Vector3Dd sum(nx, ny, nz);
    const double localNorm = norm(sum);
    if ( localNorm < EPSILON ) {
        return false;
    }
    const Vector3Dd unit = inverseScaled(localNorm, sum, EPSILON);
    normalX = unit.x();
    normalY = unit.y();
    normalZ = unit.z();
    return true;
}

/**
Area and Jacobian J(u, v) = A + B.u + C.v of the mapping from the unit square
(quadrilaterals) or the standard triangle (0, 0), (1, 0), (0, 1). The area of a
quadrilateral is A + (B + C) / 2; B = C = 0 for parallelograms, and the
coefficients are only kept when they are not negligible. Requires the normal
*/
void
PlanarFace::computeAreaAndJacobian() {
    jacobianPresent = false;
    if ( numberOfVertices == 3 ) {
        const Vector3Dd d1 = difference(getPosition(1), getPosition(0));
        const Vector3Dd d2 = difference(getPosition(2), getPosition(1));
        area = 0.5 * norm(cross(d1, d2));
        return;
    }

    const Vector3Dd normal = getNormal();
    const Vector3Dd d1 = difference(getPosition(1), getPosition(0));
    const Vector3Dd d2 = difference(getPosition(2), getPosition(1));
    const Vector3Dd d3 = difference(getPosition(2), getPosition(3));
    const Vector3Dd d4 = difference(getPosition(3), getPosition(0));
    const double a = dot(cross(d1, d4), normal);
    double b = dot(cross(d1, d3), normal);
    double c = dot(cross(d2, d4), normal);

    area = a + 0.5 * (b + c);
    if ( area < 0.0 ) {
        // Normal direction and vertex order are not consistent
        b = -b;
        c = -c;
        area = -area;
    }

    if ( !(java::Math::abs(b) / area < EPSILON && java::Math::abs(c) / area < EPSILON) ) {
        jacobianPresent = true;
        jacobianA = a;
        jacobianB = b;
        jacobianC = c;
    }
}

void
PlanarFace::computeMidPoint() {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    for ( int i = 0; i < numberOfVertices; i++ ) {
        x = x + positionX[i];
        y = y + positionY[i];
        z = z + positionZ[i];
    }
    const Vector3Dd mid = inverseScaled(static_cast<double>(numberOfVertices), Vector3Dd(x, y, z), EPSILON);
    midPointX = mid.x();
    midPointY = mid.y();
    midPointZ = mid.z();
}

/**
A "width" of the plane, for coplanarity tests: the largest distance of a
vertex to the plane plus the vertex's position tolerance
*/
double
PlanarFace::computeTolerance() const {
    const Vector3Dd normal = getNormal();
    double localTolerance = 0.0;
    for ( int i = 0; i < numberOfVertices; i++ ) {
        const Vector3Dd p = getPosition(i);
        const double e = java::Math::abs(dot(normal, p) + planeConstant) + positionTolerance(p, EPSILON);
        if ( e > localTolerance ) {
            localTolerance = e;
        }
    }
    return localTolerance;
}

/**
Index of the largest absolute component; ties go to x, then y. Used to turn
point in polygon tests into 2D problems
*/
int
PlanarFace::dominantCoordinate(const Vector3Dd &vector) {
    const double ax = java::Math::abs(vector.x());
    const double ay = java::Math::abs(vector.y());
    const double az = java::Math::abs(vector.z());
    double indexValue = java::Math::max(ay, az);
    indexValue = java::Math::max(ax, static_cast<double>(indexValue));

    if ( indexValue == ax ) {
        return 0;
    }
    return indexValue == ay ? 1 : 2;
}

double
PlanarFace::clipToUnitInterval(const double x) {
    if ( x < EPSILON ) {
        return EPSILON;
    }
    return x > (1.0 - EPSILON) ? 1.0 - EPSILON : x;
}

/**
Looks for the solution of A.u^2 + B.u + C = 0 in [0, 1]; there must be exactly
one. Returns false when there is no real solution, or both or none are in the
interval (numerical inaccuracy); a best guess is returned then
*/
bool
PlanarFace::solveQuadraticUnitInterval(double A, const double B, const double C, double *xRef) {
    double D = B * B - 4.0 * A * C;
    double x1;
    double x2;

    if ( A < TOLERANCE && A > -TOLERANCE ) {
        // Degenerate case, solve B*x + C = 0
        x1 = -1.0;
        x2 = -C / B;
    } else {
        if ( D < -TOLERANCE * TOLERANCE ) {
            *xRef = -B / (2. * A);
            Logger::reportMessage("Patch", Logger::ERROR, "", java::String::format("Bi-linear->Uniform mapping has negative discriminant D = %g.\nTaking 0 as discriminant and %g as solution.", D, *xRef));
            return false;
        }

        D = D > TOLERANCE * TOLERANCE ? java::Math::sqrt(D) : 0.0;
        A = 1.0 / (2.0 * A);
        x1 = (-B + D) * A;
        x2 = (-B - D) * A;

        if ( x1 > -TOLERANCE && x1 < 1.0 + TOLERANCE ) {
            *xRef = x1;
            // Both in the interval: ambiguous, x1 taken
            return !(x2 > -TOLERANCE && x2 < 1.0 + TOLERANCE);
        }
    }

    if ( x2 > -TOLERANCE && x2 < 1.0 + TOLERANCE ) {
        *xRef = x2;
        return true;
    }

    // May happen due to numerical errors: choose the root closest to [0, 1]
    double d;
    if ( x1 > 1.0 ) {
        d = x1 - 1.0;
    } else {
        d = -x1;
    }
    *xRef = x1;
    if ( x2 > 1.0 ) {
        if ( x2 - 1.0 < d ) {
            *xRef = x2;
        }
    } else {
        if ( 0.0 - x2 < d ) {
            *xRef = x2;
        }
    }

    if ( *xRef < 0.0 ) {
        *xRef = 0.0;
    }
    if ( *xRef > 1.0 ) {
        *xRef = 1.0;
    }
    return false;
}

/**
Position i projected along the dominant axis
*/
void
PlanarFace::projectedPosition(const int i, double *aRef, double *bRef) const {
    switch ( dominantAxis ) {
        case 0:
            *aRef = positionY[i];
            *bRef = positionZ[i];
            break;
        case 1:
            *aRef = positionX[i];
            *bRef = positionZ[i];
            break;
        default:
            *aRef = positionX[i];
            *bRef = positionY[i];
            break;
    }
}

/**
A point projected along the dominant axis
*/
inline void
PlanarFace::projectedPoint(const Vector3Dd &point, double *aRef, double *bRef) const {
    switch ( dominantAxis ) {
        case 0:
            *aRef = point.y();
            *bRef = point.z();
            break;
        case 1:
            *aRef = point.x();
            *bRef = point.z();
            break;
        default:
            *aRef = point.x();
            *bRef = point.y();
            break;
    }
}

bool
PlanarFace::triangleParameters(const Vector3Dd &point, Vector2Dd *uvRef) const {
    double vertices[6];
    for ( int i = 0; i < 3; i++ ) {
        projectedPosition(i, &vertices[2 * i], &vertices[2 * i + 1]);
    }
    double pointA;
    double pointB;
    projectedPoint(point, &pointA, &pointB);
    return PlanarFaceParametrization::triangle(pointA, pointB, vertices, uvRef);
}

bool
PlanarFace::quadrilateralParameters(const Vector3Dd &point, Vector2Dd *uvRef) const {
    double vertices[8];
    for ( int i = 0; i < 4; i++ ) {
        projectedPosition(i, &vertices[2 * i], &vertices[2 * i + 1]);
    }
    double pointA;
    double pointB;
    projectedPoint(point, &pointA, &pointB);
    return PlanarFaceParametrization::quadrilateral(pointA, pointB, vertices, uvRef);
}

bool
PlanarFace::parameters(const Vector3Dd &point, double *uRef, double *vRef) const {
    Vector2Dd uv;
    const bool inside = numberOfVertices == 3 ? triangleParameters(point, &uv) : quadrilateralParameters(point, &uv);
    *uRef = uv.x();
    *vRef = uv.y();
    return inside;
}

Vector3Dd
PlanarFace::pointAt(double u, double v) const {
    if ( numberOfVertices == 3 ) {
        if ( u + v > 1.0 ) {
            u = 1.0 - u;
            v = 1.0 - v;
        }
        return pointInTriangle(getPosition(0), getPosition(1), getPosition(2), static_cast<double>(u), static_cast<double>(v));
    }
    return pointInQuadrilateral(getPosition(0), getPosition(1), getPosition(2), getPosition(3), static_cast<double>(u), static_cast<double>(v));
}

/**
Uniform coordinates are such that the area left of the line of points with
u-coordinate u is u.A and the area under the line with v-coordinate v is v.A
*/
void
PlanarFace::biLinearToUniform(double *uRef, double *vRef) const {
    const double a = jacobianA;
    const double b = jacobianB;
    const double c = jacobianC;
    *uRef = ((a + 0.5 * c) + 0.5 * b * (*uRef)) * (*uRef) / area;
    *vRef = ((a + 0.5 * b) + 0.5 * c * (*vRef)) * (*vRef) / area;
}

void
PlanarFace::uniformToBiLinear(double *uRef, double *vRef) const {
    const double a = jacobianA;
    const double b = jacobianB;
    const double c = jacobianC;
    double A = 0.5 * b / area;
    double B = (a + 0.5 * c) / area;
    double C = -(*uRef);
    solveQuadraticUnitInterval(A, B, C, uRef);

    A = 0.5 * c / area;
    B = (a + 0.5 * b) / area;
    C = -(*vRef);
    solveQuadraticUnitInterval(A, B, C, vRef);
}

Vector3Dd
PlanarFace::uniformPointAt(double u, double v) const {
    if ( jacobianPresent ) {
        uniformToBiLinear(&u, &v);
    }
    return pointAt(u, v);
}

bool
PlanarFace::uniformParameters(const Vector3Dd &point, double *uRef, double *vRef) const {
    const bool inside = parameters(point, uRef, vRef);
    if ( jacobianPresent ) {
        biLinearToUniform(uRef, vRef);
    }
    return inside;
}

bool
PlanarFace::isAtLeastPartlyInFront(const PlanarFace &other) const {
    const Vector3Dd otherNormal = other.getNormal();
    for ( int i = 0; i < numberOfVertices; i++ ) {
        const Vector3Dd p = getPosition(i);
        const double ep = dot(otherNormal, p) + other.planeConstant;
        const double localTolerance = other.tolerance + positionTolerance(p, EPSILON);
        if ( ep > localTolerance ) {
            return true;
        }
    }
    return false;
}

bool
PlanarFace::facing(const PlanarFace &other) const {
    return isAtLeastPartlyInFront(other) && other.isAtLeastPartlyInFront(*this);
}

double
PlanarFace::planeDistance(const Vector3Dd &point) const {
    return normalX * point.x() + normalY * point.y() + normalZ * point.z() + planeConstant;
}

PlanarFace::Side
PlanarFace::sideFacing(const Vector3Dd &direction, double *normalDotDirectionRef) const {
    const double d = normalX * direction.x() + normalY * direction.y() + normalZ * direction.z();
    *normalDotDirectionRef = d;
    if ( d > EPSILON ) {
        return Side::BACK;
    }
    if ( d < -EPSILON ) {
        return Side::FRONT;
    }
    return Side::PARALLEL;
}

double
PlanarFace::planeHitParameter(const Vector3Dd &origin, const double normalDotDirection) const {
    return -(normalX * origin.x() + normalY * origin.y() + normalZ * origin.z() + planeConstant) / normalDotDirection;
}

bool
PlanarFace::rayHit(
    const Vector3Dd &origin,
    const Vector3Dd &direction,
    const bool acceptFront,
    const bool acceptBack,
    const double minimumDistance,
    const double maximumDistance,
    RayHit *hitRef) const
{
    double normalDotDirection;
    const Side side = sideFacing(direction, &normalDotDirection);
    if ( side == Side::PARALLEL
         || (side == Side::FRONT && !acceptFront)
         || (side == Side::BACK && !acceptBack) ) {
        return false;
    }
    const double distance = planeHitParameter(origin, normalDotDirection);
    if ( distance > maximumDistance || distance < minimumDistance ) {
        return false;
    }
    const double pointX = origin.x() + distance * direction.x();
    const double pointY = origin.y() + distance * direction.y();
    const double pointZ = origin.z() + distance * direction.z();
    hitRef->setSide(side);
    hitRef->setDistance(distance);
    hitRef->setPoint(pointX, pointY, pointZ);
    double u;
    double v;
    const bool inside = parameters(Vector3Dd(pointX, pointY, pointZ), &u, &v);
    hitRef->setParameters(u, v);
    return inside;
}
