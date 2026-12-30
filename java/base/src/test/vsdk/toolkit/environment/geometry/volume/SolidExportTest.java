package vsdk.toolkit.environment.geometry.volume;

import java.util.ArrayList;
import java.util.Collections;
import java.util.function.Supplier;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.EnumSource;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
Boundary representations exported by the solids: they are valid, their faces
look outwards and they have the volume and the box of the solid.
*/
class SolidExportTest
{
    /** Each case has its exact volume, the solid and the relative error allowed. */
    enum Case
    {
        BOX(6, 1e-12, () -> new Box(1, 2, 3).exportToPolyhedralBoundedSolid(),
            -0.5, -1, -1.5, 0.5, 1, 1.5),
        BOX_WITH_CORNERS(3, 1e-12, () -> new Box(new Vector3Dd(0.2, -1, 0.5),
            new Vector3Dd(1.2, 1, 2)).exportToPolyhedralBoundedSolid(),
            0.2, -1, 0.5, 1.2, 1, 2),
        SPHERE(4*Math.PI/3, 0.01, () -> new Sphere(1).exportToPolyhedralBoundedSolid(60, 30),
            -1, -1, -1, 1, 1, 1),
        TORUS(2*Math.PI*Math.PI*1.5*0.25, 0.01,
            () -> new Torus(1.5, 0.5).exportToPolyhedralBoundedSolid(80, 40),
            -2, -2, -0.5, 2, 2, 0.5),
        DEFAULT_TORUS(2*Math.PI*Math.PI*1.5*0.25, 0.06,
            () -> new Torus(1.5, 0.5).exportToPolyhedralBoundedSolid(),
            -2, -2, -0.5, 2, 2, 0.5),
        TUBE(Math.PI*0.75*2, 0.01, () -> new Tube(0.5, 1, 2).exportToPolyhedralBoundedSolid(),
            -1, -1, 0, 1, 1, 2),
        CONCAVE_PRISM(2.7*1.5, 1e-9, () -> createPrism(false), 0, 0, 0, 2, 2, 1.5),
        CLOCKWISE_PRISM(2.7*1.5, 1e-9, () -> createPrism(true), 0, 0, 0, 2, 2, 1.5),
        HALF_SPACE(2*2*3, 1e-12, () -> new PlanarHalfSpace(0, 0, -2, 1)
            .exportToPolyhedralBoundedSolid(1, 3), -1, -1, 0.5, 1, 1, 3.5),
        ELLIPSOID(4*Math.PI/3/2, 0.03, () -> new QuadricSurface(new Vector3Dd(1, 4, 1),
            new Vector3Dd(), new Vector3Dd(), -1).exportToPolyhedralBoundedSolid(24),
            -1, -0.5, -1, 1, 0.5, 1),
        WEDGE(16*2.5, 1e-9, SolidExportTest::createWedge, 0, -1, 0, 4, 2, 4);

        private final double volume;
        private final double error;
        private final Supplier<PolyhedralBoundedSolid> exporter;
        private final double[] minMax;

        Case(double volume, double error, Supplier<PolyhedralBoundedSolid> exporter,
            double... minMax)
        {
            this.volume = volume;
            this.error = error;
            this.exporter = exporter;
            this.minMax = minMax;
        }
    }

    private static PolyhedralBoundedSolid createPrism(boolean clockwise)
    {
        ArrayList<Vector2Dd> base = new ArrayList<>();
        base.add(new Vector2Dd(0, 0));
        base.add(new Vector2Dd(2, 0));
        base.add(new Vector2Dd(2, 2));
        base.add(new Vector2Dd(1, 0.7));
        base.add(new Vector2Dd(0, 2));
        if ( clockwise ) {
            Collections.reverse(base);
        }
        return new Prism(base, 1.5).exportToPolyhedralBoundedSolid();
    }

    /** The height field h = 1 + x/4 in the box [0,4]x[-1,3]x[0,4]. */
    private static PolyhedralBoundedSolid createWedge()
    {
        HeightFieldSolid solid = new HeightFieldSolid(5, 5,
            new Vector3Dd(0, -1, 0), new Vector3Dd(4, 3, 4));
        for ( long z = 0; z < 5; z++ ) {
            for ( long x = 0; x < 5; x++ ) {
                solid.setHeight(x, z, 1 + 0.25*x);
            }
        }
        solid.updateBlocks();
        return solid.exportToPolyhedralBoundedSolid();
    }

    @ParameterizedTest
    @EnumSource(Case.class)
    void given_aSolid_when_exported_then_isValidWithItsVolumeAndItsBox(Case solidCase)
    {
        // 1. Arrange
        double[] expected = solidCase.minMax;

        // Action
        PolyhedralBoundedSolid solid = solidCase.exporter.get();

        // Assert
        assertThat(PolyhedralBoundedSolidValidationEngine.validateStrict(solid)).isTrue();
        assertThat(BrepMeasures.volume(solid))
            .isCloseTo(solidCase.volume, within(solidCase.error*solidCase.volume));
        assertThat(BrepMeasures.minMax(solid)).containsExactly(expected, within(0.03));
    }

    @Test
    void given_aVoxelizedSphere_when_exported_then_theVolumeIsNearThatOfItsVoxels()
    {
        // 1. Arrange
        VoxelVolume volume = new VoxelVolume();
        volume.init(40, 40, 40);
        int filled = 0;
        for ( int x = 0; x < 40; x++ ) {
            for ( int y = 0; y < 40; y++ ) {
                for ( int z = 0; z < 40; z++ ) {
                    if ( volume.getVoxelPosition(x, y, z).length() < 0.7 ) {
                        volume.putVoxel(x, y, z, (byte)255);
                        filled++;
                    }
                }
            }
        }
        double expected = filled*Math.pow(2/40.0, 3);

        // Action
        // The default export has at most 32 samples along each axis
        PolyhedralBoundedSolid byDefault = volume.exportToPolyhedralBoundedSolid();
        PolyhedralBoundedSolid coarse = volume.exportToPolyhedralBoundedSolid(4);

        // Assert
        assertThat(PolyhedralBoundedSolidValidationEngine.validateIntermediate(byDefault, false)).isTrue();
        assertThat(BrepMeasures.volume(byDefault)).isCloseTo(expected, within(0.1*expected));
        assertThat(BrepMeasures.volume(coarse)).isCloseTo(expected, within(0.2*expected));
        assertThat(coarse.getPolygonsList().size()).isLessThan(byDefault.getPolygonsList().size());
        assertThat(new VoxelVolume().exportToPolyhedralBoundedSolid(0)).isNull();
    }

    @Test
    void given_implicitSolids_when_exported_then_theVerticesAreOnTheirSurface()
    {
        // 1. Arrange
        BlobSolid blob = new BlobSolid(0.5, false);
        blob.addComponent(new BlobComponent(new Vector3Dd(0, 0, 0), 1, 1));
        blob.addComponent(new BlobComponent(new Vector3Dd(0.8, 0, 0), 1, 1));

        // Action
        PolyhedralBoundedSolid solid = blob.exportToPolyhedralBoundedSolid();

        // Assert
        assertThat(BrepMeasures.volume(solid)).isPositive();
        for ( int i = 0; i < solid.getVerticesList().size(); i++ ) {
            assertThat(blob.evaluateField(solid.getVerticesList().get(i).getPosition()))
                .isCloseTo(0, within(0.05));
        }
    }
}
