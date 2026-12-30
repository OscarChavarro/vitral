#ifndef __TRIANGLE_ACCEL_TEST_DATA__
#define __TRIANGLE_ACCEL_TEST_DATA__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationStructure.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"

// Meshes and rays shared by the tests of the triangle hierarchies and of the
// classes that use them.

// Deterministic pseudo random numbers in [0, 1) (no platform rand()).
class TriangleAccelerationTestRandom {
  private:
    unsigned long state;
  public:
    explicit TriangleAccelerationTestRandom(unsigned long seed) : state(seed) {}
    double next()
    {
        state = (state * 1103515245UL + 12345UL) & 0x7fffffffUL;
        return (double)state / 2147483648.0;
    }
};

inline void addVertex(ArrayList<double> &positions, double x, double y, double z)
{
    positions.add(x);
    positions.add(y);
    positions.add(z);
}

inline void addTriangle(ArrayList<int> &indexes, int a, int b, int c)
{
    indexes.add(a);
    indexes.add(b);
    indexes.add(c);
}

// Triangle soup: overlapping triangles of mixed sizes in [-1, 1]^3.
inline void buildSoup(int triangleCount, ArrayList<double> &positions,
    ArrayList<int> &indexes)
{
    TriangleAccelerationTestRandom random(7);
    for (int i = 0; i < triangleCount; i++) {
        const double cx = random.next() * 2 - 1;
        const double cy = random.next() * 2 - 1;
        const double cz = random.next() * 2 - 1;
        const double size = random.next() < 0.1 ? 0.8 : 0.08;
        for (int k = 0; k < 3; k++) {
            addVertex(positions, cx + (random.next() - 0.5) * size,
                cy + (random.next() - 0.5) * size, cz + (random.next() - 0.5) * size);
        }
        addTriangle(indexes, 3 * i, 3 * i + 1, 3 * i + 2);
    }
}

// Closed height field with shared vertices and edges, and an axis aligned
// flat part (zero thickness boxes) to exercise ties and degenerate slabs.
inline void buildGrid(int n, ArrayList<double> &positions, ArrayList<int> &indexes)
{
    int i;
    int j;
    for (j = 0; j <= n; j++) {
        for (i = 0; i <= n; i++) {
            const double x = (double)i / n * 2 - 1;
            const double y = (double)j / n * 2 - 1;
            const double z = x < 0 ? 0.0 : 0.3 * x * y;
            addVertex(positions, x, y, z);
        }
    }
    for (j = 0; j < n; j++) {
        for (i = 0; i < n; i++) {
            const int a = j * (n + 1) + i;
            addTriangle(indexes, a, a + 1, a + n + 2);
            addTriangle(indexes, a, a + n + 2, a + n + 1);
        }
    }
}

inline Ray randomRay(TriangleAccelerationTestRandom &random, int k)
{
    const Vector3Dd origin(random.next() * 6 - 3, random.next() * 6 - 3, random.next() * 6 - 3);
    Vector3Dd target(random.next() * 2 - 1, random.next() * 2 - 1, random.next() * 2 - 1);
    Vector3Dd direction = target.subtract(origin).normalized();
    // Some rays exactly parallel to the axes, through vertices and edges.
    if (k % 7 == 0) direction = Vector3Dd(0, 0, k % 2 == 0 ? -1 : 1);
    if (k % 11 == 0) return Ray(Vector3Dd(0, 0, 2), Vector3Dd(0, 0, -1));
    if (k % 13 == 0) return Ray(Vector3Dd(-0.5, 0.25, 2), Vector3Dd(0, 0, -1));
    return Ray(origin, direction);
}

// Builds the hierarchy and compares its first hits with the ones of the linear
// loop over the triangles.
inline void expectSameAsBruteForce(TriangleAccelerationStructure &hierarchy,
    const ArrayList<double> &positions, const ArrayList<int> &indexes, int rayCount)
{
    hierarchy.build(positions, indexes);
    TriangleAccelerationTestRandom random(11);
    int hits = 0;
    for (int k = 0; k < rayCount; k++) {
        const Ray ray = randomRay(random, k);
        double t0 = 0, u0 = 0, v0 = 0, t1 = 0, u1 = 0, v1 = 0;
        int tri0 = -1, tri1 = -1;
        const BOOLEAN hit0 = TriangleAccelerationStructure::firstHitBruteForce(
            ray, positions, indexes, t0, u0, v0, tri0);
        const BOOLEAN hit1 = hierarchy.firstHit(ray, positions, indexes, t1, u1, v1, tri1);
        ASSERT_EQ(hit0, hit1);
        if (hit0) {
            hits++;
            EXPECT_EQ(tri0, tri1);
            EXPECT_EQ(t0, t1);
            EXPECT_EQ(u0, u1);
            EXPECT_EQ(v0, v1);
        }
    }
    EXPECT_GT(hits, rayCount / 10);
}

#endif
