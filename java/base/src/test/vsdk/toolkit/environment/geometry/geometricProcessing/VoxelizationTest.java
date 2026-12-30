package vsdk.toolkit.environment.geometry.geometricProcessing;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.surface.FunctionalExplicitSurface;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMeshGroup;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.geometry.volume.VoxelVolume;
import vsdk.toolkit.gui.feedback.ProgressMonitor;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class VoxelizationTest
{
    private static VoxelVolume createVolume(int nx, int ny, int nz)
    {
        VoxelVolume volume = new VoxelVolume();
        volume.init(nx, ny, nz);
        return volume;
    }

    private static int countFilled(VoxelVolume volume)
    {
        int count = 0;
        for ( int x = 0; x < volume.getXSize(); x++ ) {
            for ( int y = 0; y < volume.getYSize(); y++ ) {
                for ( int z = 0; z < volume.getZSize(); z++ ) {
                    if ( volume.getVoxel(x, y, z) != 0 ) {
                        count++;
                    }
                }
            }
        }
        return count;
    }

    /**
    Quadrilateral z = height + slope*x, for x and y from -0.9 to 0.9
    */
    private static TriangleMesh createSlopedSquare(double height, double slope)
    {
        double a = 0.9;
        TriangleMesh mesh = new TriangleMesh();
        double[] positions = {
            -a, -a, height - slope*a, a, -a, height + slope*a,
            a, a, height + slope*a, -a, a, height - slope*a };
        int[] indexes = { 0, 1, 2, 0, 2, 3 };
        mesh.initVertexPositionsArray(4);
        System.arraycopy(positions, 0, mesh.getVertexPositions(), 0, positions.length);
        mesh.initTriangleArrays(2);
        System.arraycopy(indexes, 0, mesh.getTriangleIndexes(), 0, indexes.length);
        return mesh;
    }

    /**
    Every voxel which contains a point of the surface has to be filled
    */
    private static void assertCoversSurface(VoxelVolume volume, double height, double slope)
    {
        for ( double x = -0.89; x < 0.9; x += 0.0173 ) {
            for ( double y = -0.89; y < 0.9; y += 0.0173 ) {
                double z = height + slope*x;
                assertThat(volume.getVoxelAtPosition(x, y, z))
                    .as("voxel at (%f, %f, %f)", x, y, z).isEqualTo(255);
            }
        }
    }

    @Test
    void given_aSphere_when_voxelized_then_theFilledVoxelsAreTheOnesInside()
    {
        // 1. Arrange
        int n = 20;
        VoxelVolume volume = createVolume(n, n, n);

        // Action
        Voxelization.doVoxelization(new Sphere(0.5), volume, Matrix4x4d.identityMatrix(), null);

        // Assert
        double tolerance = 1.0/n;
        for ( int x = 0; x < n; x++ ) {
            for ( int y = 0; y < n; y++ ) {
                for ( int z = 0; z < n; z++ ) {
                    double distance = volume.getVoxelPosition(x, y, z).length();
                    if ( Math.abs(distance - 0.5 - tolerance) > 1e-9 ) {
                        assertThat(volume.getVoxel(x, y, z) != 0)
                            .isEqualTo(distance < 0.5 + tolerance);
                    }
                }
            }
        }
    }

    @Test
    void given_aTransformation_when_voxelized_then_itGoesFromTheVolumeToTheGeometry()
    {
        // 1. Arrange
        // The volume covers the cube of side 8 around the center of the sphere
        Vector3Dd center = new Vector3Dd(10, 20, 30);
        Matrix4x4d volumeToGeometry = new Matrix4x4d().translation(center)
            .multiply(new Matrix4x4d().scale(4, 4, 4));
        TriangleMesh mesh = createSlopedSquare(0.21, 0.5);
        double[] positions = mesh.getVertexPositions();
        for ( int i = 0; i < positions.length; i += 3 ) {
            Vector3Dd p = volumeToGeometry.multiply(
                new Vector3Dd(positions[i], positions[i+1], positions[i+2]));
            positions[i] = p.x();
            positions[i+1] = p.y();
            positions[i+2] = p.z();
        }
        VoxelVolume volume = createVolume(16, 16, 16);

        // Action
        Voxelization.doVoxelization(mesh, volume, volumeToGeometry, null);

        // Assert
        assertCoversSurface(volume, 0.21, 0.5);
    }

    @ParameterizedTest
    @CsvSource({ "16,16,16", "32,32,3", "3,32,32", "32,3,32", "2,2,24" })
    void given_aMesh_when_voxelized_then_everyVoxelItCrossesIsFilled(int nx, int ny, int nz)
    {
        // 1. Arrange
        VoxelVolume volume = createVolume(nx, ny, nz);

        // Action
        Voxelization.doVoxelization(createSlopedSquare(0.1, 0.8), volume,
            Matrix4x4d.identityMatrix(), null);

        // Assert
        assertCoversSurface(volume, 0.1, 0.8);
    }

    @Test
    void given_aHorizontalSquare_when_voxelized_then_fillsOnlyItsLayer()
    {
        // 1. Arrange
        VoxelVolume volume = createVolume(10, 10, 10);

        // Action
        Voxelization.doVoxelization(createSlopedSquare(0.5, 0), volume,
            Matrix4x4d.identityMatrix(), null);

        // Assert
        assertThat(countFilled(volume)).isEqualTo(100);
        assertThat(volume.getVoxel(5, 5, volume.getNearestKFromZ(0.5))).isEqualTo(255);
    }

    @Test
    void given_aGroupOfMeshes_when_voxelized_then_allOfThemAreFilled()
    {
        // 1. Arrange
        TriangleMeshGroup group = new TriangleMeshGroup();
        group.addMesh(createSlopedSquare(-0.5, 0));
        group.addMesh(createSlopedSquare(0.5, 0));
        VoxelVolume volume = createVolume(10, 10, 10);

        // Action
        Voxelization.doVoxelization(group, volume, Matrix4x4d.identityMatrix(), null);

        // Assert
        assertThat(countFilled(volume)).isEqualTo(200);
    }

    @Test
    void given_aFunctionalSurface_when_voxelized_then_followsItsFunction()
    {
        // 1. Arrange
        FunctionalExplicitSurface surface = new FunctionalExplicitSurface("0.5*x");
        surface.setBounds(-1, -1, -1, 1, 1, 1);
        VoxelVolume volume = createVolume(16, 16, 16);

        // Action
        Voxelization.doVoxelization(surface, volume, Matrix4x4d.identityMatrix(), null);

        // Assert
        assertCoversSurface(volume, 0, 0.5);
    }

    @Test
    void given_aMonitor_when_aSolidIsVoxelized_then_itsProgressIsReported()
    {
        // 1. Arrange
        StringBuilder calls = new StringBuilder();
        double[] last = new double[1];
        ProgressMonitor monitor = new ProgressMonitor() {
            @Override public void begin() { calls.append("begin "); }
            @Override public void end() { calls.append("end"); }
            @Override public void update(double min, double max, double current)
            {
                assertThat(current).isBetween(last[0], max);
                last[0] = current;
            }
            @Override public double getCurrentPercent() { return last[0]; }
        };

        // Action
        Voxelization.doVoxelization(new Sphere(0.5), createVolume(6, 4, 2),
            Matrix4x4d.identityMatrix(), monitor);

        // Assert
        assertThat(calls.toString()).isEqualTo("begin end");
        assertThat(last[0]).isCloseTo(20, within(1e-9));
    }
}
