package vsdk.toolkit.render.gizmo;

import java.util.ArrayList;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.Cone;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.gui.gizmo.GizmoSolidTessellator;
import vsdk.toolkit.gui.gizmo.TranslateGizmo;
import vsdk.toolkit.gui.gizmo.TranslateGizmoLineSegment;

/**
Builds the world space primitives of a {@link TranslateGizmo} (see
`GizmoPrimitiveSink`), shared by its OpenGL and 2D presentations:

- The lines of the axes and of the plane handles, as triangle strips facing
  the camera, so they have the width given by `TranslateGizmo.getLineWidth`.
- The heads of the axes, as cones (see `GizmoSolidTessellator`) with a
  darker base.
- The plane handle selected, as a translucent quad.
*/
public class TranslateGizmo3DPainter
{
    /// Factor of the color of a cone that gives the color of its base
    public static final double CONE_BASE_SHADE = 0.5;

    private TranslateGizmo3DPainter()
    {
    }

    /**
    @param outRef receiver of the primitives
    @param gizmoRef gizmo, with its camera and transformation matrix set
    */
    /// BORROW: `outRef`, `gizmoRef`: valid during the call.
    public static void paint(GizmoPrimitiveSink outRef, TranslateGizmo gizmoRef)
    {
        if ( outRef == null || gizmoRef == null ) {
            return;
        }
        ArrayList<SimpleBody> elements = gizmoRef.getElements3dsmax();

        //- Opaque elements -----------------------------------------------
        for ( TranslateGizmoLineSegment segment : gizmoRef.getLineSegments() ) {
            Vector3Dd[] strip = gizmoRef.buildLineStrip(segment);
            if ( strip != null ) {
                outRef.addStrip(strip, segment.color(), 1.0);
            }
        }
        /// BORROW: element of `elements`; valid in this method.
        for ( SimpleBody elementRef : elements ) {
            /// BORROW: result of `SceneSolid.getGeometry`; valid in this method.
            Geometry gRef = elementRef.getGeometry();
            if ( gRef instanceof Cone ) {
                addCone(outRef, elementRef, (Cone)gRef);
            }
        }

        //- Translucent elements ------------------------------------------
        /// BORROW: element of `elements`; valid in this method.
        for ( SimpleBody elementRef : elements ) {
            /// BORROW: result of `SceneSolid.getGeometry`; valid in this method.
            Geometry gRef = elementRef.getGeometry();
            if ( gRef instanceof Box ) {
                /// BORROW: result of `SceneSolid.getGeometry`; valid in this method.
                Box boxRef = (Box)gRef;
                outRef.addStrip(GizmoSolidTessellator.buildPlaneQuad(
                    GizmoSolidTessellator.localTransform(elementRef),
                    boxRef.getSize().x(), boxRef.getSize().y()),
                    elementRef.getMaterial().getDiffuse(),
                    elementRef.getMaterial().getOpacity());
            }
        }
    }

    /**
    A cone whose base is at the position of the element, pointing to the
    local +Z direction of the element: its side and its darker base.
    */
    /// BORROW: `outRef`, `elementRef`, `coneRef`: valid during the call.
    private static void addCone(GizmoPrimitiveSink outRef, SimpleBody elementRef,
                                Cone coneRef)
    {
        double radius = coneRef.getBottomRadius();
        ColorRgb c = elementRef.getMaterial().getDiffuse();
        Matrix4x4d local = GizmoSolidTessellator.localTransform(elementRef);
        ColorRgb dark = new ColorRgb(c.r()*CONE_BASE_SHADE,
            c.g()*CONE_BASE_SHADE, c.b()*CONE_BASE_SHADE);
        Vector3Dd[] baseFan = GizmoSolidTessellator.buildConeBaseFan(local, radius);
        Vector3Dd[] perimeter = new Vector3Dd[baseFan.length - 1];

        System.arraycopy(baseFan, 1, perimeter, 0, perimeter.length);
        outRef.addFanTriangles(GizmoSolidTessellator.buildConeSideFan(
            local, radius, coneRef.getHeight()), c, 1.0);
        outRef.addPolygon(perimeter, dark, 1.0);
    }
}
