#include <cmath>
#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "java/util/Random.h"

#include "support/VulkanShaderQueries.h"
#include "vsdk/toolkit/environment/geometry/element/PlanarFace.h"
#include "vsdk/toolkit/environment/geometry/element/PlanarFaceTable.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanPlanarFaceAccelerationStructure.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanPlanarFacePacker.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanSession.h"

// planarFaces.glsl, planarFaceHierarchy.glsl and planarFaceRayQueries.glsl
// against PlanarFaceTable::rangeHit over all the faces: in double precision
// the answers are the same numbers.

namespace {

const int NUMBER_OF_FACES = 200;
const int NUMBER_OF_RAYS = 20000;
// PLANAR_FACE_NUMBERS, PLANAR_FACE_INTEGERS, QUERY_SIZE and ANSWER_SIZE of
// planarFaceQuery.comp
const int NUMBERS_BEFORE = 5;
const int INTEGERS_BEFORE = 3;
const int QUERY_SIZE = 13;
const int ANSWER_SIZE = 8;
const int CLOSEST_HIT = 0;
const int ANY_HIT = 1;

struct NotExcluded {
    const double *excluded;
    bool operator()(const int face) const
    {
        return face != excluded[0] && face != excluded[1] && face != excluded[2];
    }
};

// Triangle or convex quadrilateral around a center, almost normal to an axis
PlanarFace
buildFace(java::Random &random, const int axis, const int n)
{
    double center[3];
    for (int i = 0; i < 3; i++) {
        center[i] = 6 * random.nextDouble() - 3;
    }
    const double turn = random.nextBoolean() ? 1 : -1;
    Vector3Dd p[4];
    for (int i = 0; i < n; i++) {
        const double angle = turn * 2 * M_PI * (i + 0.5 * random.nextDouble()) / n;
        const double a = std::cos(angle);
        const double b = std::sin(angle);
        const double c = 0.3 * a - 0.2 * b;
        p[i] = Vector3Dd(center[0] + (axis == 0 ? c : a), center[1] + (axis == 0 ? a : axis == 1 ? c : b),
            center[2] + (axis == 2 ? c : b));
    }
    return PlanarFace(n, p);
}

// The faces in the order of the leaves, their boxes and their tables
void
buildScene(java::Random &random, PlanarFaceTable &faces, java::ArrayList<double> &bounds,
    VulkanGeometryTables &tables)
{
    java::ArrayList<PlanarFace> unordered;
    java::ArrayList<double> boxes;
    for (int i = 0; i < NUMBER_OF_FACES; i++) {
        unordered.add(buildFace(random, i % 3, 3 + i / 3 % 2));
        const PlanarFace &face = unordered.get(i);
        double box[6] = {1e30, 1e30, 1e30, -1e30, -1e30, -1e30};
        for (int j = 0; j < face.getNumberOfVertices(); j++) {
            const Vector3Dd p = face.getPosition(j);
            const double values[3] = {p.x(), p.y(), p.z()};
            for (int k = 0; k < 3; k++) {
                box[k] = std::fmin(box[k], values[k] - 1e-3);
                box[k + 3] = std::fmax(box[k + 3], values[k] + 1e-3);
            }
        }
        for (int k = 0; k < 6; k++) {
            boxes.add(box[k]);
        }
    }
    BinnedSahHierarchy hierarchy;
    hierarchy.build(boxes);
    for (int i = 0; i < NUMBER_OF_FACES; i++) {
        const int face = hierarchy.getPrimitiveOrder().get(i);
        faces.addFace(unordered.get(face));
        for (int k = 0; k < 6; k++) {
            bounds.add(boxes.get(6 * face + k));
        }
    }
    faces.close();
    for (int i = 0; i < NUMBERS_BEFORE; i++) {
        tables.addNumber(-1000.0 - i);
    }
    for (int i = 0; i < INTEGERS_BEFORE; i++) {
        tables.addInteger(-1000 - i);
    }
    VulkanPlanarFacePacker::pack(faces, tables);
    tables.addHierarchy(hierarchy, 0);
}

void
buildRays(java::Random &random, java::ArrayList<double> &queries)
{
    for (int i = 0; i < NUMBER_OF_RAYS; i++) {
        double c[6];
        for (int k = 0; k < 6; k++) {
            c[k] = 10 * random.nextDouble() - 5;
        }
        const Vector3Dd direction = Vector3Dd(c[3], c[4], c[5]).normalized();
        for (int k = 0; k < 3; k++) {
            queries.add(c[k]);
        }
        queries.add(direction.x());
        queries.add(direction.y());
        queries.add(direction.z());
        // Exact in single precision too
        queries.add(random.nextInt(8) / 8.0);
        queries.add(random.nextBoolean() ? 1024.0 : 1.0 + random.nextInt(64) / 8.0);
        queries.add(random.nextInt(4) > 0 ? 1 : 0);
        queries.add(random.nextInt(4) > 0 ? 1 : 0);
        for (int k = 0; k < 3; k++) {
            queries.add(random.nextBoolean() ? random.nextInt(NUMBER_OF_FACES) : -1);
        }
    }
}

int
hitOfTheCpu(const PlanarFaceTable &faces, const double *q, const bool anyHit, PlanarFace::RayHit &hit)
{
    double distance = q[7];
    return faces.rangeHit(0, NUMBER_OF_FACES, Vector3Dd(q[0], q[1], q[2]), Vector3Dd(q[3], q[4], q[5]),
        q[8] != 0, q[9] != 0, q[6], distance, anyHit, NotExcluded{q + 10}, &hit);
}

void
compareWithTheCpu(const bool isDoublePrecision, const bool isHardware)
{
    VulkanSession *session = VulkanShaderQueries::getSharedSession();
    if (session == nullptr) {
        GTEST_SKIP() << "without a Vulkan device";
    }
    if (isHardware && !session->isRayQueryEnabled()) {
        GTEST_SKIP() << "without ray queries";
    }
    // 1. Arrange
    java::Random random(1963);
    PlanarFaceTable faces;
    java::ArrayList<double> bounds;
    VulkanGeometryTables tables;
    buildScene(random, faces, bounds, tables);
    java::ArrayList<double> queries;
    buildRays(random, queries);
    VulkanPlanarFaceAccelerationStructure structure;
    if (isHardware) {
        structure.build(*session, bounds);
    }
    java::ArrayList<double> closest;
    java::ArrayList<double> any;

    // 2. Action
    {
        VulkanShaderQueries shader(*session, isDoublePrecision, "planarFaceQuery.comp", QUERY_SIZE, ANSWER_SIZE);
        ASSERT_TRUE(shader.load(tables, 0, structure.getHandle()));
        ASSERT_TRUE(shader.run(CLOSEST_HIT, 0, queries, closest));
        ASSERT_TRUE(shader.run(ANY_HIT, 0, queries, any));
    }
    structure.destroy(*session);

    // 3. Assert
    int hits = 0;
    int differences = 0;
    for (int i = 0; i < NUMBER_OF_RAYS; i++) {
        const double *q = &queries.get(QUERY_SIZE * i);
        const double *a = &closest.get(ANSWER_SIZE * i);
        PlanarFace::RayHit hit;
        const int face = hitOfTheCpu(faces, q, false, hit);
        PlanarFace::RayHit ignored;
        const bool isAny = hitOfTheCpu(faces, q, true, ignored) >= 0;
        hits += face >= 0 ? 1 : 0;
        if (!isDoublePrecision) {
            // The rays along a border may change of side
            const bool same = a[0] == face && (any.get(ANSWER_SIZE * i) != 0) == isAny;
            differences += same ? 0 : 1;
            if (same && face >= 0) {
                ASSERT_NEAR(hit.getDistance(), a[2], 1e-3) << i;
            }
            continue;
        }
        ASSERT_EQ(isAny, any.get(ANSWER_SIZE * i) != 0) << i;
        ASSERT_EQ(face, a[0]) << i;
        if (face < 0) {
            continue;
        }
        ASSERT_EQ(hit.getSide() == PlanarFace::Side::FRONT ? 0 : 1, a[1]) << i;
        ASSERT_EQ(hit.getDistance(), a[2]) << i;
        ASSERT_EQ(hit.getPointX(), a[3]) << i;
        ASSERT_EQ(hit.getPointY(), a[4]) << i;
        ASSERT_EQ(hit.getPointZ(), a[5]) << i;
        ASSERT_EQ(hit.getU(), a[6]) << i;
        ASSERT_EQ(hit.getV(), a[7]) << i;
    }
    EXPECT_GT(hits, NUMBER_OF_RAYS / 5);
    EXPECT_LT(hits, NUMBER_OF_RAYS);
    EXPECT_LE(differences, NUMBER_OF_RAYS / 1000);
}

}

TEST(VulkanPlanarFaceTest, given_doublePrecision_when_raysAreTraced_then_theHitsAreTheOnesOfTheCpu)
{
    compareWithTheCpu(true, false);
}

TEST(VulkanPlanarFaceTest, given_doublePrecisionAndHardware_when_raysAreTraced_then_theHitsAreTheOnesOfTheCpu)
{
    compareWithTheCpu(true, true);
}

TEST(VulkanPlanarFaceTest, given_singlePrecision_when_raysAreTraced_then_theFacesAreTheOnesOfTheCpu)
{
    compareWithTheCpu(false, false);
}

TEST(VulkanPlanarFaceTest, given_singlePrecisionAndHardware_when_raysAreTraced_then_theFacesAreTheOnesOfTheCpu)
{
    compareWithTheCpu(false, true);
}
