package vsdk.toolkit.environment.geometry.volume;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.ValueSource;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/** Relation between the voxels and the points of the cube from -1 to 1. */
class VoxelVolumePositionTest
{
    private static VoxelVolume createVolume(int xSize, int ySize, int zSize)
    {
        VoxelVolume volume = new VoxelVolume();
        volume.init(xSize, ySize, zSize);
        return volume;
    }

    @ParameterizedTest
    @ValueSource(doubles = { 0.01, 0.25, 0.5, 0.75, 0.99 })
    void given_anyPointOfAVoxel_when_itsIndicesAreAsked_then_theyAreThoseOfTheVoxel(
        double fraction)
    {
        // 1. Arrange
        VoxelVolume volume = createVolume(7, 5, 3);

        for ( int i = 0; i < 7; i++ ) {
            for ( int j = 0; j < 5; j++ ) {
                for ( int k = 0; k < 3; k++ ) {
                    // Action
                    int x = volume.getNearestIFromX(2*(i + fraction)/7 - 1);
                    int y = volume.getNearestJFromY(2*(j + fraction)/5 - 1);
                    int z = volume.getNearestKFromZ(2*(k + fraction)/3 - 1);

                    // Assert
                    assertThat(new int[] { x, y, z }).containsExactly(i, j, k);
                }
            }
        }
    }

    @Test
    void given_theCentersOfTheVoxels_when_writtenAndRead_then_eachOneIsItsVoxel()
    {
        // 1. Arrange
        VoxelVolume volume = createVolume(11, 13, 9);

        for ( int i = 0; i < 11; i++ ) {
            for ( int j = 0; j < 13; j++ ) {
                for ( int k = 0; k < 9; k++ ) {
                    Vector3Dd center = volume.getVoxelPosition(i, j, k);
                    int value = 1 + (i + 11*(j + 13*k)) % 255;

                    // Action
                    if ( k % 2 == 0 ) {
                        volume.putVoxelAtPosition(center, (byte)value);
                    }
                    else {
                        volume.putVoxelAtPosition(center.x(), center.y(), center.z(), (byte)value);
                    }

                    // Assert
                    assertThat(volume.getVoxel(i, j, k)).isEqualTo(value);
                    assertThat(volume.getVoxelAtPosition(center)).isEqualTo(value);
                    assertThat(volume.getVoxelAtPosition(center.x(), center.y(), center.z()))
                        .isEqualTo(value);
                }
            }
        }
    }

    @Test
    void given_theEndsOfTheCube_when_read_then_belongToTheFirstAndLastVoxels()
    {
        // 1. Arrange
        VoxelVolume volume = createVolume(4, 4, 4);
        volume.putVoxel(0, 0, 0, (byte)10);
        volume.putVoxel(3, 3, 3, (byte)20);

        // Action
        int first = volume.getVoxelAtPosition(-1, -1, -1);
        int last = volume.getVoxelAtPosition(new Vector3Dd(1, 1, 1));
        int outside = volume.getVoxelAtPosition(new Vector3Dd(1.001, 1, 1));
        volume.putVoxelAtPosition(-1.001, -1, -1, (byte)30);
        volume.putVoxelAtPosition(new Vector3Dd(1, 1.001, 1), (byte)30);

        // Assert
        assertThat(first).isEqualTo(10);
        assertThat(last).isEqualTo(20);
        assertThat(outside).isZero();
        assertThat(volume.getVoxelAtPosition(0, 0, -1.001)).isZero();
        assertThat(volume.getVoxel(0, 0, 0)).isEqualTo(10);
        assertThat(volume.getVoxel(3, 3, 3)).isEqualTo(20);
    }

    @Test
    void given_indicesOutsideTheVolume_when_used_then_theyAreIgnored()
    {
        // 1. Arrange
        VoxelVolume volume = createVolume(2, 2, 2);

        // Action
        volume.putVoxel(2, 0, 0, (byte)-1);
        volume.putVoxel(0, -1, 0, (byte)-1);
        volume.putVoxel(0, 0, 2, (byte)-1);

        // Assert
        assertThat(volume.isFilled(2, 0, 0)).isFalse();
        assertThat(volume.isFilled(0, -1, 0)).isFalse();
        assertThat(volume.isFilled(0, 0, 2)).isFalse();
        assertThat(volume.doCenterOfMass()).isEqualTo(new Vector3Dd(0, 0, 0));
    }

    @Test
    void given_twoVoxels_when_theCenterOfMassIsCalculated_then_isWeightedByTheirValues()
    {
        // 1. Arrange
        VoxelVolume volume = createVolume(4, 4, 4);
        volume.putVoxel(0, 0, 0, (byte)50);
        volume.putVoxel(3, 0, 0, (byte)150);

        // Action
        Vector3Dd center = volume.doCenterOfMass();

        // Assert
        // x = (-0.75*50 + 0.75*150) / 200
        assertThat(center.subtract(new Vector3Dd(0.375, -0.75, -0.75)).length()).isLessThan(1e-12);
    }

    @Test
    void given_aBox_when_itsTransformIsAsked_then_theCubeIsCenteredAroundTheBox()
    {
        // 1. Arrange
        double[] minMax = { 1, 2, 3, 5, 4, 4 };

        // Action
        Matrix4x4d transform = VoxelVolume.getTransformFromVoxelFrameToMinMax(minMax);

        // Assert
        Vector3Dd center = transform.multiply(new Vector3Dd(0, 0, 0));
        Vector3Dd corner = transform.multiply(new Vector3Dd(1, 1, 1));
        assertThat(center.subtract(new Vector3Dd(3, 3, 3.5)).length()).isLessThan(1e-12);
        assertThat(corner.subtract(new Vector3Dd(5, 5, 5.5)).length()).isLessThan(1e-12);
        assertThat(corner.x() - center.x()).isCloseTo(2, within(1e-12));
    }
}
