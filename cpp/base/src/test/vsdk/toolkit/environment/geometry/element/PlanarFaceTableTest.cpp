#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "java/util/Random.h"
#include "vsdk/toolkit/environment/geometry/element/PlanarFace.h"
#include "vsdk/toolkit/environment/geometry/element/PlanarFaceTable.h"

// The ray queries of the table have to be the ones of a loop which asks each
// `PlanarFace`, bit for bit.

namespace {

const int NUMBER_OF_FACES = 60;

struct AcceptAll {
    bool operator()(int) const { return true; }
};

// Rejects the faces whose index is a multiple of three
struct RejectMultiplesOf3 {
    bool operator()(const int face) const { return face % 3 != 0; }
};

// Triangle or convex quadrilateral around a center, almost normal to an axis
PlanarFace
buildFace(java::Random &random, const int axis, const int n) {
    double center[3];
    for ( int i = 0; i < 3; i++ ) {
        center[i] = 4 * random.nextDouble() - 2;
    }
    const double turn = random.nextBoolean() ? 1 : -1;
    Vector3Dd p[4];
    for ( int i = 0; i < n; i++ ) {
        const double angle = turn * 2 * M_PI * (i + 0.5 * random.nextDouble()) / n;
        const double a = 2 * std::cos(angle);
        const double b = 2 * std::sin(angle);
        const double c = 0.3 * a - 0.2 * b;
        const double x = axis == 0 ? c : a;
        const double y = axis == 0 ? a : axis == 1 ? c : b;
        const double z = axis == 2 ? c : b;
        p[i] = Vector3Dd(center[0] + x, center[1] + y, center[2] + z);
    }
    return PlanarFace(n, p);
}

// Faces of the six kinds, in runs of one or more of the same kind
void
buildFaces(java::Random &random, java::ArrayList<PlanarFace> &faces, PlanarFaceTable &table) {
    int kind = 0;
    for ( int i = 0; i < NUMBER_OF_FACES; i++ ) {
        if ( random.nextInt(3) == 0 ) {
            kind = random.nextInt(6);
        }
        faces.add(buildFace(random, kind % 3, 3 + kind / 3));
        EXPECT_EQ(i, table.addFace(faces.get(i)));
    }
    table.close();
}

template <class Filter>
int
loopHit(const java::ArrayList<PlanarFace> &faces, const int first, const int count, const Vector3Dd &origin,
    const Vector3Dd &direction, const bool front, const bool back, const double minimumDistance,
    double &bestDistance, const bool anyHit, const Filter &filter, PlanarFace::RayHit *hit) {
    int found = -1;
    for ( int i = first; i < first + count; i++ ) {
        PlanarFace::RayHit candidate;
        if ( faces.get(i).rayHit(origin, direction, front, back, minimumDistance, bestDistance, &candidate) &&
             filter(i) ) {
            found = i;
            *hit = candidate;
            bestDistance = candidate.getDistance();
            if ( anyHit ) {
                break;
            }
        }
    }
    return found;
}

void
expectSameHit(const PlanarFace::RayHit &expected, const PlanarFace::RayHit &actual) {
    ASSERT_EQ(expected.getSide(), actual.getSide());
    ASSERT_EQ(expected.getDistance(), actual.getDistance());
    ASSERT_EQ(expected.getPointX(), actual.getPointX());
    ASSERT_EQ(expected.getPointY(), actual.getPointY());
    ASSERT_EQ(expected.getPointZ(), actual.getPointZ());
    ASSERT_EQ(expected.getU(), actual.getU());
    ASSERT_EQ(expected.getV(), actual.getV());
}

template <class Filter>
void
compareQueries(const long long seed, const Filter &filter) {
    java::Random random(seed);
    java::ArrayList<PlanarFace> faces;
    PlanarFaceTable table;
    buildFaces(random, faces, table);
    int hitsPerKind[6] = {0, 0, 0, 0, 0, 0};
    int misses = 0;
    ASSERT_EQ(NUMBER_OF_FACES, table.getNumberOfFaces());

    for ( int k = 0; k < 4000; k++ ) {
        // 1. Arrange
        double c[6];
        for ( int i = 0; i < 6; i++ ) {
            c[i] = 8 * random.nextDouble() - 4;
        }
        const Vector3Dd origin(c[0], c[1], c[2]);
        const Vector3Dd direction = Vector3Dd(c[3], c[4], c[5]).normalized();
        const int first = random.nextInt(NUMBER_OF_FACES);
        const int count = random.nextInt(NUMBER_OF_FACES - first + 1);
        const bool front = random.nextInt(4) > 0;
        const bool back = random.nextInt(4) > 0;
        const bool anyHit = random.nextInt(3) == 0;
        const double minimumDistance = random.nextDouble();
        const double maximumDistance = random.nextBoolean() ? 1e30 : 5 * random.nextDouble();
        double expectedDistance = maximumDistance;
        double distance = maximumDistance;
        PlanarFace::RayHit expectedHit;
        PlanarFace::RayHit hit;
        const int expected = loopHit(faces, first, count, origin, direction, front, back, minimumDistance,
            expectedDistance, anyHit, filter, &expectedHit);

        // Action
        const int face = table.rangeHit(first, count, origin, direction, front, back, minimumDistance,
            distance, anyHit, filter, &hit);

        // Assert
        ASSERT_EQ(expected, face);
        ASSERT_EQ(expectedDistance, distance);
        ASSERT_NO_FATAL_FAILURE(expectSameHit(expectedHit, hit));
        if ( face >= 0 ) {
            hitsPerKind[3 * (faces.get(face).getNumberOfVertices() - 3) + faces.get(face).getDominantAxis()]++;
        } else {
            misses++;
        }
    }
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_GT(hitsPerKind[i], 0) << i;
    }
    EXPECT_GT(misses, 0);
}

// A unit square on the plane z = height
PlanarFace
square(const double height) {
    const Vector3Dd p[4] = {
        Vector3Dd(0, 0, height), Vector3Dd(1, 0, height), Vector3Dd(1, 1, height), Vector3Dd(0, 1, height)};
    return PlanarFace(4, p);
}

}

TEST(PlanarFaceTableTest, given_randomFaces_when_raysAreTraced_then_theAnswersAreTheOnesOfEachFace) {
    compareQueries(11, AcceptAll());
}

TEST(PlanarFaceTableTest, given_aFilter_when_raysAreTraced_then_theRejectedFacesDoNotHideTheOthers) {
    compareQueries(20, RejectMultiplesOf3());
}

TEST(PlanarFaceTableTest, given_facesAtTheSameDistance_when_aRayIsTraced_then_theLastOneIsHit) {
    // 1. Arrange
    const Vector3Dd origin(0.25, 0.5, 5);
    const Vector3Dd down(0, 0, -1);
    PlanarFaceTable table;
    table.addFace(square(0));
    table.addFace(square(1));
    table.addFace(square(1));
    table.addFace(square(-1));
    table.close();
    double nearest = 100;
    double any = 100;
    PlanarFace::RayHit nearestHit;
    PlanarFace::RayHit anyHit;

    // Action
    const int nearestFace =
        table.rangeHit(0, 4, origin, down, true, true, 0, nearest, false, AcceptAll(), &nearestHit);
    const int anyFace = table.rangeHit(0, 4, origin, down, true, true, 0, any, true, AcceptAll(), &anyHit);

    // Assert
    EXPECT_EQ(2, nearestFace);
    EXPECT_EQ(4, nearest);
    EXPECT_EQ(PlanarFace::Side::FRONT, nearestHit.getSide());
    EXPECT_EQ(1, nearestHit.getPointZ());
    EXPECT_NEAR(0.25, nearestHit.getU(), 1e-12);
    EXPECT_NEAR(0.5, nearestHit.getV(), 1e-12);
    EXPECT_EQ(0, anyFace);
    EXPECT_EQ(5, any);
}

TEST(PlanarFaceTableTest, given_noAcceptedFace_when_aRayIsTraced_then_theHitIsNotWritten) {
    // 1. Arrange
    const Vector3Dd origin(0.25, 0.5, 5);
    PlanarFaceTable table;
    table.addFace(square(0));
    table.close();
    PlanarFaceTable empty;
    empty.close();
    double distance = 100;
    PlanarFace::RayHit hit;
    hit.setDistance(-7);
    const Vector3Dd down(0, 0, -1);

    // Action
    const int parallel =
        table.rangeHit(0, 1, origin, Vector3Dd(1, 0, 0), true, true, 0, distance, false, AcceptAll(), &hit);
    const int fromTheFront = table.rangeHit(0, 1, origin, down, false, true, 0, distance, false, AcceptAll(), &hit);
    const int withoutFaces = table.rangeHit(0, 0, origin, down, true, true, 0, distance, false, AcceptAll(), &hit);
    const int inEmptyTable = empty.rangeHit(0, 0, origin, down, true, true, 0, distance, false, AcceptAll(), &hit);

    // Assert
    EXPECT_EQ(-1, parallel);
    EXPECT_EQ(-1, fromTheFront);
    EXPECT_EQ(-1, withoutFaces);
    EXPECT_EQ(-1, inEmptyTable);
    EXPECT_EQ(100, distance);
    EXPECT_EQ(-7, hit.getDistance());
}

TEST(PlanarFaceTableTest, given_aClosedTable_when_itIsRead_then_theRowsAreTheOnesOfTheFaces) {
    // 1. Arrange
    const Vector3Dd triangle[3] = {Vector3Dd(5, 0, 0), Vector3Dd(5, 1, 0), Vector3Dd(5, 0, 2)};
    PlanarFaceTable table;
    table.addFace(square(3));
    table.addFace(PlanarFace(3, triangle));

    // Action
    table.close();

    // Assert
    const double rows[2][PlanarFaceTable::STRIDE] = {
        {0, 0, 1, -3, 0, 0, 1, 0, 1, 1, 0, 1}, {1, 0, 0, -5, 0, 0, 1, 0, 0, 2, 0, 0}};
    for ( int face = 0; face < 2; face++ ) {
        for ( int i = 0; i < PlanarFaceTable::STRIDE; i++ ) {
            EXPECT_EQ(rows[face][i], table.getValue(face, i)) << face << " " << i;
        }
    }
    EXPECT_EQ(5, table.getKind(0));
    EXPECT_EQ(0, table.getKind(1));
}
