#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"

#include "support/GeometryDifference.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBody.h"

static const CsgBodyEvaluator EVALUATORS[] = {
    CsgBodyEvaluator::ROTH, CsgBodyEvaluator::CROSSING_MEMBERSHIP};
static const CsgOperation OPERATIONS[] = {
    CsgOperation::UNION, CsgOperation::INTERSECTION, CsgOperation::DIFFERENCE};

static SimpleBody *
createLeaf(Geometry *geometry, double x, double y, double z)
{
    SimpleBody *leaf = new SimpleBody();
    leaf->setGeometry(geometry);
    const Matrix4x4d forward = Matrix4x4d().translation(x, y, z)
        .multiply(Matrix4x4d().axisRotation(0.4, 0.0, 0.6, 0.8))
        .multiply(Matrix4x4d().scale(1.0, 1.2, 0.9));
    leaf->setAffinePlacement(forward, forward.inverse());
    return leaf;
}

static CsgBody *
createBody(CsgOperation operation, CsgBodyEvaluator evaluator)
{
    CsgBody *body = new CsgBody(operation, evaluator);
    const Matrix4x4d forward = Matrix4x4d().translation(0.3, 0.1, -0.2)
        .multiply(Matrix4x4d().axisRotation(0.9, 0.8, 0.6, 0.0))
        .multiply(Matrix4x4d().scale(0.9, 1.4, 1.1));
    body->setAffinePlacement(forward, forward.inverse());
    return body;
}

TEST(VulkanCsgTest, TwoLeavesWithEveryOperation)
{
    for (int e = 0; e < 2; e++) {
        for (int o = 0; o < 3; o++) {
            CsgBody *body = createBody(OPERATIONS[o], EVALUATORS[e]);
            body->addLeaf(0, createLeaf(new Box(1.6, 1.6, 1.6), 0.0, 0.0, 0.0));
            body->addLeaf(0, createLeaf(new Sphere(0.9), 0.5, 0.4, 0.3));
            GeometryDifference::checkBody("CSG of two leaves", body, 0, 0.02);
        }
    }
}

static void
checkNestedNodes(CsgBodyEvaluator evaluator)
{
    for (int o = 0; o < 9; o++) {
        // sphere <o1> (box <o2> sphere <o2> half space) <o1> small sphere
        CsgBody *body = createBody(OPERATIONS[o / 3], evaluator);
        body->addLeaf(0, createLeaf(new Sphere(1.1), 0.0, 0.0, 0.0));
        const long int node = body->addNode(0, OPERATIONS[o % 3]);
        body->addLeaf(node, createLeaf(new Box(1.2, 1.2, 1.2), 0.5, 0.2, 0.0));
        body->addLeaf(node, createLeaf(new Sphere(0.6), 0.7, 0.5, 0.2));
        body->addLeaf(node, createLeaf(new PlanarHalfSpace(0.3, 0.4, 0.8, -0.3), 0.0, 0.0, 0.0));
        body->addLeaf(0, createLeaf(new Sphere(0.7), -0.3, 0.6, 0.2));
        GeometryDifference::checkBody("Nested CSG", body, 0, 0.02);
    }
}

TEST(VulkanCsgTest, NestedNodesWithRoth)
{
    checkNestedNodes(CsgBodyEvaluator::ROTH);
}

TEST(VulkanCsgTest, NestedNodesWithCrossingMembership)
{
    checkNestedNodes(CsgBodyEvaluator::CROSSING_MEMBERSHIP);
}

TEST(VulkanCsgTest, LeavesWithCommonFaces)
{
    // Two crossings of different leaves at the same distance. Only [ROTH1982]
    // defines the answer: the crossing membership test asks on which side of
    // a face a point of that very face is, and the rounding answers
    for (int o = 0; o < 3; o++) {
        CsgBody *body = new CsgBody(OPERATIONS[o], CsgBodyEvaluator::ROTH);
        const double shift[2] = {0.0, 0.5};
        for (int i = 0; i < 2; i++) {
            SimpleBody *leaf = new SimpleBody();
            leaf->setGeometry(new Box(
                Vector3Dd(shift[i], -1.0, -1.0), Vector3Dd(shift[i] + 1.0, 1.0, 1.0)));
            body->addLeaf(0, leaf);
        }
        GeometryDifference::checkBody("CSG with common faces", body, 0, 0.02);
    }
}
