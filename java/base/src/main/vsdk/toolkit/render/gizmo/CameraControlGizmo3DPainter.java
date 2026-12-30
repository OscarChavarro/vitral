package vsdk.toolkit.render.gizmo;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.gui.gizmo.CameraControlGizmo;

/**
Presentation decisions of a {@link CameraControlGizmo} (a ViewCube) for the
renderers that draw it in 3D, with a depth buffer of its own over its HUD
area: its parts are lit surfaces (see `createPartsQuality`), and the edges of
their boundary representations are lines slightly towards the viewer (see
`paintEdges`), so the surfaces hide the edges behind them but not their own.
Its labels are the ones of `CameraControlGizmo2DPainter.paintLabels`.
*/
public class CameraControlGizmo3DPainter
{
    /// Depth bias (towards the viewer) of the edges, so they are not hidden
    /// by the faces they belong to
    public static final double EDGE_DEPTH_BIAS = -0.0005;

    private CameraControlGizmo3DPainter()
    {
    }

    /**
    @return the configuration the parts of the gizmo are drawn with:
    Gouraud shaded surfaces, without wires, textures nor normals
    */
    public static RendererConfiguration createPartsQuality()
    {
        RendererConfiguration quality = new RendererConfiguration();

        quality.setSurfaces(true);
        quality.setWires(false);
        quality.setTexture(false);
        quality.setBumpMap(false);
        quality.setNormals(false);
        quality.setShadingType(RendererConfiguration.SHADING_TYPE_GOURAUD);
        return quality;
    }

    /**
    Adds the edges of the parts of the gizmo (see
    `CameraControlGizmo.getEdgeSegments`), in the space of its HUD camera,
    with its line color.
    @param outRef receiver of the primitives
    @param gizmoRef gizmo to present
    @param lineWidth width of the edges, in pixels
    */
    /// BORROW: `outRef`, `gizmoRef`: valid during the call.
    public static void paintEdges(GizmoPrimitiveSink outRef, CameraControlGizmo gizmoRef,
                                  double lineWidth)
    {
        if ( outRef == null || gizmoRef == null || !gizmoRef.isVisible() ) {
            return;
        }
        ColorRgb lineColor = gizmoRef.getLineColor();

        for ( int p = 0; p < CameraControlGizmo.NUMBER_OF_PARTS; p++ ) {
            float[] positions = gizmoRef.getEdgeSegments(p);

            for ( int i = 0; i + 5 < positions.length; i += 6 ) {
                outRef.addSegment(
                    new Vector3Dd(positions[i], positions[i + 1], positions[i + 2]),
                    new Vector3Dd(positions[i + 3], positions[i + 4], positions[i + 5]),
                    lineColor, lineWidth, EDGE_DEPTH_BIAS);
            }
        }
    }
}
