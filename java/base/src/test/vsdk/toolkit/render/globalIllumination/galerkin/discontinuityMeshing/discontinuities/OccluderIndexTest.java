package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.render.globalIllumination.galerkin.GalerkinTestScene;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The box tree of the patches must find what a scan of every patch finds, in
the same order.
*/
class OccluderIndexTest {
    @Test
    void theQueryFindsTheSamePatchesAsAScan() {
        // Arrange: 60 unit squares spread over a plane, in an order that is not the one of space
        GalerkinTestScene scene = new GalerkinTestScene();
        for ( int i = 0; i < 60; i++ ) {
            final int k = (i * 37) % 60;
            scene.addFloor(2.0 * (k % 10), 3.0 * (k / 10), 0.1 * k, 1, 0.5, 0);
        }
        scene.buildMeshes();
        final OccluderIndex index = new OccluderIndex(scene.getMeshes());
        ArrayList<Integer> found = new ArrayList<>();
        ArrayList<Integer> buffer = new ArrayList<>();

        for ( int q = 0; q < 20; q++ ) {
            final Vector3Dd low = new Vector3Dd(1.3 * q - 4.0, 0.9 * q - 2.0, 0.0);
            final Vector3Dd high = new Vector3Dd(low.x() + 5.0, low.y() + 6.0, 4.0);
            final double margin = 0.05 * q;

            // Act
            index.query(low, high, margin, found, buffer);

            // Assert
            int n = 0;
            for ( int i = 0; i < 60; i++ ) {
                final AxisAlignedBoundingBox box = scene.getFaces().getBounds(i);
                final boolean meets = box.getMin().x() <= high.x() + margin && box.getMax().x() >= low.x() - margin
                    && box.getMin().y() <= high.y() + margin && box.getMax().y() >= low.y() - margin
                    && box.getMin().z() <= high.z() + margin && box.getMax().z() >= low.z() - margin;
                if ( meets ) {
                    expectTrue(n < found.size());
                    expectTrue(found.get(n) == i);
                    n++;
                }
            }
            expectEq(n, found.size());
        }
    }

    @Test
    void patchesOfTheSameCentreAreHalved() {
        // Arrange: 20 copies of one square, which no plane separates
        GalerkinTestScene scene = new GalerkinTestScene();
        for ( int i = 0; i < 20; i++ ) {
            scene.addFloor(0, 0, 0, 1, 0.5, 0);
        }
        scene.buildMeshes();
        final OccluderIndex index = new OccluderIndex(scene.getMeshes());
        ArrayList<Integer> found = new ArrayList<>();
        ArrayList<Integer> buffer = new ArrayList<>();

        // Act
        index.query(new Vector3Dd(0.2, 0.2, -1), new Vector3Dd(0.3, 0.3, 1), 0.0, found, buffer);

        // Assert
        expectEq(20, found.size());
        for ( int i = 0; i < 20; i++ ) {
            expectTrue(found.get(i) == i);
        }
    }

    @Test
    void anIndexWithoutPatchesFindsNothing() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        final OccluderIndex index = new OccluderIndex(scene.getMeshes());
        ArrayList<Integer> found = new ArrayList<>();
        ArrayList<Integer> buffer = new ArrayList<>();
        found.add(3);

        // Act
        index.query(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 1, 1), 1.0, found, buffer);

        // Assert
        expectEq(0, found.size());
    }
}
