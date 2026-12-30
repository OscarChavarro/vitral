#include <cmath>
#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"

#include "support/GeometryDifference.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/volume/PolynomialSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBody.h"

static void
addTerm(PolynomialSurface &surface, double coefficient, int x, int y, int z)
{
    surface.getCoefficients()[PolynomialSurface::getTermIndex(surface.getOrder(), x, y, z)] +=
        coefficient;
}

/** (|p|^2 + R^2 - r^2)^2 - 4 R^2 (x^2 + y^2) */
static PolynomialSurface *
createTorus(double major, double minor, bool sturm)
{
    PolynomialSurface *torus = new PolynomialSurface(4, sturm);
    const double k = major * major - minor * minor;
    addTerm(*torus, 1.0, 4, 0, 0);
    addTerm(*torus, 1.0, 0, 4, 0);
    addTerm(*torus, 1.0, 0, 0, 4);
    addTerm(*torus, 2.0, 2, 2, 0);
    addTerm(*torus, 2.0, 2, 0, 2);
    addTerm(*torus, 2.0, 0, 2, 2);
    addTerm(*torus, 2.0 * k - 4.0 * major * major, 2, 0, 0);
    addTerm(*torus, 2.0 * k - 4.0 * major * major, 0, 2, 0);
    addTerm(*torus, 2.0 * k, 0, 0, 2);
    addTerm(*torus, k * k, 0, 0, 0);
    return torus;
}

/** x^n + y^n + z^n - 1 for an even n, around a center */
static PolynomialSurface *
createRoundedCube(int order, int exponent, double cx, double cy, double cz)
{
    PolynomialSurface *cube = new PolynomialSurface(order, true);
    const double center[3] = {cx, cy, cz};
    for (int axis = 0; axis < 3; axis++) {
        double coefficient = 1.0;
        for (int k = exponent; k >= 0; k--) {
            addTerm(*cube, coefficient, axis == 0 ? k : 0, axis == 1 ? k : 0, axis == 2 ? k : 0);
            coefficient *= -center[axis] * k / (exponent - k + 1);
        }
    }
    addTerm(*cube, -1.0, 0, 0, 0);
    return cube;
}

/** Every term, with coefficients that do not follow any pattern */
static PolynomialSurface *
createDense(int order)
{
    PolynomialSurface *surface = new PolynomialSurface(order, true);
    for (int i = 0; i < PolynomialSurface::getTermCount(order); i++) {
        surface->getCoefficients()[i] = std::sin(1.7 * i * i + 0.3 * i + order);
    }
    return surface;
}

TEST(VulkanPolynomialSurfaceTest, Quadrics)
{
    PolynomialSurface *ellipsoid = new PolynomialSurface(2, false);
    addTerm(*ellipsoid, 1.0, 2, 0, 0);
    addTerm(*ellipsoid, 2.0, 0, 2, 0);
    addTerm(*ellipsoid, 0.7, 0, 0, 2);
    addTerm(*ellipsoid, 0.3, 1, 1, 0);
    addTerm(*ellipsoid, -1.0, 0, 0, 0);
    GeometryDifference::check("Polynomial ellipsoid", ellipsoid, 0);
    PolynomialSurface *paraboloid = new PolynomialSurface(2, false);
    addTerm(*paraboloid, 1.0, 2, 0, 0);
    addTerm(*paraboloid, 1.0, 0, 2, 0);
    addTerm(*paraboloid, -1.0, 0, 0, 1);
    GeometryDifference::check("Polynomial paraboloid", paraboloid, 0);
}

TEST(VulkanPolynomialSurfaceTest, MonkeySaddle)
{
    PolynomialSurface *saddle = new PolynomialSurface(3, false);
    addTerm(*saddle, 1.0, 0, 0, 1);
    addTerm(*saddle, -1.0, 3, 0, 0);
    addTerm(*saddle, 3.0, 1, 2, 0);
    GeometryDifference::check("Monkey saddle", saddle, 0);
}

TEST(VulkanPolynomialSurfaceTest, Quartics)
{
    GeometryDifference::check("Quartic torus with Sturm", createTorus(1.2, 0.4, true), 0);
    GeometryDifference::check("Quartic torus", createTorus(1.2, 0.4, false), 0);
    GeometryDifference::check("Thin quartic torus", createTorus(1.0, 0.05, true), 0);
    GeometryDifference::check("Quartic off center", createRoundedCube(4, 4, 0.8, -0.7, 0.9), 0);
}

TEST(VulkanPolynomialSurfaceTest, HigherDegrees)
{
    GeometryDifference::check("Sextic", createRoundedCube(6, 6, 0.0, 0.0, 0.0), 0);
    GeometryDifference::check("Sextic off center", createRoundedCube(6, 6, 0.6, -0.5, 0.3), 0);
    GeometryDifference::check(
        "Quartic with the order of a septic", createRoundedCube(7, 4, 0.0, 0.0, 0.0), 0);
}

TEST(VulkanPolynomialSurfaceTest, EveryTermOfEveryDegree)
{
    const char *names[] = {"Dense quadric", "Dense cubic", "Dense quartic", "Dense quintic",
        "Dense sextic", "Dense septic"};
    for (int order = 2; order <= 7; order++) {
        GeometryDifference::check(names[order - 2], createDense(order), 0);
    }
}

TEST(VulkanPolynomialSurfaceTest, InsideConstructiveSolids)
{
    const CsgBodyEvaluator evaluators[] = {
        CsgBodyEvaluator::ROTH, CsgBodyEvaluator::CROSSING_MEMBERSHIP};
    for (int e = 0; e < 2; e++) {
        CsgBody *body = new CsgBody(CsgOperation::DIFFERENCE, evaluators[e]);
        SimpleBody *sphere = new SimpleBody();
        sphere->setGeometry(new Sphere(1.3));
        body->addLeaf(0, sphere);
        SimpleBody *torus = new SimpleBody();
        torus->setGeometry(createTorus(1.2, 0.4, true));
        const Matrix4x4d forward = Matrix4x4d().translation(0.1, 0.0, 0.3)
            .multiply(Matrix4x4d().axisRotation(0.4, 0.0, 0.6, 0.8));
        torus->setAffinePlacement(forward, forward.inverse());
        body->addLeaf(0, torus);
        GeometryDifference::checkBody("Sphere without a quartic torus", body, 0, 0.02);
    }
}
