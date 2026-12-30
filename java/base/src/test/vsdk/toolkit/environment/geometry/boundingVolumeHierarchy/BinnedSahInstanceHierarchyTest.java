package vsdk.toolkit.environment.geometry.boundingVolumeHierarchy;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.TriangleAccelerationTestRandom;
import vsdk.toolkit.environment.geometry.element.Ray;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectLe;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.buildGrid;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.buildSoup;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.randomRay;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.toDoubleArray;
import static vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.toIntArray;
import static org.assertj.core.api.Assertions.within;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahInstanceHierarchyTest.cpp`;
each test method has the name of its cpp test.
*/
class BinnedSahInstanceHierarchyTest
{
    private static Matrix4x4d instanceTransform(int k)
    {
        final Matrix4x4d identity = new Matrix4x4d();
        final Matrix4x4d rotation = identity.axisRotation(0.3 + 0.7 * k, 1.0, 0.5 * k, 0.25);
        final Matrix4x4d scale = identity.scale(0.2 + 0.05 * (k % 3), 0.25, 0.15 + 0.05 * (k % 2));
        final Matrix4x4d translation = identity.translation(
            (k % 5) * 0.6 - 1.2, ((k / 5) % 5) * 0.6 - 1.2, (k % 3) * 0.4 - 0.4);
        return translation.multiply(rotation.multiply(scale));
    }

    // Closest hit over transformed copies of meshes: the visitor of the
    // instance hierarchy tests one mesh hierarchy in object space.
    private static final class _InstanceTestClosestHit implements BinnedSahInstanceVisitor {
        final ArrayList<BinnedSahTriangleHierarchy> meshes;
        final ArrayList<Integer> meshOfInstance;
        final ArrayList<double[]> positions;
        final ArrayList<int[]> indexes;
        int bestInstance;
        int bestTriangle;

        _InstanceTestClosestHit(ArrayList<BinnedSahTriangleHierarchy> inMeshes,
            ArrayList<Integer> inMeshOfInstance, ArrayList<double[]> inPositions,
            ArrayList<int[]> inIndexes)
        {
            meshes = inMeshes;
            meshOfInstance = inMeshOfInstance;
            positions = inPositions;
            indexes = inIndexes;
            bestInstance = -1;
            bestTriangle = -1;
        }

        @Override
        public void visit(int instance, Ray objectRay, double[] inOutBestT)
        {
            final int m = meshOfInstance.get(instance);
            double[] t = {0}, u = {0}, v = {0};
            int[] triangle = {-1};
            if ( !meshes.get(m).firstHit(objectRay, positions.get(m), indexes.get(m),
                    t, u, v, triangle) ) return;
            if ( t[0] < inOutBestT[0] || (t[0] == inOutBestT[0] && instance < bestInstance) ) {
                inOutBestT[0] = t[0];
                bestInstance = instance;
                bestTriangle = triangle[0];
            }
        }
    }

    @Test
    void TransformedInstancesMatchLinearLoop()
    {
        // 1. Arrange
        ArrayList<double[]> positions = new ArrayList<>();
        ArrayList<int[]> indexes = new ArrayList<>();
        ArrayList<BinnedSahTriangleHierarchy> meshes = new ArrayList<>();
        for ( int m = 0; m < 3; m++ ) {
            ArrayList<Double> p = new ArrayList<>();
            ArrayList<Integer> i = new ArrayList<>();
            if ( m == 1 ) buildGrid(6, p, i); else buildSoup(60 + 40 * m, p, i);
            positions.add(toDoubleArray(p));
            indexes.add(toIntArray(i));
        }
        // Built after the arrays stop moving (the hierarchies keep no pointers,
        // the arrays are passed again on each query).
        for ( int m = 0; m < 3; m++ ) {
            BinnedSahTriangleHierarchy h = new BinnedSahTriangleHierarchy();
            h.build(positions.get(m), indexes.get(m));
            meshes.add(h);
        }
        ArrayList<Double> objectBoxes = new ArrayList<>();
        ArrayList<Matrix4x4d> transforms = new ArrayList<>();
        ArrayList<Integer> meshOfInstance = new ArrayList<>();
        for ( int k = 0; k < 40; k++ ) {
            final int m = k % 3;
            double[] bounds = new double[6];
            meshes.get(m).getVertexBounds(bounds);
            for ( int c = 0; c < 6; c++ ) objectBoxes.add(bounds[c]);
            transforms.add(instanceTransform(k));
            meshOfInstance.add(m);
        }
        // One empty instance: never reached.
        for ( int c = 0; c < 3; c++ ) objectBoxes.add(1.0);
        for ( int c = 0; c < 3; c++ ) objectBoxes.add(-1.0);
        transforms.add(new Matrix4x4d());
        meshOfInstance.add(0);

        BinnedSahInstanceHierarchy instances = new BinnedSahInstanceHierarchy();

        TriangleAccelerationTestRandom random = new TriangleAccelerationTestRandom(23);
        int hits = 0;

        // Action
        instances.build(objectBoxes, transforms);

        // Assert
        assertThat(instances.getInstanceCount()).isEqualTo(41);
        expectLe(instances.getHierarchy().getDepth(), BinnedSahHierarchy.MAXIMUM_DEPTH);

        for ( int k = 0; k < 2000; k++ ) {
            // 1. Arrange
            final Ray ray = randomRay(random, k);
            _InstanceTestClosestHit linear =
                new _InstanceTestClosestHit(meshes, meshOfInstance, positions, indexes);
            double[] linearT = {1e308};
            double[] acceleratedT = {1e308};

            // Action
            for ( int i = 0; i < 40; i++ ) {
                linear.visit(i, instances.toObjectSpace(i, ray), linearT);
            }
            _InstanceTestClosestHit accelerated =
                new _InstanceTestClosestHit(meshes, meshOfInstance, positions, indexes);
            instances.traverseClosest(ray, accelerated, acceleratedT);
            if ( linear.bestInstance >= 0 ) hits++;

            // Assert
            assertThat(accelerated.bestInstance).as("ray " + k).isEqualTo(linear.bestInstance);
            expectEq(linear.bestTriangle, accelerated.bestTriangle, "ray " + k);
            expectEq(linearT[0], acceleratedT[0], "ray " + k);
        }

        // Assert
        expectGt(hits, 200);
    }

    @Test
    void ObjectRayKeepsWorldParameter()
    {
        // 1. Arrange
        ArrayList<Double> objectBoxes = new ArrayList<>();
        for ( int c = 0; c < 3; c++ ) objectBoxes.add(-1.0);
        for ( int c = 0; c < 3; c++ ) objectBoxes.add(1.0);
        ArrayList<Matrix4x4d> transforms = new ArrayList<>();
        transforms.add(instanceTransform(7));
        BinnedSahInstanceHierarchy instances = new BinnedSahInstanceHierarchy();
        final Ray world = new Ray(new Vector3Dd(0.3, -2, 0.7), new Vector3Dd(0.1, 1, -0.2));

        // Action
        instances.build(objectBoxes, transforms);
        final Ray object = instances.toObjectSpace(0, world);
        // The point at t in object space, taken back, is the world point at t.
        final double t = 1.7;
        final Vector3Dd objectPoint = object.getOrigin().add(object.getDirection().multiply(t));
        final Vector3Dd back = BinnedSahInstanceHierarchy.transformPoint(
            instances.getObjectToWorld(0), objectPoint);

        // Assert
        final Vector3Dd expected = world.getOrigin().add(world.getDirection().multiply(t));
        expectNear(expected.x(), back.x(), 1e-12);
        expectNear(expected.y(), back.y(), 1e-12);
        expectNear(expected.z(), back.z(), 1e-12);
    }

    @Test
    void given_instances_when_built_then_theirMatricesAndWorldBoxesAreGiven()
    {
        // 1. Arrange
        // A quarter of turn around z: (x, y, z) goes to (-y, x, z)
        final double[][] expected = {{5, 0, 0, 6, 2, 3}, {-2, 0, 0, 0, 1, 3}};
        final ArrayList<Double> objectBoxes = new ArrayList<>();
        final ArrayList<Matrix4x4d> objectToWorld = new ArrayList<>();
        final BinnedSahInstanceHierarchy hierarchy = new BinnedSahInstanceHierarchy();
        // The third box has no matrix, so it is not an instance
        for ( int i = 0; i < 3; i++ ) {
            objectBoxes.addAll(List.of(0.0, 0.0, 0.0, 1.0, 2.0, 3.0));
        }
        objectToWorld.add(new Matrix4x4d().translation(5, 0, 0));
        objectToWorld.add(new Matrix4x4d().axisRotation(Math.PI/2, 0, 0, 1));
        final int emptySize = hierarchy.getSizeInBytes();

        // Action
        hierarchy.build(objectBoxes, objectToWorld, 1);

        // Assert
        assertThat(hierarchy.getInstanceCount()).isEqualTo(2);
        for ( int i = 0; i < 2; i++ ) {
            final double[] box = new double[6];
            hierarchy.getWorldBox(i, box);
            // Padded, so that rounding does not hide a hit
            assertThat(box).containsExactly(expected[i], within(1e-8));
            for ( int k = 0; k < 3; k++ ) {
                assertThat(box[k]).isLessThan(expected[i][k]);
                assertThat(box[3 + k]).isGreaterThan(expected[i][3 + k]);
            }
            final Vector3Dd p = new Vector3Dd(0.5, -2, 7);
            final Vector3Dd back =
                hierarchy.getWorldToObject(i).multiply(hierarchy.getObjectToWorld(i).multiply(p));
            assertThat(back.subtract(p).length()).isLessThan(1e-9);
        }
        assertThat(hierarchy.getSizeInBytes()).isGreaterThan(emptySize + 4*16*8 + 12*8);
    }
}
