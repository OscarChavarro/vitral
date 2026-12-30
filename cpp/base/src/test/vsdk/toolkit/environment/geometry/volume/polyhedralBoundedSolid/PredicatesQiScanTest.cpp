#include <cmath>
#include <gtest/gtest.h>
#include "java/lang/Math.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/SimpleTestGeometryLibrary.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidPredicates.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

/*
Validates the robust `PolyhedralBoundedSolidPredicates::quantitativeInvisibility`
against an independent ray-march of the APPE1967 featured object (the union of
12 axis-aligned boxes). The march is a sampling oracle, so at a near-tangent
line of sight it cannot tell a measure-zero graze from a real thin occluder;
those cases are ambiguous (either visible or hidden is acceptable). The test
therefore measures the maximal depth inside the solid along each line of sight
and only flags a disagreement when the depth is unambiguous: clearly
substantial (a real occluder, QI must be > 0) or clearly near zero (a tangent,
QI must be 0). The band in between is skipped.
C++ counterpart of Java's `PredicatesQiScanTest`.
*/
namespace {

const double BOXES[12][6] = {
    {0.5, 0.1, 0.1, 0.5, 0.1, 0.1}, {0.5, 0.9, 0.1, 0.5, 0.1, 0.1},
    {0.1, 0.5, 0.1, 0.1, 0.5, 0.1}, {0.9, 0.5, 0.1, 0.1, 0.5, 0.1},
    {0.1, 0.5, 0.1, 0.1, 0.5, 0.1}, {0.1, 0.5, 0.9, 0.1, 0.5, 0.1},
    {0.1, 0.1, 0.5, 0.1, 0.1, 0.5}, {0.1, 0.9, 0.5, 0.1, 0.1, 0.5},
    {0.3, 0.5, 0.5, 0.3, 0.1, 0.1}, {0.5, 0.5, 0.5, 0.1, 0.1, 0.5},
    {0.7, 0.5, 0.9, 0.3, 0.1, 0.1}, {0.9, 0.5, 0.9, 0.1, 0.5, 0.1}
};

bool isInsideABox(const Vector3Dd& p)
{
    for ( const double (&b)[6] : BOXES ) {
        if ( std::fabs(p.x() - b[0]) <= b[3] - 1e-7 &&
             std::fabs(p.y() - b[1]) <= b[4] - 1e-7 &&
             std::fabs(p.z() - b[2]) <= b[5] - 1e-7 ) {
            return true;
        }
    }
    return false;
}

bool coarseOccluded(const Vector3Dd& eye, const Vector3Dd& point)
{
    Vector3Dd d = point.subtract(eye);
    for ( int i = 1; i < 2000; i++ ) {
        double s = (double)i / 2000;
        if ( s >= 1 - 3e-4 ) {
            break;
        }
        if ( isInsideABox(eye.add(d.multiply(s))) ) {
            return true;
        }
    }
    return false;
}

/** Longest run inside the solid of the segment, in local units */
double insideDepth(const Vector3Dd& eye, const Vector3Dd& point)
{
    const int n = 200000;
    Vector3Dd d = point.subtract(eye);
    double length = d.length();
    bool previous = false;
    double runStart = 0;
    double maxDepth = 0;
    for ( int i = 0; i <= n; i++ ) {
        double s = (double)i / n;
        if ( s >= 1 - 3e-4 ) {
            break;
        }
        bool in = isInsideABox(eye.add(d.multiply(s)));
        if ( in && !previous ) {
            runStart = s;
        }
        if ( !in && previous ) {
            maxDepth = std::fmax(maxDepth, (s - runStart) * length);
        }
        previous = in;
    }
    if ( previous ) {
        maxDepth = std::fmax(maxDepth, (1 - runStart) * length);
    }
    return maxDepth;
}

}

TEST(PredicatesQiScanTest, quantitativeInvisibility_matchesGroundTruthOutsideAmbiguousBand)
{
    // 1. Arrange
    SolidPtr solid(SimpleTestGeometryLibrary::createTestObjectAPPE1967_3());
    const Vector3Dd eye(2, -1, 2);
    const double clearOccluder = 5.0e-3;
    const double clearTangent = 5.0e-5;

    for ( int za = 0; za < 360; za += 30 ) {
        for ( int xa = 0; xa < 360; xa += 30 ) {
            Matrix4x4d rotation = Matrix4x4d()
                .axisRotation(java::Math::toRadians(za), 0, 0, 1)
                .multiply(Matrix4x4d()
                    .axisRotation(java::Math::toRadians(xa), 1, 0, 0));
            Vector3Dd localEye = rotation.inverse().multiply(eye);
            for ( int e = 0; e < solid->getEdgesList().size(); e++ ) {
                _PolyhedralBoundedSolidEdge* edge = solid->getEdgesList().get(e);
                Vector3Dd a = edge->getLeftHalf()->getStartingVertex()->getPosition();
                Vector3Dd b = edge->getRightHalf()->getStartingVertex()->getPosition();
                for ( int k = 1; k <= 8; k++ ) {
                    double t = k / 9.0;
                    Vector3Dd p = a.multiply(1 - t).add(b.multiply(t));

                    // Action
                    int qi = PolyhedralBoundedSolidPredicates
                        ::quantitativeInvisibility(solid.get(), localEye, p);

                    // Assert
                    bool occluded = qi > 0;
                    if ( occluded == coarseOccluded(localEye, p) ) {
                        continue;
                    }
                    // Resolve only the grazing candidates
                    double depth = insideDepth(localEye, p);
                    EXPECT_FALSE(depth > clearOccluder && !occluded)
                        << "missed occluder: rotation " << za << ", " << xa
                        << " edge " << e << " t " << t << " depth " << depth;
                    EXPECT_FALSE(depth < clearTangent && occluded)
                        << "phantom occluder: rotation " << za << ", " << xa
                        << " edge " << e << " t " << t << " depth " << depth;
                }
            }
        }
    }
}
