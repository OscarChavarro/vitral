import { Geometry } from "../Geometry.js";
import { FunctionalExplicitSurface } from "../surface/FunctionalExplicitSurface.js";
import { QuadMesh } from "../surface/QuadMesh.js";
import { TriangleMesh } from "../surface/TriangleMesh.js";
import { TriangleMeshGroup } from "../surface/TriangleMeshGroup.js";
import { TriangleStripMesh } from "../surface/TriangleStripMesh.js";

export class GeometryTriangulator {
    /// BORROW: `geometryRef`: valid during the call
    /// OWN (return): new group, or null; the caller owns it, except for a `TriangleMeshGroup`, which is returned itself
    /// and stays with its owner
    public static exportToTriangleMeshGroup(geometryRef: Geometry | null): TriangleMeshGroup | null {
        if (geometryRef === null) return null;
        if (geometryRef instanceof TriangleMeshGroup) return geometryRef;
        /// OWN: returned to the caller
        const group = new TriangleMeshGroup();
        if (geometryRef instanceof TriangleMesh) group.addMesh(geometryRef);
        else if (geometryRef instanceof QuadMesh) return geometryRef.exportToTriangleMeshGroup();
        else if (geometryRef instanceof TriangleStripMesh) {
            /// OWN: released at the end of this function
            const mesh = geometryRef.exportToTriangleMesh();
            if (mesh === null) {
                return null;
            }
            group.addMesh(mesh);
        } else if (geometryRef instanceof FunctionalExplicitSurface)
            group.addMesh(geometryRef.getInternalTriangleMesh());
        else return null;
        return group;
    }
}
