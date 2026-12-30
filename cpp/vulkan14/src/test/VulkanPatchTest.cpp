#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"

#include "support/GeometryDifference.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/ParametricBiCubicPatch.h"
#include "vsdk/toolkit/environment/geometry/surface/SubdividedBezierPatch.h"

static const int FLAGS = GeometryDifference::SURFACE;

/** A waving sheet around `center` */
static void
createSheet(const Vector3Dd &center, double height, Vector3Dd (&outNet)[4][4])
{
    const double heights[4][4] = {{0.0, 0.14, 0.18, 0.08}, {0.29, 0.95, -0.1, -0.28},
        {-0.1, -0.37, -0.96, -0.07}, {-0.48, -0.14, 0.3, 0.52}};
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            outNet[i][j] = center.add(
                Vector3Dd(0.8 * i - 1.2, 0.9 * j - 1.35 + 0.1 * i, height * heights[i][j]));
        }
    }
}

/** A quarter of a dome of radius 1.4, with one side collapsed to its pole */
static void
createDome(Vector3Dd (&outNet)[4][4])
{
    const double k = 0.5522847498;
    const double radii[4] = {0.0, 1.4 * k, 1.4, 1.4};
    const double heights[4] = {1.4, 1.4, 1.4 * k, 0.0};
    for (int i = 0; i < 4; i++) {
        const double r = radii[i];
        outNet[i][0] = Vector3Dd(r, 0.0, heights[i]);
        outNet[i][1] = Vector3Dd(r, r * k, heights[i]);
        outNet[i][2] = Vector3Dd(r * k, r, heights[i]);
        outNet[i][3] = Vector3Dd(0.0, r, heights[i]);
    }
}

static void
checkSubdivided(const char *name, BezierPatchSubdivision subdivision, int uSteps, int vSteps,
    double flatness, const Vector3Dd (&net)[4][4])
{
    // The class gives neither tangents nor texture coordinates: both are zero
    GeometryDifference::check(
        name, new SubdividedBezierPatch(subdivision, uSteps, vSteps, flatness, net), FLAGS);
}

TEST(VulkanPatchTest, SubdividedGrids)
{
    Vector3Dd sheet[4][4];
    Vector3Dd dome[4][4];
    createSheet(Vector3Dd(0.0, 0.0, 0.0), 1.0, sheet);
    createDome(dome);
    checkSubdivided("Patch grid", BezierPatchSubdivision::PrecomputedGrid, 10, 10, 0.1, dome);
    checkSubdivided("Patch grid 7x3", BezierPatchSubdivision::PrecomputedGrid, 7, 3, 0.1, sheet);
    checkSubdivided("Patch uniform", BezierPatchSubdivision::UniformGrid, 5, 6, 0.1, sheet);
    checkSubdivided("Patch uniform 1x1", BezierPatchSubdivision::UniformGrid, 1, 1, 0.1, sheet);
}

TEST(VulkanPatchTest, SubdividedSmoothGrids)
{
    Vector3Dd sheet[4][4];
    Vector3Dd dome[4][4];
    createSheet(Vector3Dd(3.0, -2.0, 1.0), 1.0, sheet);
    createDome(dome);
    checkSubdivided("Patch smooth", BezierPatchSubdivision::SmoothGrid, 8, 8, 0.1, sheet);
    checkSubdivided("Patch smooth dome", BezierPatchSubdivision::SmoothGrid, 6, 9, 0.1, dome);
}

TEST(VulkanPatchTest, SubdividedAdaptive)
{
    Vector3Dd sheet[4][4];
    Vector3Dd dome[4][4];
    createSheet(Vector3Dd(0.0, 0.0, 0.0), 1.0, sheet);
    createDome(dome);
    checkSubdivided("Patch tree", BezierPatchSubdivision::AdaptiveTree, 3, 3, 0.0, sheet);
    checkSubdivided("Patch tree flat", BezierPatchSubdivision::AdaptiveTree, 5, 5, 0.03, dome);
    checkSubdivided("Patch tree 4x2", BezierPatchSubdivision::AdaptiveTree, 4, 2, 0.02, sheet);
    checkSubdivided("Patch adaptive", BezierPatchSubdivision::Adaptive, 4, 4, 0.05, sheet);
    checkSubdivided("Patch adaptive 2x4", BezierPatchSubdivision::Adaptive, 2, 4, 0.05, dome);
}

static void
checkBicubic(const char *name, const Vector3Dd (&net)[4][4])
{
    ParametricBiCubicPatch *patch = new ParametricBiCubicPatch();
    patch->buildBezierPatch(net);
    GeometryDifference::check(name, patch, FLAGS);
}

TEST(VulkanPatchTest, Bicubic)
{
    Vector3Dd net[4][4];
    createSheet(Vector3Dd(0.0, 0.0, 0.0), 1.0, net);
    checkBicubic("Bicubic patch", net);
    createSheet(Vector3Dd(0.8, -0.6, 0.5), 3.0, net);
    checkBicubic("Bicubic patch, steep and off center", net);
    createSheet(Vector3Dd(0.0, 0.0, 0.0), 0.0, net);
    checkBicubic("Bicubic patch, flat", net);
}

TEST(VulkanPatchTest, BicubicWithCollapsedSide)
{
    Vector3Dd net[4][4];
    createDome(net);
    checkBicubic("Bicubic dome", net);
}
