package vsdk.toolkit.render.gizmo;

import java.util.ArrayList;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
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
    @param out receiver of the primitives
    @param gizmo gizmo, with its camera and transformation matrix set
    */
    public static void paint(GizmoPrimitiveSink out, TranslateGizmo gizmo)
    {
        if ( out == null || gizmo == null ) {
            return;
        }
        ArrayList<SimpleBody> elements = gizmo.getElements3dsmax();

        //- Opaque elements -----------------------------------------------
        for ( TranslateGizmoLineSegment segment : gizmo.getLineSegments() ) {
            Vector3Dd[] strip = gizmo.buildLineStrip(segment);
            if ( strip != null ) {
                out.addStrip(strip, segment.color(), 1.0);
            }
        }
        for ( SimpleBody element : elements ) {
            Geometry g = element.getGeometry();
            if ( g instanceof Cone ) {
                addCone(out, element, (Cone)g);
            }
        }

        //- Translucent elements ------------------------------------------
        for ( SimpleBody element : elements ) {
            Geometry g = element.getGeometry();
            if ( g instanceof Box ) {
                Box box = (Box)g;
                out.addStrip(GizmoSolidTessellator.buildPlaneQuad(
                    GizmoSolidTessellator.localTransform(element),
                    box.getSize().x(), box.getSize().y()),
                    element.getMaterial().getDiffuse(),
                    element.getMaterial().getOpacity());
            }
        }
    }

    /**
    A cone whose base is at the position of the element, pointing to the
    local +Z direction of the element: its side and its darker base.
    */
    private static void addCone(GizmoPrimitiveSink out, SimpleBody element,
                                Cone cone)
    {
        double radius = cone.getBottomRadius();
        ColorRgb c = element.getMaterial().getDiffuse();
        Matrix4x4d local = GizmoSolidTessellator.localTransform(element);
        ColorRgb dark = new ColorRgb(c.r()*CONE_BASE_SHADE,
            c.g()*CONE_BASE_SHADE, c.b()*CONE_BASE_SHADE);
        Vector3Dd[] baseFan = GizmoSolidTessellator.buildConeBaseFan(local, radius);
        Vector3Dd[] perimeter = new Vector3Dd[baseFan.length - 1];

        System.arraycopy(baseFan, 1, perimeter, 0, perimeter.length);
        out.addFanTriangles(GizmoSolidTessellator.buildConeSideFan(
            local, radius, cone.getHeight()), c, 1.0);
        out.addPolygon(perimeter, dark, 1.0);
    }
}
