package vsdk.toolkit.environment.geometry.geometricProcessing;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.geometry.surface.FunctionalExplicitSurface;
import vsdk.toolkit.environment.geometry.volume.VoxelVolume;
import vsdk.toolkit.gui.feedback.ProgressMonitor;

public class FunctionalExplicitSurfaceVoxelization {
    /// BORROW: `reporterRef`: valid during the call.
    public static void doVoxelization(
        FunctionalExplicitSurface surface, VoxelVolume vv, Matrix4x4d M, ProgressMonitor reporterRef)
    {
        TriangleMeshVoxelization.doVoxelization(
            surface.getInternalTriangleMesh(), vv, M, reporterRef);
    }
}
