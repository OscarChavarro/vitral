#include <cmath>
#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"

#include "support/GeometryDifference.h"
#include "vsdk/toolkit/environment/geometry/volume/BlobSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBody.h"

static BlobSolid *
createMolecule(bool sturm)
{
    BlobSolid *blob = new BlobSolid(0.6, sturm);
    blob->addComponent(BlobComponent(Vector3Dd(-1.6, 0.0, 0.4), 1.3, 1.0));
    blob->addComponent(BlobComponent(Vector3Dd(-0.6, 0.0, 0.4), 1.3, 1.0));
    blob->addComponent(BlobComponent(Vector3Dd(-1.1, 0.0, 1.3), 1.0, 1.0));
    blob->addComponent(BlobComponent(Vector3Dd(-1.1, -0.9, 0.6), 0.7, -0.6));
    return blob;
}

/** Components along a helix, some of them of negative strength */
static BlobSolid *
createHelix(int count, double threshold)
{
    BlobSolid *blob = new BlobSolid(threshold, true);
    for (int i = 0; i < count; i++) {
        const double a = 14.0 * i / count;
        const Vector3Dd center(1.5 * std::cos(a), 1.5 * std::sin(a), 3.0 * i / count - 1.5);
        blob->addComponent(
            BlobComponent(center, 0.35 + 0.1 * std::sin(5.0 * a), i % 7 == 3 ? -0.4 : 1.0));
    }
    return blob;
}

TEST(VulkanBlobTest, FewComponents)
{
    BlobSolid *alone = new BlobSolid(0.3, false);
    alone->addComponent(BlobComponent(Vector3Dd(0.4, -0.2, 0.1), 1.5, 1.0));
    GeometryDifference::check("Blob of one component", alone, 0);
    GeometryDifference::check("Blob with a dimple", createMolecule(false), 0);
    GeometryDifference::check("Blob with a dimple and Sturm", createMolecule(true), 0);
}

TEST(VulkanBlobTest, ManyComponents)
{
    GeometryDifference::check("Blob of 60 components", createHelix(60, 0.5), 0);
    GeometryDifference::check("Blob of 400 components", createHelix(400, 2.0), 0);
}

TEST(VulkanBlobTest, SpaceWithCavities)
{
    BlobSolid *blob = new BlobSolid(-0.4, true);
    blob->addComponent(BlobComponent(Vector3Dd(0.0, 0.0, 0.0), 1.6, -1.0));
    blob->addComponent(BlobComponent(Vector3Dd(1.0, 0.3, 0.0), 1.2, -0.8));
    GeometryDifference::check("Blob with a negative threshold", blob, 0);
}

TEST(VulkanBlobTest, InsideConstructiveSolids)
{
    const CsgBodyEvaluator evaluators[] = {
        CsgBodyEvaluator::ROTH, CsgBodyEvaluator::CROSSING_MEMBERSHIP};
    for (int e = 0; e < 2; e++) {
        CsgBody *body = new CsgBody(CsgOperation::DIFFERENCE, evaluators[e]);
        SimpleBody *blob = new SimpleBody();
        blob->setGeometry(createMolecule(true));
        body->addLeaf(0, blob);
        SimpleBody *box = new SimpleBody();
        box->setGeometry(new Box(Vector3Dd(-3.0, -2.0, 0.75), Vector3Dd(2.0, -0.1, 2.0)));
        body->addLeaf(0, box);
        GeometryDifference::checkBody("Blob without a box", body, 0, 0.02);
    }
}
