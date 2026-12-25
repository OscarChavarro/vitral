package vsdk.toolkit.environment.geometry.geometricProcessing;

import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.surface.FunctionalExplicitSurface;
import vsdk.toolkit.environment.geometry.surface.QuadMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMeshGroup;
import vsdk.toolkit.environment.geometry.surface.TriangleStripMesh;

public class GeometryTriangulator {
    /// BORROW: `geometryRef`: valid during the call.
    public static TriangleMeshGroup exportToTriangleMeshGroup(Geometry geometryRef)
    {
        if ( geometryRef == null ) {
            return null;
        }

        if ( geometryRef instanceof TriangleMeshGroup ) {
            return (TriangleMeshGroup)geometryRef;
        }
        if ( geometryRef instanceof TriangleMesh ) {
            /// OWN: returned to the caller.
            TriangleMeshGroup group = new TriangleMeshGroup();
            group.addMesh((TriangleMesh)geometryRef);
            return group;
        }
        if ( geometryRef instanceof QuadMesh ) {
            return ((QuadMesh)geometryRef).exportToTriangleMeshGroup();
        }
        /// BORROW: `stripsRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof TriangleStripMesh stripsRef ) {
            /// OWN: handed to `group`; null when there is no strip.
            TriangleMesh mesh = stripsRef.exportToTriangleMesh();
            if ( mesh == null ) {
                return null;
            }
            /// OWN: returned to the caller.
            TriangleMeshGroup group = new TriangleMeshGroup();
            group.addMesh(mesh);
            return group;
        }
        if ( geometryRef instanceof FunctionalExplicitSurface ) {
            /// OWN: returned to the caller.
            TriangleMeshGroup group = new TriangleMeshGroup();
            group.addMesh(((FunctionalExplicitSurface)geometryRef).getInternalTriangleMesh());
            return group;
        }

        return null;
    }
}
