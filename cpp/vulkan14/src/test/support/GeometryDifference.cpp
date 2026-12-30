#include <cmath>
#include <cstdio>
#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"

#include "support/GeometryDifference.h"
#include "support/VulkanGeometryQueries.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/RayQueryWorkspace.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanPreparedScene.h"

static const double FAR_AWAY = 1.0e30;

GeometryDifference::GeometryDifference(const char *inName, int inFlags, bool inIsDoublePrecision)
    : name(inName), flags(inFlags), isDoublePrecision(inIsDoublePrecision), random(20261225),
      tolerance(inIsDoublePrecision ? 1.0e-6 : 2.0e-3), allowedFraction(0.0),
      minimumDistance(inIsDoublePrecision ? 1.0e-6 : 1.0e-3)
{
}

double
GeometryDifference::uniform(double minimum, double maximum)
{
    return minimum + (maximum - minimum) * random.nextDouble();
}

Vector3Dd
GeometryDifference::randomDirection()
{
    while (true) {
        const Vector3Dd v(uniform(-1.0, 1.0), uniform(-1.0, 1.0), uniform(-1.0, 1.0));
        const double length = v.length();
        if (length > 0.01 && length < 1.0) {
            return v.normalized();
        }
    }
}

void
GeometryDifference::addQuery(
    const Vector3Dd &origin, const Vector3Dd &direction, double tMin, double tMax)
{
    const double values[VulkanGeometryQueries::QUERY_SIZE] = {origin.x(), origin.y(), origin.z(),
        direction.x(), direction.y(), direction.z(), tMin, tMax};
    for (int i = 0; i < VulkanGeometryQueries::QUERY_SIZE; i++) {
        // The CPU traces the ray that the device can hold
        queries.add(isDoublePrecision ? values[i] : static_cast<double>(static_cast<float>(values[i])));
    }
}

void
GeometryDifference::createRays(const Vector3Dd &center, double radius, int count)
{
    queries.clear();
    for (int i = 0; i < count; i++) {
        const Vector3Dd inside =
            center.add(randomDirection().multiply(radius * uniform(0.0, 1.0)));
        const Vector3Dd outside = center.add(randomDirection().multiply(radius * uniform(1.5, 4.0)));
        const int kind = i % 8;
        if (kind < 5) {
            addQuery(outside, inside.subtract(outside).normalized(), minimumDistance, FAR_AWAY);
        }
        else if (kind < 7) {
            addQuery(inside, randomDirection(), minimumDistance, FAR_AWAY);
        }
        else {
            const int axis = random.nextInt(3);
            const double sign = random.nextInt(2) == 0 ? 1.0 : -1.0;
            const Vector3Dd direction(axis == 0 ? sign : 0.0, axis == 1 ? sign : 0.0,
                axis == 2 ? sign : 0.0);
            addQuery(inside.subtract(direction.multiply(3.0 * radius)), direction,
                minimumDistance, FAR_AWAY);
        }
    }
}

bool
GeometryDifference::differs(double a, double b, double scale) const
{
    return !(std::fabs(a - b) <= tolerance * scale);
}

void
GeometryDifference::report(const char *what, long int different, long int total) const
{
    const double limit = allowedFraction * total + 1.0;
    if (different > 0) {
        printf("%s (%s): %ld of %ld differ in %s\n", name, isDoublePrecision ? "double" : "float",
            different, total, what);
    }
    EXPECT_LE(different, limit) << name << (isDoublePrecision ? " in double: " : " in float: ")
                                << what;
}

static void
compareVectors(const Vector3Dd &expected, const double *actual, double &error)
{
    error = std::fabs(expected.x() - actual[0]) + std::fabs(expected.y() - actual[1]) +
        std::fabs(expected.z() - actual[2]);
}

void
GeometryDifference::compareHits(
    java::ArrayList<SimpleBody *> &bodies, VulkanGeometryQueries &device)
{
    const PreparedSimpleScene scene(bodies);
    RayQueryWorkspace workspace;
    RayHit first(RayHit::DETAIL_NONE, false);
    RayHit candidate(RayHit::DETAIL_NONE, false);
    java::ArrayList<double> answers;

    // The second round starts at the hits of the first one
    for (int round = 0; round < 2; round++) {
        ASSERT_TRUE(device.run(
            VulkanGeometryQueries::SCENE_CLOSEST_HIT, 0, queries, answers));
        java::ArrayList<double> anyQueries;
        java::ArrayList<Vector3Dd> surface;
        long int hits = 0;
        long int missed = 0;
        long int distances = 0;
        long int points = 0;
        long int normals = 0;
        long int tangents = 0;
        long int coordinates = 0;
        const long int count = queries.size() / VulkanGeometryQueries::QUERY_SIZE;
        for (long int i = 0; i < count; i++) {
            const double *q = &queries.get(i * VulkanGeometryQueries::QUERY_SIZE);
            const double *a = &answers.get(i * VulkanGeometryQueries::ANSWER_SIZE);
            const Ray ray(Vector3Dd(q[0], q[1], q[2]), Vector3Dd(q[3], q[4], q[5]), FAR_AWAY);
            const bool isHit = scene.closestHit(ray, q[6], &first, &candidate, &workspace);
            if (isHit != (a[0] != 0.0)) {
                missed++;
                continue;
            }
            if (!isHit) {
                continue;
            }
            hits++;
            const double t = first.getHitDistance();
            const double scale = 1.0 + t;
            surface.add(ray.getOrigin().add(ray.getDirection().multiply(t)));
            if (differs(t, a[1], scale) || first.getInstanceIndex() != static_cast<int>(a[2])) {
                distances++;
                continue;
            }
            RayHit detail(RayHit::DETAIL_ALL);
            scene.resolveSurface(ray.withT(t), first, RayHit::DETAIL_ALL, &detail);
            double error;
            compareVectors(detail.getObjectPoint(), a + 16, error);
            points += differs(error, 0.0, 10.0 * scale) || a[15] != detail.getMaterialIndex();
            compareVectors(detail.getNormal(), a + 7, error);
            normals += differs(error, 0.0, 10.0 * scale);
            compareVectors(detail.getTangent(), a + 10, error);
            tangents += differs(error, 0.0, 10.0 * scale);
            // u closes on itself: its ends are the same place of a texture
            const double du = std::fabs(detail.getU() - a[13]);
            coordinates += differs(du > 0.5 ? du - 1.0 : du, 0.0, 10.0 * scale) ||
                differs(detail.getV(), a[14], 10.0 * scale);
        }
        EXPECT_GT(hits, count / 20) << name << ": the rays do not reach the geometry";
        report(round == 0 ? "hit" : "hit from the surface", missed, count);
        report("distance", distances, count);
        report("object point or material", points, count);
        report("normal", normals, count);
        if ((flags & WITHOUT_TANGENT) == 0) {
            report("tangent", tangents, count);
        }
        if ((flags & WITHOUT_TEXTURE_COORDINATES) == 0) {
            report("texture coordinates", coordinates, count);
        }

        // Any hit of the first body, in an interval that ends near its hit
        java::ArrayList<double> rays = queries;
        java::ArrayList<bool> expected;
        java::ArrayList<SimpleBody *> alone;
        alone.add(bodies.get(0));
        const PreparedSimpleScene sceneAlone(alone);
        for (long int i = 0; i < count; i++) {
            double *q = &rays.get(i * VulkanGeometryQueries::QUERY_SIZE);
            const Ray ray(Vector3Dd(q[0], q[1], q[2]), Vector3Dd(q[3], q[4], q[5]), FAR_AWAY);
            const bool isHit = sceneAlone.closestHit(ray, q[6], &first, &candidate, &workspace);
            q[7] = isHit ? first.getHitDistance() * (i % 2 == 0 ? 0.9 : 1.1) : FAR_AWAY;
            expected.add(isHit && i % 2 != 0);
        }
        ASSERT_TRUE(device.run(VulkanGeometryQueries::ANY_HIT, 0, rays, answers));
        long int occlusions = 0;
        for (long int i = 0; i < count; i++) {
            occlusions +=
                expected.get(i) != (answers.get(i * VulkanGeometryQueries::ANSWER_SIZE) != 0.0);
        }
        report("occlusion", occlusions, count);

        queries.clear();
        for (long int i = 0; i < surface.size(); i++) {
            // Moved along the ray, as the raytracers do. Twice as much as the
            // tolerance of `Box`, which may answer with the surface just left
            const Vector3Dd direction = randomDirection();
            addQuery(surface.get(i).add(direction.multiply(2.0 * minimumDistance)), direction,
                minimumDistance, FAR_AWAY);
        }
    }
}

void
GeometryDifference::compareSolid(
    const Geometry &geometry, int record, VulkanGeometryQueries &device)
{
    java::ArrayList<double> answers;
    ASSERT_TRUE(device.run(VulkanGeometryQueries::CROSSINGS, record, queries, answers));
    const long int count = queries.size() / VulkanGeometryQueries::QUERY_SIZE;
    long int crossings = 0;
    for (long int i = 0; i < count; i++) {
        const double *q = &queries.get(i * VulkanGeometryQueries::QUERY_SIZE);
        const double *a = &answers.get(i * VulkanGeometryQueries::ANSWER_SIZE);
        const Ray ray(Vector3Dd(q[0], q[1], q[2]), Vector3Dd(q[3], q[4], q[5]), FAR_AWAY);
        RaySolidClassification classification;
        ASSERT_EQ(RaySolidQueryStatus::Supported,
            geometry.classifyRay(ray,
                RayCrossingQuery(q[6], java::Double::POSITIVE_INFINITY), classification))
            << name;
        bool isSame = classification.getInsideSegments().get(0) == (a[0] != 0.0) &&
            classification.getBoundaries().size() == static_cast<long int>(a[1]);
        for (long int k = 0; isSame && k < classification.getBoundaries().size(); k++) {
            const double t = classification.getBoundaries().get(k).getT();
            isSame = !differs(t, a[2 + 3 * k], 1.0 + t) &&
                classification.getInsideSegments().get(k + 1) == (a[3 + 3 * k] != 0.0);
        }
        crossings += !isSame;
    }
    report("crossings", crossings, count);

    ASSERT_TRUE(device.run(VulkanGeometryQueries::CLASSIFICATION, record, queries, answers));
    long int classes = 0;
    for (long int i = 0; i < count; i++) {
        const double *q = &queries.get(i * VulkanGeometryQueries::QUERY_SIZE);
        const GeometryContainment expected =
            geometry.classifyPoint(Vector3Dd(q[0], q[1], q[2]), 0.0);
        const int actual = static_cast<int>(answers.get(i * VulkanGeometryQueries::ANSWER_SIZE));
        classes += (expected == GeometryContainment::Outside) != (actual == 2);
    }
    report("point classification", classes, count);
}

void
GeometryDifference::runBothPrecisions(const char *name, java::ArrayList<SimpleBody *> &bodies,
    const Geometry *geometry, int flags, double allowedFraction, int rays)
{
    VulkanSession *session = VulkanGeometryQueries::getSharedSession();
    if (session == nullptr) {
        GTEST_SKIP() << "No Vulkan 1.4 device";
    }
    const PreparedSimpleScene scene(bodies);
    VulkanPreparedScene prepared;
    prepared.build(scene);
    ASSERT_EQ(0, prepared.getUnsupportedBodies().size()) << name;

    for (int precision = 0; precision < 2; precision++) {
        GeometryDifference difference(name, flags, precision == 0);
        difference.allowedFraction = precision == 0 ? 0.1 * allowedFraction : allowedFraction;
        VulkanGeometryQueries device(*session, precision == 0);
        ASSERT_TRUE(device.load(prepared));

        GeometryBounds bounds;
        Vector3Dd center(0.0, 0.0, 0.0);
        double radius = 2.0;
        if (geometry != nullptr) {
            geometry->getBounds(bounds);
        }
        else {
            bodies.get(0)->getWorldBounds(bounds);
        }
        if (bounds.getKind() == GeometryBounds::Kind::Finite) {
            center = bounds.getMinimum().add(bounds.getMaximum()).multiply(0.5);
            radius = 0.55 * bounds.getMaximum().subtract(bounds.getMinimum()).length();
        }
        difference.createRays(center, radius, rays);
        if (geometry != nullptr && (flags & SURFACE) == 0) {
            difference.compareSolid(*geometry, prepared.getGeometryRecord(*geometry), device);
        }
        difference.compareHits(bodies, device);
    }
}

void
GeometryDifference::check(const char *name, Geometry *geometry, int flags, double allowedFraction)
{
    SimpleBody original;
    original.setGeometry(geometry);
    SimpleBody placed;
    placed.setGeometryReference(geometry);
    const Matrix4x4d forward = Matrix4x4d().translation(0.35, -0.2, 0.25)
        .multiply(Matrix4x4d().axisRotation(0.7, 0.6, 0.0, 0.8))
        .multiply(Matrix4x4d().scale(1.3, 0.8, 1.1));
    placed.setAffinePlacement(forward, forward.inverse());
    java::ArrayList<SimpleBody *> bodies;
    bodies.add(&original);
    bodies.add(&placed);
    runBothPrecisions(name, bodies, geometry, flags, allowedFraction, RAYS);
}

void
GeometryDifference::checkBody(
    const char *name, SimpleBody *body, int flags, double allowedFraction, int rays)
{
    java::ArrayList<SimpleBody *> bodies;
    bodies.add(body);
    runBothPrecisions(name, bodies, nullptr, flags, allowedFraction, rays);
    delete body;
}
