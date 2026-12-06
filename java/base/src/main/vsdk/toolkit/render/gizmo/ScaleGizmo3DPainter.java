package vsdk.toolkit.render.gizmo;

import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.Cone;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.gui.gizmo.GizmoSolidTessellator;
import vsdk.toolkit.gui.gizmo.ScaleGizmo;

/**
Builds the world space primitives of a {@link ScaleGizmo} (see
`GizmoPrimitiveSink`), shared by its OpenGL and 2D presentations: the
shafts of the axes and the cubes at their tips (solid), the contour of the
flat handles (lines, each half edge with the color the gizmo gives it) and
the translucent interior of the handle selected.
*/
public class ScaleGizmo3DPainter
{
    /// Opacity of the interior of the flat handle currently selected
    public static final double HANDLE_OPACITY = 0.55;

    /// Depth bias (towards the viewer) of the contour of the flat handles,
    /// so the translucent interior of a selected handle does not z-fight
    /// with its own outline
    public static final double CONTOUR_DEPTH_BIAS = -0.0002;

    private ScaleGizmo3DPainter()
    {
    }

    /**
    @param out receiver of the primitives
    @param gizmo gizmo, with its camera, transformation matrix and scale set
    */
    public static void paint(GizmoPrimitiveSink out, ScaleGizmo gizmo)
    {
        if ( out == null || gizmo == null ) {
            return;
        }
        for ( SimpleBody element : gizmo.getElements() ) {
            Geometry g = element.getGeometry();
            Matrix4x4d local = GizmoSolidTessellator.localTransform(element);

            if ( g instanceof Cone ) {
                // A shaft: a cylinder (equal base and top radius) from the
                // local origin of the element, along its local +Z
                Cone cone = (Cone)g;
                out.addStrip(GizmoSolidTessellator.buildShaftStrip(local,
                    cone.getBottomRadius(), cone.getTopRadius(), cone.getHeight()),
                    element.getMaterial().getDiffuse(), 1.0);
            }
            else if ( g instanceof Box ) {
                for ( Vector3Dd[] face : GizmoSolidTessellator.buildBoxFaceStrips(
                          local, ((Box)g).getSize()) ) {
                    out.addStrip(face, element.getMaterial().getDiffuse(), 1.0);
                }
            }
        }
        for ( ScaleGizmo.ContourSegment segment : gizmo.buildContourSegments() ) {
            out.addSegment(segment.start(), segment.end(), segment.color(),
                gizmo.getLineWidth(), CONTOUR_DEPTH_BIAS);
        }

        //- Interior of the handle selected, translucent over everything --
        for ( int group : ScaleGizmo.BAND_GROUPS ) {
            if ( gizmo.isBandHighlighted(group) ) {
                out.addStrip(gizmo.buildBandQuad(group),
                    ScaleGizmo.HANDLE_FILL_COLOR, HANDLE_OPACITY);
            }
        }
        if ( gizmo.isUniformHighlighted() ) {
            out.addTriangles(gizmo.buildUniformTriangles(),
                ScaleGizmo.HANDLE_FILL_COLOR, HANDLE_OPACITY);
        }
    }
}
