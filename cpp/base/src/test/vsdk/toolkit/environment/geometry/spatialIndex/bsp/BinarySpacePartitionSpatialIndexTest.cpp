#include <limits>
#include <gtest/gtest.h>
#include "java/lang/Math.h"
#include "java/util/Random.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/LinearSpatialIndex.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionSpatialIndex.h"

static const AxisAlignedBoundingBox BOX(Vector3Dd(-8, -8, -8), Vector3Dd(8, 8, 8));
static const double INFINITE = std::numeric_limits<double>::infinity();

static BinarySpacePartitionElement node(int index) { return BinarySpacePartitionElement::ofNode(index); }
static BinarySpacePartitionElement leaf(int index) { return BinarySpacePartitionElement::ofLeaf(index); }

/* Balls, and flat rectangles across an axis, which can be on the planes of a tree */
class Scene {
  private:
    java::ArrayList<Vector3Dd> places;
    java::ArrayList<double> radii;
    // The axis across a rectangle, or -1 for a ball
    java::ArrayList<int> axes;
    java::ArrayList<double> boxes;

  public:
    void add(const Vector3Dd &place, double radius, int axis) {
        places.add(place);
        radii.add(radius);
        axes.add(axis);
        for ( int k = 0; k < 6; k++ ) {
            const double size = k%3 == axis ? 0 : radius;
            boxes.add(place.component(k%3) + (k < 3 ? -size : size) + (k < 3 ? -1e-9 : 1e-9));
        }
    }
    int getCount() const { return (int)places.size(); }
    const java::ArrayList<double> &getBoxes() const { return boxes; }

    /* The first place where a ray crosses an object, from `minimumT` */
    bool cross(int object, const Ray &ray, double minimumT, double *tRef) const {
        const Vector3Dd way = ray.getOrigin().subtract(places.get(object));
        const Vector3Dd direction = ray.getDirection();
        const double radius = radii.get(object);
        const int axis = axes.get(object);
        if ( axis >= 0 ) {
            if ( direction.component(axis) == 0 ) {
                return false;
            }
            *tRef = -way.component(axis)/direction.component(axis);
            const Vector3Dd point = way.add(direction.multiply(*tRef));
            return *tRef >= minimumT && java::Math::abs(point.component((axis + 1)%3)) <= radius &&
                java::Math::abs(point.component((axis + 2)%3)) <= radius;
        }
        const double a = direction.dotProduct(direction);
        const double b = way.dotProduct(direction);
        const double discriminant = b*b - a*(way.dotProduct(way) - radius*radius);
        if ( discriminant < 0 || a == 0 ) {
            return false;
        }
        const double half = java::Math::sqrt(discriminant);
        *tRef = (-b - half)/a >= minimumT ? (-b - half)/a : (-b + half)/a;
        return *tRef >= minimumT;
    }
};

/* The one with the lowest number wins when several are at the same distance */
class SceneTest final : public PrimitiveRayTest {
  private:
    const Scene &scene;
    const Ray &ray;
    int accepted;
    java::ArrayList<int> tested;

  public:
    SceneTest(const Scene &scene, const Ray &ray): scene(scene), ray(ray), accepted(-1) {}
    const java::ArrayList<int> &getTested() const { return tested; }

    bool test(int primitive, double minimumT, double maximumT, double *hitTRef) override {
        tested.add(primitive);
        double t;
        if ( !scene.cross(primitive, ray, minimumT, &t) || t > maximumT ||
             (t == maximumT && accepted >= 0 && primitive > accepted) ) {
            return false;
        }
        accepted = primitive;
        *hitTRef = t;
        return true;
    }
};

static double coordinate(java::Random &random) { return 16*random.nextDouble() - 8; }
static Vector3Dd randomPoint(java::Random &random) {
    return Vector3Dd(coordinate(random), coordinate(random), coordinate(random));
}
static Vector3Dd wholePoint(java::Random &random) {
    return Vector3Dd(random.nextInt(17) - 8, random.nextInt(17) - 8, random.nextInt(17) - 8);
}

static void fill(Scene &scene, java::Random &random, int count) {
    for ( int i = 0; i < count; i++ ) {
        if ( i%2 == 0 ) {
            scene.add(randomPoint(random), 0.2 + random.nextDouble(), -1);
        } else {
            scene.add(wholePoint(random), 1 + random.nextInt(2), random.nextInt(3));
        }
    }
}

/* Half of the planes are across an axis at a whole number, where the rectangles are. Two branches share a leaf */
static void buildRandomTree(BinarySpacePartitionTree &tree, java::Random &random) {
    constexpr int NODES = 63;
    for ( int i = 0; i < NODES; i++ ) {
        const bool isAcross = i%2 == 0;
        tree.addPlane(InfinitePlane(isAcross ? Vector3Dd().withComponent(random.nextInt(3), i%4 == 0 ? 1 : -1) :
            randomPoint(random), isAcross ? wholePoint(random) : randomPoint(random)));
        const int child = 2*i + 1;
        tree.addNode(i, child < NODES ? node(child) : leaf(child == 2*NODES - 1 ? 0 : child - NODES),
            child < NODES ? node(child + 1) : leaf(child + 1 == 2*NODES ? 0 : child + 1 - NODES), BOX);
    }
    for ( int i = 0; i <= NODES; i++ ) {
        tree.addLeaf(BOX);
    }
    tree.finish();
}

/* In any direction, or along the axes and the planes, from out of the scene or from inside */
static Ray randomRay(java::Random &random) {
    const int kind = random.nextInt(4);
    if ( kind == 0 ) {
        return Ray::fromAffine(wholePoint(random), Vector3Dd().withComponent(random.nextInt(3), random.nextInt(2)*2 - 1));
    }
    if ( kind == 1 ) {
        return Ray::fromAffine(wholePoint(random), wholePoint(random).subtract(wholePoint(random)));
    }
    return Ray::fromAffine(randomPoint(random).multiply(kind == 2 ? 1 : 3), randomPoint(random));
}

static void expectAnswersOfLinearIndex(const Scene &scene, const SpatialIndex &index, java::Random &random,
    long *testsRef) {
    // 1. Arrange
    const LinearSpatialIndex linear(scene.getCount());
    SpatialIndexWorkspace linearWorkspace(linear.getWorkspaceSize());
    SpatialIndexWorkspace workspace(index.getWorkspaceSize());
    ASSERT_EQ(scene.getCount(), index.getNumberOfPrimitives());
    int hits = 0;
    constexpr int RAYS = 1000;
    for ( int i = 0; i < RAYS; i++ ) {
        const Ray ray = randomRay(random);
        const double minimumT = i%3 == 0 ? 0.25 : 0;
        const double maximumT = i%5 == 0 ? 1.5 : i%5 == 1 ? 1e30 : INFINITE;
        SceneTest linearTest(scene, ray);
        SceneTest closestTest(scene, ray);
        SceneTest anyTest(scene, ray);

        // 2. Action
        const SpatialQueryResult expected = linear.query(ray, minimumT, maximumT, SpatialQueryMode::CLOSEST_HIT,
            linearTest, linearWorkspace);
        const SpatialQueryResult closest = index.query(ray, minimumT, maximumT, SpatialQueryMode::CLOSEST_HIT,
            closestTest, workspace);
        const SpatialQueryResult any = index.query(ray, minimumT, maximumT, SpatialQueryMode::ANY_HIT, anyTest,
            workspace);

        // 3. Assert
        ASSERT_EQ(expected.getPrimitive(), closest.getPrimitive()) << "ray " << i;
        ASSERT_EQ(expected.hasHit(), any.hasHit()) << "ray " << i;
        if ( expected.hasHit() ) {
            hits++;
            ASSERT_EQ(expected.getParameter(), closest.getParameter());
            ASSERT_GE(any.getParameter(), expected.getParameter());
        }
        java::ArrayList<bool> isTested(scene.getCount());
        for ( int k = 0; k < scene.getCount(); k++ ) {
            isTested.add(false);
        }
        for ( long k = 0; k < closestTest.getTested().size(); k++ ) {
            ASSERT_FALSE(isTested.get(closestTest.getTested().get(k))) << "a primitive is tested twice";
            isTested.set(closestTest.getTested().get(k), true);
        }
    }
    EXPECT_GT(hits, RAYS/10);
    *testsRef += workspace.getPrimitiveTests();
    EXPECT_GT(workspace.getNodeVisits(), 0);
}

TEST(BinarySpacePartitionSpatialIndexTest, given_aTreeOfTheProgram_when_raysAreAsked_then_itAnswersAsTheLinearIndex) {
    long tests = 0;
    for ( int seed = 0; seed < 20; seed++ ) {
        java::Random random(seed);
        Scene scene;
        fill(scene, random, 200);
        BinarySpacePartitionTree tree;
        buildRandomTree(tree, random);
        const BinarySpacePartitionSpatialIndex index(tree, scene.getBoxes(), java::ArrayList<int>());
        EXPECT_EQ(&tree, &index.getTree());
        expectAnswersOfLinearIndex(scene, index, random, &tests);
    }
    // 2 queries, 1000 rays, 200 objects and 20 scenes: it does not test half of them
    EXPECT_LT(tests, 2L*1000*200*20/2);
}

TEST(BinarySpacePartitionSpatialIndexTest, given_aTreeMadeForTheBoxes_when_raysAreAsked_then_itAnswersAsTheLinearIndex) {
    long tests = 0;
    for ( int seed = 0; seed < 20; seed++ ) {
        java::Random random(seed);
        Scene scene;
        fill(scene, random, 200);
        const BinarySpacePartitionSpatialIndex index(scene.getBoxes(), java::ArrayList<int>(), 1 + seed%5);
        expectAnswersOfLinearIndex(scene, index, random, &tests);
    }
    // It tests less than one of each ten
    EXPECT_LT(tests, 2L*1000*200*20/10);
}

TEST(BinarySpacePartitionSpatialIndexTest, given_someObjectsWithoutABox_when_raysAreAsked_then_theyAreTestedFirst) {
    // 1. Arrange
    java::Random random(7);
    Scene scene;
    fill(scene, random, 60);
    java::ArrayList<int> unbounded;
    unbounded.add(5);
    unbounded.add(3);
    unbounded.add(5);
    unbounded.add(-1);
    unbounded.add(60);
    const BinarySpacePartitionSpatialIndex index(scene.getBoxes(), unbounded);
    SpatialIndexWorkspace workspace(index.getWorkspaceSize());
    const Ray away = Ray::fromAffine(Vector3Dd(100, 100, 100), Vector3Dd(1, 0, 0));
    SceneTest test(scene, away);

    // 2. Action
    const SpatialQueryResult result = index.query(away, 0, INFINITE, SpatialQueryMode::CLOSEST_HIT, test, workspace);

    // 3. Assert: only them, once
    EXPECT_FALSE(result.hasHit());
    ASSERT_EQ(2, test.getTested().size());
    EXPECT_EQ(5, test.getTested().get(0));
    EXPECT_EQ(3, test.getTested().get(1));
    for ( int i = 0; i < index.getTree().getLeafCount(); i++ ) {
        for ( int k = 0; k < index.getObjects().getCount(i); k++ ) {
            EXPECT_NE(5, index.getObjects().getObject(i, k));
            EXPECT_NE(3, index.getObjects().getObject(i, k));
        }
    }
    long tests = 0;
    expectAnswersOfLinearIndex(scene, index, random, &tests);
}

TEST(BinarySpacePartitionSpatialIndexTest, given_aHitOnAnObjectWithoutABox_when_anyHitIsGood_then_theQueryEnds) {
    Scene scene;
    scene.add(Vector3Dd(4, 0, 0), 1, -1);
    scene.add(Vector3Dd(2, 0, 0), 1, -1);
    java::ArrayList<int> unbounded;
    unbounded.add(0);
    const BinarySpacePartitionSpatialIndex index(scene.getBoxes(), unbounded);
    SpatialIndexWorkspace workspace(index.getWorkspaceSize());
    const Ray ray = Ray::fromAffine(Vector3Dd(), Vector3Dd(1, 0, 0));
    SceneTest anyTest(scene, ray);
    SceneTest closestTest(scene, ray);

    EXPECT_EQ(0, index.query(ray, 0, 100, SpatialQueryMode::ANY_HIT, anyTest, workspace).getPrimitive());
    EXPECT_EQ(1, anyTest.getTested().size());
    EXPECT_EQ(1, index.query(ray, 0, 100, SpatialQueryMode::CLOSEST_HIT, closestTest, workspace).getPrimitive());
}

TEST(BinarySpacePartitionSpatialIndexTest, given_aRowOfBalls_when_theClosestIsFound_then_theOnesBehindAreNotTested) {
    Scene scene;
    for ( int i = 0; i < 64; i++ ) {
        scene.add(Vector3Dd(4*i, 0, 0), 1, -1);
    }
    const BinarySpacePartitionSpatialIndex index(scene.getBoxes(), java::ArrayList<int>());
    SpatialIndexWorkspace workspace(index.getWorkspaceSize());
    const Ray ray = Ray::fromAffine(Vector3Dd(-10, 0, 0), Vector3Dd(1, 0, 0));
    SceneTest test(scene, ray);

    const SpatialQueryResult result = index.query(ray, 0, INFINITE, SpatialQueryMode::CLOSEST_HIT, test, workspace);

    EXPECT_EQ(0, result.getPrimitive());
    EXPECT_EQ(9, result.getParameter());
    EXPECT_LE(test.getTested().size(), BinarySpacePartitionSpatialIndex::DEFAULT_MAXIMUM_LEAF_SIZE);
}

TEST(BinarySpacePartitionSpatialIndexTest, given_noObjects_when_aRayIsAsked_then_thereIsNoHit) {
    const Scene scene;
    const BinarySpacePartitionSpatialIndex index(scene.getBoxes(), java::ArrayList<int>());
    SpatialIndexWorkspace workspace(index.getWorkspaceSize());
    const Ray ray = Ray::fromAffine(Vector3Dd(), Vector3Dd(1, 0, 0));
    SceneTest test(scene, ray);

    EXPECT_FALSE(index.query(ray, 0, INFINITE, SpatialQueryMode::CLOSEST_HIT, test, workspace).hasHit());
    EXPECT_EQ(0, index.getNumberOfPrimitives());
    EXPECT_EQ(1, index.getTree().getLeafCount());
}

TEST(BinarySpacePartitionSpatialIndexTest, given_equalObjects_when_theTreeIsMade_then_itEnds) {
    Scene scene;
    for ( int i = 0; i < 100; i++ ) {
        scene.add(Vector3Dd(1, 2, 3), 1, -1);
    }
    const BinarySpacePartitionSpatialIndex index(scene.getBoxes(), java::ArrayList<int>(), 0);
    SpatialIndexWorkspace workspace(index.getWorkspaceSize());
    const Ray ray = Ray::fromAffine(Vector3Dd(1, 2, -5), Vector3Dd(0, 0, 1));
    SceneTest test(scene, ray);

    const SpatialQueryResult result = index.query(ray, 0, INFINITE, SpatialQueryMode::CLOSEST_HIT, test, workspace);

    EXPECT_EQ(0, result.getPrimitive());
    EXPECT_EQ(100, test.getTested().size());
}

TEST(BinarySpacePartitionSpatialIndexTest, given_boxesWithoutThickness_when_theTreeIsMade_then_theyAreFound) {
    // 1. Arrange: a floor, as pieces of a square at z = 0 whose boxes have no margin
    Scene scene;
    java::ArrayList<double> boxes;
    for ( int i = 0; i < 64; i++ ) {
        const Vector3Dd place(2*(i%8), 2*(i/8), 0);
        scene.add(place, 1, 2);
        for ( int k = 0; k < 6; k++ ) {
            boxes.add(place.component(k%3) + (k%3 == 2 ? 0 : k < 3 ? -1 : 1));
        }
    }
    const SpatialIndex *index = new BinarySpacePartitionSpatialIndex(boxes, java::ArrayList<int>());
    SpatialIndexWorkspace workspace(index->getWorkspaceSize());
    for ( int i = 0; i < 64; i++ ) {
        const Ray ray = Ray::fromAffine(Vector3Dd(2*(i%8) + 0.25, 2*(i/8) - 0.5, 5), Vector3Dd(0, 0, -1));
        SceneTest test(scene, ray);

        // 2. Action
        const SpatialQueryResult result = index->query(ray, 0, INFINITE, SpatialQueryMode::CLOSEST_HIT, test,
            workspace);

        // 3. Assert
        EXPECT_EQ(i, result.getPrimitive());
    }
    delete index;
}

TEST(BinarySpacePartitionSpatialIndexTest, given_aHitBeforeTheTree_when_theClosestIsFound_then_theTreeIsNotVisited) {
    Scene scene;
    scene.add(Vector3Dd(4, 0, 0), 1, -1);
    scene.add(Vector3Dd(20, 0, 0), 1, -1);
    java::ArrayList<int> unbounded;
    unbounded.add(0);
    const BinarySpacePartitionSpatialIndex index(scene.getBoxes(), unbounded);
    SpatialIndexWorkspace workspace(index.getWorkspaceSize());
    const Ray ray = Ray::fromAffine(Vector3Dd(), Vector3Dd(1, 0, 0));
    SceneTest test(scene, ray);

    EXPECT_EQ(0, index.query(ray, 0, INFINITE, SpatialQueryMode::CLOSEST_HIT, test, workspace).getPrimitive());
    EXPECT_EQ(1, test.getTested().size());
}
