package vsdk.toolkit.environment.geometry.boundingVolumeHierarchy;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGt;

/**
Meshes, random rays and the brute force comparison shared by the tests of the
triangle acceleration structures.
*/
public final class TriangleAccelerationTestSupport
{
    private TriangleAccelerationTestSupport()
    {
    }

    // Deterministic pseudo random numbers in [0, 1) (no platform rand()).
    public static final class TriangleAccelerationTestRandom {
        private long state;

        public TriangleAccelerationTestRandom(long seed)
        {
            state = seed;
        }

        public double next()
        {
            state = (state * 1103515245L + 12345L) & 0x7fffffffL;
            return (double)state / 2147483648.0;
        }
    }

    public static void addVertex(ArrayList<Double> positions, double x, double y, double z)
    {
        positions.add(x);
        positions.add(y);
        positions.add(z);
    }

    public static void addTriangle(ArrayList<Integer> indexes, int a, int b, int c)
    {
        indexes.add(a);
        indexes.add(b);
        indexes.add(c);
    }

    // The Java mesh arrays are `double[]` / `int[]` where cpp uses
    // `java::ArrayList`: the lists built by the cpp helpers are converted.
    public static double[] toDoubleArray(ArrayList<Double> values)
    {
        double[] array = new double[values.size()];
        for ( int i = 0; i < array.length; i++ ) array[i] = values.get(i);
        return array;
    }

    public static int[] toIntArray(ArrayList<Integer> values)
    {
        int[] array = new int[values.size()];
        for ( int i = 0; i < array.length; i++ ) array[i] = values.get(i);
        return array;
    }

    /** `mesh.getVertexPositions() = positions; mesh.getTriangleIndexes() = indexes;` */
    public static void assignMeshArrays(TriangleMesh mesh, ArrayList<Double> positions,
        ArrayList<Integer> indexes)
    {
        mesh.initVertexPositionsArray(positions.size() / 3);
        System.arraycopy(toDoubleArray(positions), 0, mesh.getVertexPositions(), 0, positions.size());
        mesh.initTriangleArrays(indexes.size() / 3);
        System.arraycopy(toIntArray(indexes), 0, mesh.getTriangleIndexes(), 0, indexes.size());
    }

    // Triangle soup: overlapping triangles of mixed sizes in [-1, 1]^3.
    public static void buildSoup(int triangleCount, ArrayList<Double> positions,
        ArrayList<Integer> indexes)
    {
        TriangleAccelerationTestRandom random = new TriangleAccelerationTestRandom(7);
        for ( int i = 0; i < triangleCount; i++ ) {
            final double cx = random.next() * 2 - 1;
            final double cy = random.next() * 2 - 1;
            final double cz = random.next() * 2 - 1;
            final double size = random.next() < 0.1 ? 0.8 : 0.08;
            for ( int k = 0; k < 3; k++ ) {
                addVertex(positions, cx + (random.next() - 0.5) * size,
                    cy + (random.next() - 0.5) * size, cz + (random.next() - 0.5) * size);
            }
            addTriangle(indexes, 3 * i, 3 * i + 1, 3 * i + 2);
        }
    }

    // Closed height field with shared vertices and edges, and an axis aligned
    // flat part (zero thickness boxes) to exercise ties and degenerate slabs.
    public static void buildGrid(int n, ArrayList<Double> positions, ArrayList<Integer> indexes)
    {
        for ( int j = 0; j <= n; j++ ) {
            for ( int i = 0; i <= n; i++ ) {
                final double x = (double)i / n * 2 - 1;
                final double y = (double)j / n * 2 - 1;
                final double z = x < 0 ? 0.0 : 0.3 * x * y;
                addVertex(positions, x, y, z);
            }
        }
        for ( int j = 0; j < n; j++ ) {
            for ( int i = 0; i < n; i++ ) {
                final int a = j * (n + 1) + i;
                addTriangle(indexes, a, a + 1, a + n + 2);
                addTriangle(indexes, a, a + n + 2, a + n + 1);
            }
        }
    }

    public static Ray randomRay(TriangleAccelerationTestRandom random, int k)
    {
        final Vector3Dd origin = new Vector3Dd(random.next() * 6 - 3, random.next() * 6 - 3, random.next() * 6 - 3);
        Vector3Dd target = new Vector3Dd(random.next() * 2 - 1, random.next() * 2 - 1, random.next() * 2 - 1);
        Vector3Dd direction = target.subtract(origin).normalized();
        // Some rays exactly parallel to the axes, through vertices and edges.
        if ( k % 7 == 0 ) direction = new Vector3Dd(0, 0, k % 2 == 0 ? -1 : 1);
        if ( k % 11 == 0 ) return new Ray(new Vector3Dd(0, 0, 2), new Vector3Dd(0, 0, -1));
        if ( k % 13 == 0 ) return new Ray(new Vector3Dd(-0.5, 0.25, 2), new Vector3Dd(0, 0, -1));
        return new Ray(origin, direction);
    }

    public static void expectSameAsBruteForce(TriangleAccelerationStructure hierarchy,
        double[] positions, int[] indexes, int rayCount)
    {
        hierarchy.build(positions, indexes);
        TriangleAccelerationTestRandom random = new TriangleAccelerationTestRandom(11);
        int hits = 0;
        for ( int k = 0; k < rayCount; k++ ) {
            final Ray ray = randomRay(random, k);
            double[] t0 = {0}, u0 = {0}, v0 = {0}, t1 = {0}, u1 = {0}, v1 = {0};
            int[] tri0 = {-1}, tri1 = {-1};
            final boolean hit0 = TriangleAccelerationStructure.firstHitBruteForce(
                ray, positions, indexes, t0, u0, v0, tri0);
            final boolean hit1 = hierarchy.firstHit(ray, positions, indexes, t1, u1, v1, tri1);
            assertThat(hit1).as("ray " + k).isEqualTo(hit0);
            if ( hit0 ) {
                hits++;
                expectEq(tri0[0], tri1[0], "ray " + k);
                expectEq(t0[0], t1[0], "ray " + k);
                expectEq(u0[0], u1[0], "ray " + k);
                expectEq(v0[0], v1[0], "ray " + k);
            }
        }
        expectGt(hits, rayCount / 10);
    }

    public static void expectSameAsBruteForce(double[] positions, int[] indexes, int rayCount)
    {
        BinnedSahTriangleHierarchy hierarchy = new BinnedSahTriangleHierarchy();
        expectSameAsBruteForce(hierarchy, positions, indexes, rayCount);
    }
}
