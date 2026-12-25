#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "java/util/Random.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_Construct.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_Monotone.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_RandomSegmentOrder.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_SegmentTableBuilder.h"

// The stages of Seidel's algorithm, used directly: the outer contour has to be
// counterclockwise and the holes clockwise.

// Adds a contour around a center, with the vertices at random distances of it
static void addStar(java::ArrayList<double> &vertices, java::ArrayList<int> &sizes, java::Random &random,
    double cx, double cy, double minimumRadius, double maximumRadius, int n, bool isClockwise) {
    const long first = vertices.size();
    for ( int i = 0; i < 2*n; i++ ) {
        vertices.add(0.0);
    }
    for ( int i = 0; i < n; i++ ) {
        const double angle = (i + 0.8*random.nextDouble())*2*M_PI/n;
        const double radius = minimumRadius + (maximumRadius - minimumRadius)*random.nextDouble();
        const int k = isClockwise ? n - 1 - i : i;
        vertices.set(first + 2*k, cx + radius*std::cos(angle));
        vertices.set(first + 2*k+1, cy + radius*std::sin(angle));
    }
    sizes.add(n);
}

static double signedArea(const double *contour, int n) {
    double sum = 0;
    for ( int i = 0; i < n; i++ ) {
        const int j = (i + 1) % n;
        sum += contour[2*i]*contour[2*j+1] - contour[2*j]*contour[2*i+1];
    }
    return sum/2;
}

TEST(_MonotoneTest, given_orientedContours_when_decomposed_then_trianglesCoverThePolygon) {
    for ( int k = 0; k < 600; k++ ) {
        SCOPED_TRACE(k);
        // 1. Arrange
        const int holes = k / 100;
        java::Random random(1000LL*holes + k % 100);
        java::ArrayList<double> vertices;
        java::ArrayList<int> sizes;
        const int outerSize = 10 + random.nextInt(50);
        addStar(vertices, sizes, random, 0, 0, 6, 10, outerSize, false);
        for ( int i = 0; i < holes; i++ ) {
            const double angle = i*2*M_PI/holes;
            const int size = 4 + random.nextInt(6);
            addStar(vertices, sizes, random, 3*std::cos(angle), 3*std::sin(angle), 0.5, 1.5, size, true);
        }
        const int n = (int)vertices.size()/2;
        double expectedArea = 0;
        int first = 0;
        for ( int i = 0; i < sizes.size(); i++ ) {
            expectedArea += signedArea(&vertices.get(2*first), sizes.get(i));
            first += sizes.get(i);
        }
        java::ArrayList<java::ArrayList<int> > triangles;

        // Action
        const int segments = _SegmentTableBuilder::prepareSegments(
            &vertices.get(0), n, &sizes.get(0), (int)sizes.size());
        _RandomSegmentOrder::generateRandomOrdering(segments);
        _Construct::constructTrapezoids(segments);
        const int polygons = _Monotone::monotonateTrapezoids(segments);
        const int count = _Monotone::triangulateMonotonePolygons(segments, polygons, triangles);

        // Assert
        ASSERT_EQ(n, segments);
        ASSERT_EQ(n + 2*holes - 2, count);
        double area = 0;
        for ( int i = 0; i < count; i++ ) {
            double triangle[6];
            for ( int j = 0; j < 3; j++ ) {
                // The vertices are numbered from 1
                triangle[2*j] = vertices.get(2*(triangles.get(i).get(j) - 1));
                triangle[2*j+1] = vertices.get(2*(triangles.get(i).get(j) - 1) + 1);
            }
            ASSERT_GT(signedArea(triangle, 3), 0);
            area += signedArea(triangle, 3);
        }
        ASSERT_NEAR(expectedArea, area, 1e-9);
    }
}
