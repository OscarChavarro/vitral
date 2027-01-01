#include <math.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/NurbsTestDirection.h"
#include "vsdk/toolkit/environment/geometry/curve/Curve.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/CurveSampler.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsCurve.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/GeometryCalligraphicExporter.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic3DBuffer.h"

// Half of a circle of radius 1
/// OWN (return): new object; the caller deletes it.
static NurbsCurve* createHalfCircle()
{
    const double xs[5] = {1, 1, 0, -1, -1};
    const double ys[5] = {0, 1, 1, 1, 0};
    RangedArray<Vector3Dd> poles(1, 5);
    RangedArray<double> weights(1, 5);
    for ( int i = 0; i < 5; i++ ) {
        poles.setValue(i + 1, Vector3Dd(xs[i], ys[i], 0));
        weights.setValue(i + 1, i % 2 == 1 ? sqrt(0.5) : 1.0);
    }
    const NurbsTestDirection direction = {2, 3, {0, 1, 2}, {3, 2, 3}, FALSE};
    return new NurbsCurve(poles, weights, direction.getKnots(), direction.getMultiplicities(), 2);
}

TEST(CurveSamplerTest, TheSegmentsFollowACircle) {
    const double deflections[3] = {1e-2, 1e-3, 1e-4};
    for ( int d = 0; d < 3; d++ ) {
        // 1. Arrange
        /// OWN: deleted in this function.
        NurbsCurve* circle = createHalfCircle();
        CurveSampler sampler(*circle, 1.0, deflections[d]);

        // Action
        sampler.divide(0.0, 2.0, ArrayList<double>());
        const ArrayList<Vector3Dd>& points = sampler.getPoints();

        // Assert
        ASSERT_GT(points.size(), 2);
        EXPECT_EQ(sampler.getParameters().get(0), 0.0);
        EXPECT_EQ(sampler.getParameters().get(points.size() - 1), 2.0);
        for ( long i = 0; i + 1 < points.size(); i++ ) {
            EXPECT_LT(sampler.getParameters().get(i), sampler.getParameters().get(i + 1));
            EXPECT_LE(1.0 - points.get(i).add(points.get(i + 1)).multiply(0.5).length(), 1.01 * deflections[d]);
        }
        EXPECT_LT(points.size(), 3.0 / sqrt(deflections[d]));
        delete circle;
    }
}

TEST(CurveSamplerTest, TheAngleDividesWhenTheDistanceDoesNot) {
    // 1. Arrange
    /// OWN: deleted in this function.
    NurbsCurve* circle = createHalfCircle();
    CurveSampler sampler(*circle, 0.1, 10.0);

    // Action
    sampler.divide(0.0, 2.0, ArrayList<double>());
    const ArrayList<Vector3Dd>& points = sampler.getPoints();

    // Assert
    for ( long i = 0; i + 1 < points.size(); i++ ) {
        EXPECT_LE(acos(Math::min(1.0, points.get(i).dotProduct(points.get(i + 1)))), 0.11);
    }
    delete circle;
}

TEST(CurveSamplerTest, APolylineHasOnlyItsCorners) {
    // 1. Arrange
    SampleNurbsCurve polyline(NURBS_DIRECTIONS[0], FALSE);
    Vector3Dd ends[2];

    // Action
    /// OWN: deleted in this function.
    Calligraphic3DBuffer* lines = polyline.exportToCalligraphic3DBuffer();

    // Assert
    ASSERT_EQ(3, lines->getNumLines());
    lines->get3DLine(1, ends);
    EXPECT_EQ(ends[0].distance(polyline.getPole(2)), 0.0);
    EXPECT_EQ(ends[1].distance(polyline.getPole(3)), 0.0);
    delete lines;
}

TEST(CurveSamplerTest, AllTheCurvesGiveAContinuousLine) {
    for ( int d = 0; d < NUMBER_OF_NURBS_DIRECTIONS; d++ ) {
        // 1. Arrange
        SampleNurbsCurve curve(NURBS_DIRECTIONS[d], TRUE);
        /// BORROW: address of `curve`; never deleted here.
        Curve* baseRef = &curve;
        Vector3Dd ends[2];
        Vector3Dd last;

        // Action
        /// OWN: deleted in this function.
        Calligraphic3DBuffer* lines = GeometryCalligraphicExporter::exportToCalligraphic3DBuffer(baseRef);

        // Assert
        EXPECT_TRUE(curve.instanceOf(Curve::CLASS));
        ASSERT_NE(NULL, lines);
        ASSERT_GT(lines->getNumLines(), 0);
        lines->get3DLine(0, ends);
        EXPECT_LT(ends[0].distance(curve.evaluatePoint(curve.getFirstParameter())), 1e-12);
        last = ends[1];
        for ( int i = 1; i < lines->getNumLines(); i++ ) {
            lines->get3DLine(i, ends);
            EXPECT_EQ(ends[0].distance(last), 0.0);
            last = ends[1];
        }
        EXPECT_LT(last.distance(curve.evaluatePoint(curve.getLastParameter())), 1e-12);
        EXPECT_LT(lines->getNumLines(), 400);
        delete lines;
    }
}

VITRAL_TEST_MAIN()
