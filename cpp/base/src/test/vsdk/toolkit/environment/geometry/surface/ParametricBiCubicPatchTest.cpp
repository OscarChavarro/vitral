#include <cmath>
#include <cstdio>
#include <string>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/curve/ParametricCurve.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/surface/ParametricBiCubicPatch.h"
#include "vsdk/toolkit/environment/geometry/surface/QuadMesh.h"

/*
Exercises the ray intersection of bicubic patches. C++ counterpart of the
intersection tests of Java's `ParametricBiCubicPatchTest`.
*/
namespace {

const double EPS = 1.0e-9;

Vector3Dd evaluate(ParametricBiCubicPatch& patch, double s, double t)
{
    Vector3Dd p;
    patch.evaluate(p, s, t);
    return p;
}

void buildPlanarBezierPatch(ParametricBiCubicPatch& patch)
{
    Vector3Dd points[4][4];
    for ( int i = 0; i < 4; i++ ) {
        for ( int j = 0; j < 4; j++ ) {
            points[i][j] = Vector3Dd(i / 3.0, j / 3.0, 0);
        }
    }
    patch.buildBezierPatch(points);
}

void buildDomeNet(Vector3Dd points[4][4])
{
    for ( int i = 0; i < 4; i++ ) {
        for ( int j = 0; j < 4; j++ ) {
            bool inner = (i == 1 || i == 2) && (j == 1 || j == 2);
            points[i][j] = Vector3Dd(
                i / 3.0 + 0.1 * std::sin((double)j), j / 3.0, inner ? 1.2 : 0.2 * i);
        }
    }
}

void addContourPoint(ParametricCurve* contour, const Vector3Dd& a,
                     const Vector3Dd& b, const Vector3Dd& c)
{
    java::ArrayList<Vector3Dd> pointParameters;
    pointParameters.add(a);
    pointParameters.add(b);
    pointParameters.add(c);
    contour->addPoint(pointParameters, ParametricCurve::HERMITE);
}

/**
@return the contour of the patch created by the scene editor, owned by the
caller (the patch references it)
*/
ParametricCurve* buildEditorContour()
{
    ParametricCurve* contour = new ParametricCurve();

    addContourPoint(contour, Vector3Dd(0, 0, 0), Vector3Dd(0, -1, 0), Vector3Dd(1, 0, 0));
    addContourPoint(contour, Vector3Dd(1, 0, 0), Vector3Dd(1, 0, 0), Vector3Dd(0, 1, 0));
    addContourPoint(contour, Vector3Dd(1, 1, 0.4), Vector3Dd(0, 1, 0), Vector3Dd(-1, 0, 0));
    addContourPoint(contour, Vector3Dd(0, 1, 0), Vector3Dd(-1, 0, 0), Vector3Dd(0, -1, 0));
    java::ArrayList<Vector3Dd> firstPoint = contour->getPointVector(0);
    contour->addPoint(firstPoint, ParametricCurve::HERMITE);
    return contour;
}

}

TEST(ParametricBiCubicPatchTest, RayHittingThePlanarPatchInteriorReportsExactHitData) {
    // 1. Arrange
    ParametricBiCubicPatch patch;
    buildPlanarBezierPatch(patch);
    Ray ray(Vector3Dd(0.3, 0.6, 5), Vector3Dd(0, 0, -1));
    RayHit hit;

    // Action
    bool intersects = patch.doIntersectionFirstHit(ray, &hit);

    // Assert
    ASSERT_TRUE(intersects);
    EXPECT_NEAR(hit.getHitDistance(), 5.0, EPS);
    EXPECT_LT(hit.getPoint().subtract(Vector3Dd(0.3, 0.6, 0)).length(), EPS);
    EXPECT_NEAR(hit.getNormal().z(), 1.0, EPS);
    EXPECT_NEAR(hit.getU(), 0.3, EPS);
    EXPECT_NEAR(hit.getV(), 0.6, EPS);
    EXPECT_NEAR(hit.getTangent().x(), 1.0, EPS);
}

TEST(ParametricBiCubicPatchTest, RayMissingOrPointingAwayFromThePlanarPatchReportsNoHit) {
    // 1. Arrange
    ParametricBiCubicPatch patch;
    buildPlanarBezierPatch(patch);
    Ray outside(Vector3Dd(1.5, 0.5, 5), Vector3Dd(0, 0, -1));
    Ray away(Vector3Dd(0.5, 0.5, 5), Vector3Dd(0, 0, 1));
    Ray parallel(Vector3Dd(-1, 0.5, 1), Vector3Dd(1, 0, 0));
    RayHit hit;

    // Action
    const bool intersects1 = patch.doIntersectionFirstHit(outside, &hit);
    const bool intersects2 = patch.doIntersectionFirstHit(away, &hit);
    const bool intersects3 = patch.doIntersectionFirstHit(parallel, &hit);
    Ray* intersectionFirstHit = patch.doIntersectionFirstHit(outside);

    // Assert
    EXPECT_FALSE(intersects1);
    EXPECT_FALSE(intersects2);
    EXPECT_FALSE(intersects3);
    EXPECT_EQ(intersectionFirstHit, nullptr);
}

TEST(ParametricBiCubicPatchTest, BezierPatchReturnsItsControlPointsAsBezierNet) {
    // 1. Arrange
    Vector3Dd points[4][4];
    buildDomeNet(points);
    ParametricBiCubicPatch patch;

    // Action
    patch.buildBezierPatch(points);

    // Assert
    for ( int i = 0; i < 4; i++ ) {
        for ( int j = 0; j < 4; j++ ) {
            Vector3Dd controlPoint;
            ASSERT_TRUE(patch.getBezierControlPoint(i, j, controlPoint));
            EXPECT_LT(controlPoint.subtract(points[i][j]).length(), EPS);
        }
    }
}

TEST(ParametricBiCubicPatchTest, RaysAimedAtSurfacePointsOfCurvedPatchesHitTheSurface) {
    // 1. Arrange
    Vector3Dd domeNet[4][4];
    buildDomeNet(domeNet);
    ParametricBiCubicPatch dome;
    dome.buildBezierPatch(domeNet);
    ParametricCurve* contour = buildEditorContour();
    ParametricBiCubicPatch ferguson;
    ferguson.buildFergusonPatch(contour);
    ParametricBiCubicPatch* patches[] = { &dome, &ferguson };
    Vector3Dd eyes[] = {
        Vector3Dd(0.3, -0.2, 4), Vector3Dd(-3, 2, 1.5), Vector3Dd(2, 3, -2)
    };

    // Action / Assert
    for ( int k = 0; k < 2; k++ ) {
        ParametricBiCubicPatch& patch = *patches[k];
        for ( int e = 0; e < 3; e++ ) {
            const Vector3Dd& eye = eyes[e];
            for ( int a = 1; a < 10; a++ ) {
                for ( int b = 1; b < 10; b++ ) {
                    Vector3Dd target = evaluate(patch, a / 10.0, b / 10.0);
                    Vector3Dd direction = target.subtract(eye).normalized();
                    double targetDistance = target.subtract(eye).length();
                    RayHit hit;

                    bool intersects = patch.doIntersectionFirstHit(
                        Ray(eye, direction), &hit);

                    // The nearest hit is on the surface, not
                    // beyond the aimed point, and its (u, v) are coherent
                    ASSERT_TRUE(intersects);
                    EXPECT_LE(hit.getHitDistance(), targetDistance + 1.0e-6);
                    Vector3Dd onSurface = evaluate(patch, hit.getU(), hit.getV());
                    EXPECT_LT(onSurface.subtract(hit.getPoint()).length(), 1.0e-6);
                    EXPECT_LE(hit.getNormal().dotProduct(direction), 0.0);
                }
            }
        }
    }
    delete contour;
}

TEST(ParametricBiCubicPatchTest, RayLeavingFromTheSurfaceDoesNotHitItself) {
    // 1. Arrange
    // Shadow rays as built by LightingShader, with an origin
    // offset of VSDK.EPSILON along the light direction
    Vector3Dd domeNet[4][4];
    buildDomeNet(domeNet);
    ParametricBiCubicPatch dome;
    dome.buildBezierPatch(domeNet);
    Vector3Dd lightDirection = Vector3Dd(-0.1, 0.05, 1).normalized();

    // Action / Assert
    for ( int a = 0; a <= 20; a++ ) {
        for ( int b = 0; b <= 20; b++ ) {
            Vector3Dd p = evaluate(dome, a / 20.0, b / 20.0);
            Vector3Dd origin = p.add(lightDirection.multiply(1.0e-6));
            RayHit hit(RayHit::DETAIL_NONE, false);

            bool intersects = dome.doIntersectionFirstHit(
                Ray(origin, lightDirection), &hit);

            EXPECT_FALSE(intersects) << "self hit from (" << a << ", " << b
                << ") at distance " << hit.getHitDistance();
        }
    }
}

TEST(ParametricBiCubicPatchTest, MinMaxOfFergusonPatchContainsTheSampledSurface) {
    // 1. Arrange
    ParametricCurve* contour = buildEditorContour();
    ParametricBiCubicPatch patch;
    patch.buildFergusonPatch(contour);

    double* minMax = patch.getMinMax();

    // Action / Assert
    for ( int a = 0; a <= 20; a++ ) {
        for ( int b = 0; b <= 20; b++ ) {
            Vector3Dd p = evaluate(patch, a / 20.0, b / 20.0);
            EXPECT_GE(p.x(), minMax[0] - EPS);
            EXPECT_LE(p.x(), minMax[3] + EPS);
            EXPECT_GE(p.y(), minMax[1] - EPS);
            EXPECT_LE(p.y(), minMax[4] + EPS);
            EXPECT_GE(p.z(), minMax[2] - EPS);
            EXPECT_LE(p.z(), minMax[5] + EPS);
        }
    }
    delete[] minMax;
    delete contour;
}

TEST(ParametricBiCubicPatchTest, given_planarBilinearBezierMesh_when_evaluated_then_matchesTheTypeScriptPort) {
    // 1. Arrange
    ParametricBiCubicPatch patch;
    buildPlanarBezierPatch(patch);

    // Action
    const Vector3Dd position = evaluate(patch, 0.5, 0.5);
    const Vector3Dd tangent = patch.evaluateTangent(0.5, 0.5);
    const Vector3Dd binormal = patch.evaluateBinormal(0.5, 0.5);
    const Vector3Dd normal = patch.evaluateNormal(0.5, 0.5);

    // Assert
    EXPECT_NEAR(0.5, position.x(), EPS);
    EXPECT_NEAR(0.5, position.y(), EPS);
    EXPECT_NEAR(0.0, position.z(), EPS);
    EXPECT_NEAR(1.0, tangent.x(), EPS);
    EXPECT_NEAR(1.0, binormal.y(), EPS);
    EXPECT_NEAR(1.0, normal.z(), EPS);
}

TEST(ParametricBiCubicPatchTest, given_fergusonPatch_when_evaluatedAtItsCorners_then_givesTheContourPoints) {
    // 1. Arrange
    // The patch created by the scene editor
    ParametricCurve* contour = buildEditorContour();
    ParametricBiCubicPatch patch;
    patch.buildFergusonPatch(contour);

    // Action
    const Vector3Dd p00 = evaluate(patch, 0, 0);
    const Vector3Dd p10 = evaluate(patch, 1, 0);
    const Vector3Dd p11 = evaluate(patch, 1, 1);
    const Vector3Dd p01 = evaluate(patch, 0, 1);

    // Assert
    EXPECT_LT(p00.subtract(Vector3Dd(0, 0, 0)).length(), EPS);
    EXPECT_LT(p10.subtract(Vector3Dd(1, 0, 0)).length(), EPS);
    EXPECT_LT(p11.subtract(Vector3Dd(1, 1, 0.4)).length(), EPS);
    EXPECT_LT(p01.subtract(Vector3Dd(0, 1, 0)).length(), EPS);
    delete contour;
}

TEST(ParametricBiCubicPatchTest, given_curvedPatch_when_derivativesAreEvaluated_then_matchFiniteDifferences) {
    // 1. Arrange
    ParametricCurve* contour = buildEditorContour();
    ParametricBiCubicPatch patch;
    patch.buildFergusonPatch(contour);
    const double h = 1.0e-6;

    for ( double s = 0.1; s < 1; s += 0.2 ) {
        for ( double t = 0.1; t < 1; t += 0.2 ) {
            // Action
            const Vector3Dd tangent = patch.evaluateTangent(s, t);
            const Vector3Dd binormal = patch.evaluateBinormal(s, t);
            const Vector3Dd normal = patch.evaluateNormal(s, t);

            // Assert
            const Vector3Dd ds = evaluate(patch, s + h, t).subtract(evaluate(patch, s - h, t)).multiply(0.5/h);
            const Vector3Dd dt = evaluate(patch, s, t + h).subtract(evaluate(patch, s, t - h)).multiply(0.5/h);
            EXPECT_LT(tangent.subtract(ds.normalized()).length(), 1.0e-6);
            EXPECT_LT(binormal.subtract(dt.normalized()).length(), 1.0e-6);
            EXPECT_LT(normal.subtract(ds.crossProduct(dt).normalized()).length(), 1.0e-6);
        }
    }
    delete contour;
}

TEST(ParametricBiCubicPatchTest, given_aPatch_when_exportedToQuadMesh_then_itsVerticesAreOnThePatch) {
    // 1. Arrange
    ParametricCurve* contour = buildEditorContour();
    ParametricBiCubicPatch patch;
    patch.buildFergusonPatch(contour);
    patch.setApproximationSteps(4);

    // Action
    QuadMesh* mesh = patch.exportToQuadMesh();

    // Assert
    ASSERT_NE(nullptr, mesh);
    const java::ArrayList<double>& positions = mesh->getVertexPositions();
    ASSERT_EQ(3*25, positions.size());
    EXPECT_EQ(16, mesh->getNumQuads());
    for ( int i = 0; i <= 4; i++ ) {
        for ( int j = 0; j <= 4; j++ ) {
            const int k = 3*(5*i + j);
            const Vector3Dd vertex(positions.get(k), positions.get(k+1), positions.get(k+2));
            EXPECT_LT(vertex.subtract(evaluate(patch, i/4.0, j/4.0)).length(), EPS);
        }
    }
    delete mesh;
    delete contour;
}

TEST(ParametricBiCubicPatchTest, given_aPatchNotBuilt_when_queried_then_hasNoHitsNorControlPoints) {
    // 1. Arrange
    ParametricBiCubicPatch patch;
    const Ray ray(Vector3Dd(0, 0, 1), Vector3Dd(0, 0, -1));
    RayHit hitData;
    Vector3Dd controlPoint;

    // Action
    Ray* hit = patch.doIntersectionFirstHit(ray);
    const bool isHit = patch.doIntersectionFirstHit(ray, &hitData);
    const bool hasControlPoint = patch.getBezierControlPoint(0, 0, controlPoint);

    // Assert
    EXPECT_EQ(nullptr, hit);
    EXPECT_FALSE(isHit);
    EXPECT_FALSE(hasControlPoint);
}

TEST(ParametricBiCubicPatchTest, given_aPatch_when_itsMatricesArePrinted_then_eachRowHasTheControlPoints) {
    // 1. Arrange
    ParametricBiCubicPatch patch;
    buildPlanarBezierPatch(patch);

    // Action
    testing::internal::CaptureStdout();
    patch.printGeometryMatrices();
    std::fflush(stdout);
    const std::string text = testing::internal::GetCapturedStdout();

    // Assert
    EXPECT_NE(std::string::npos, text.find(
        "[ <0.33, 0.00, 0.00> | <0.33, 0.33, 0.00> | <0.33, 0.67, 0.00> | <0.33, 1.00, 0.00> ]\n"));
    EXPECT_NE(std::string::npos, text.find(
        "[ <1.00, 0.00, 0.00> | <1.00, 0.33, 0.00> | <1.00, 0.67, 0.00> | <1.00, 1.00, 0.00> ]\n"));
}

TEST(ParametricBiCubicPatchTest, given_aRay_when_onlyTheDetailIsAsked_then_itIsTheOneOfTheHit) {
    // 1. Arrange
    ParametricBiCubicPatch patch;
    buildPlanarBezierPatch(patch);
    const Ray ray(Vector3Dd(0.3, 0.6, 2), Vector3Dd(0, 0, -1));
    const Ray missing(Vector3Dd(3, 0.6, 2), Vector3Dd(0, 0, -1));
    RayHit detail(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);
    RayHit missingDetail(RayHit::DETAIL_POINT, false);
    RayHit distance(RayHit::DETAIL_NONE, false);

    // Action
    patch.doExtraInformation(ray, 2, &detail);
    patch.doExtraInformation(missing, 2, &missingDetail);
    const bool isHit = patch.doIntersectionFirstHit(ray, &distance);
    Ray* hit = patch.doIntersectionFirstHit(ray);
    Ray* noHit = patch.doIntersectionFirstHit(missing);

    // Assert
    EXPECT_LT(detail.getPoint().subtract(Vector3Dd(0.3, 0.6, 0)).length(), 1e-6);
    EXPECT_NEAR(1, std::fabs(detail.getNormal().z()), 1e-6);
    // Without a hit, the point of the ray
    EXPECT_LT(missingDetail.getPoint().subtract(Vector3Dd(3, 0.6, 0)).length(), EPS);
    EXPECT_TRUE(isHit);
    EXPECT_NEAR(2, distance.getHitDistance(), 1e-6);
    ASSERT_NE(nullptr, hit);
    EXPECT_NEAR(2, hit->getT(), 1e-6);
    EXPECT_EQ(nullptr, noHit);
    delete hit;
}
