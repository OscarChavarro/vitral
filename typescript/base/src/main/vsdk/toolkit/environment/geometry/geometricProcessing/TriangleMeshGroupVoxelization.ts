import { Matrix4x4d } from "../../../mathCore/linealAlgebra/Matrix4x4d.js";
import type { ProgressMonitor } from "../../../gui/feedback/ProgressMonitor.js";
import { TriangleMeshGroup } from "../surface/TriangleMeshGroup.js";
import { VoxelVolume } from "../volume/VoxelVolume.js";
import { TriangleMeshVoxelization, type TriangleMeshVoxelizable } from "./TriangleMeshVoxelization.js";
export class TriangleMeshGroupVoxelization {
    /// BORROW: `reporterRef`: valid during the call
    public static doVoxelization(
        group: TriangleMeshGroup,
        volume: VoxelVolume,
        matrix: Matrix4x4d,
        reporterRef: ProgressMonitor | null,
    ): void {
        /// BORROW: element of `group.getMeshes()`; valid in this function
        for (const meshRef of group.getMeshes()) {
            if ("getNumTriangles" in meshRef && "getTriangleIndexes" in meshRef && "getVertexPositions" in meshRef)
                TriangleMeshVoxelization.doVoxelization(
                    meshRef as TriangleMeshVoxelizable,
                    volume,
                    matrix,
                    reporterRef,
                );
        }
    }
}
