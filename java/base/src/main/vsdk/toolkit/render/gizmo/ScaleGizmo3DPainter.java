package vsdk.toolkit.render.gizmo;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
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
    @param outRef receiver of the primitives
    @param gizmoRef gizmo, with its camera, transformation matrix and scale set
    */
    /// BORROW: `outRef`, `gizmoRef`: valid during the call.
    public static void paint(GizmoPrimitiveSink outRef, ScaleGizmo gizmoRef)
    {
        if ( outRef == null || gizmoRef == null ) {
            return;
        }
        /// BORROW: element of `elements`; valid in this method.
        for ( SimpleBody elementRef : gizmoRef.getElements() ) {
            /// BORROW: result of `SceneSolid.getGeometry`; valid in this method.
            Geometry gRef = elementRef.getGeometry();
            Matrix4x4d local = GizmoSolidTessellator.localTransform(elementRef);

            if ( gRef instanceof Cone ) {
                // A shaft: a cylinder (equal base and top radius) from the
                // local origin of the element, along its local +Z
                /// BORROW: `gRef`; valid in this method.
                Cone coneRef = (Cone)gRef;
                outRef.addStrip(GizmoSolidTessellator.buildShaftStrip(local,
                    coneRef.getBottomRadius(), coneRef.getTopRadius(), coneRef.getHeight()),
                    elementRef.getMaterial().getDiffuse(), 1.0);
            }
            else if ( gRef instanceof Box ) {
                for ( Vector3Dd[] face : GizmoSolidTessellator.buildBoxFaceStrips(
                          local, ((Box)gRef).getSize()) ) {
                    outRef.addStrip(face, elementRef.getMaterial().getDiffuse(), 1.0);
                }
            }
        }
        for ( ScaleGizmo.ContourSegment segment : gizmoRef.buildContourSegments() ) {
            outRef.addSegment(segment.start(), segment.end(), segment.color(),
                gizmoRef.getLineWidth(), CONTOUR_DEPTH_BIAS);
        }

        //- Interior of the handle selected, translucent over everything --
        for ( int group : ScaleGizmo.BAND_GROUPS ) {
            if ( gizmoRef.isBandHighlighted(group) ) {
                outRef.addStrip(gizmoRef.buildBandQuad(group),
                    ScaleGizmo.HANDLE_FILL_COLOR, HANDLE_OPACITY);
            }
        }
        if ( gizmoRef.isUniformHighlighted() ) {
            outRef.addTriangles(gizmoRef.buildUniformTriangles(),
                ScaleGizmo.HANDLE_FILL_COLOR, HANDLE_OPACITY);
        }
    }
}
