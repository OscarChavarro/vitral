package vsdk.toolkit.render.gizmo;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.Cone;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.gui.gizmo.TranslateGizmo;
import vsdk.toolkit.gui.gizmo.TranslateGizmoLineSegment;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the primitives of the translate gizmo, shared by its OpenGL and 2D
presentations, and the labels its 2D painter adds.
*/
class TranslateGizmo3DPainterTest
{
    private static TranslateGizmo createGizmo()
    {
        TranslateGizmo gizmo = new TranslateGizmo(GizmoPainterFixtures.createCamera());

        gizmo.setTransformationMatrix(new Matrix4x4d());
        return gizmo;
    }

    @Test
    void given_gizmo_when_painted_then_hasLinesConesAndPlaneHandles()
    {
        // 1. Arrange
        TranslateGizmo gizmo = createGizmo();
        Gizmo3DDrawList list = new Gizmo3DDrawList();
        int lines = 0;
        int cones = 0;
        int opaqueBoxes = 0;
        int translucentBoxes = 0;

        for ( TranslateGizmoLineSegment segment : gizmo.getLineSegments() ) {
            if ( gizmo.buildLineStrip(segment) != null ) {
                lines++;
            }
        }
        for ( SimpleBody element : gizmo.getElements3dsmax() ) {
            if ( element.getGeometry() instanceof Cone ) {
                cones++;
            }
            else if ( element.getGeometry() instanceof Box ) {
                if ( element.getMaterial().getOpacity() < 1.0 ) {
                    translucentBoxes++;
                }
                else {
                    opaqueBoxes++;
                }
            }
        }

        // Action
        TranslateGizmo3DPainter.paint(list, gizmo);

        // Assert
        assertThat(lines).isGreaterThan(0);
        assertThat(cones).isEqualTo(3);
        assertThat(GizmoPainterFixtures.count(list,
            Gizmo3DDrawList.Kind.TRIANGLE_STRIP, false)).isEqualTo(lines + opaqueBoxes);
        assertThat(GizmoPainterFixtures.count(list,
            Gizmo3DDrawList.Kind.TRIANGLE_STRIP, true)).isEqualTo(translucentBoxes);
        // The side and the base of each cone
        assertThat(GizmoPainterFixtures.count(list,
            Gizmo3DDrawList.Kind.TRIANGLE_FAN, false)).isEqualTo(2 * cones);
    }

    @Test
    void given_gizmo_when_painted_then_theBaseOfEachConeIsDarker()
    {
        // 1. Arrange
        TranslateGizmo gizmo = createGizmo();
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        TranslateGizmo3DPainter.paint(list, gizmo);

        // Assert
        // Fans come in pairs: the side, then the base
        Gizmo3DDrawList.Primitive side = null;
        int pairs = 0;
        for ( Gizmo3DDrawList.Primitive p : list.getPrimitives() ) {
            if ( p.getKind() != Gizmo3DDrawList.Kind.TRIANGLE_FAN ) {
                continue;
            }
            if ( side == null ) {
                side = p;
                continue;
            }
            ColorRgb c = side.getColor(0);
            ColorRgb base = p.getColor(0);
            assertThat(base.r()).isCloseTo(c.r() * TranslateGizmo3DPainter.CONE_BASE_SHADE, offset(1e-9));
            assertThat(base.g()).isCloseTo(c.g() * TranslateGizmo3DPainter.CONE_BASE_SHADE, offset(1e-9));
            assertThat(base.b()).isCloseTo(c.b() * TranslateGizmo3DPainter.CONE_BASE_SHADE, offset(1e-9));
            side = null;
            pairs++;
        }
        assertThat(pairs).isEqualTo(3);
    }

    @Test
    void given_gizmo_when_painted2D_then_projectsTheSamePrimitivesAndThreeLabels()
    {
        // 1. Arrange
        TranslateGizmo gizmo = createGizmo();
        Gizmo2DDrawList flat = new Gizmo2DDrawList();
        Gizmo2DDrawList labels = new Gizmo2DDrawList();

        // Action
        TranslateGizmo2DPainter.paint(flat, gizmo,
            GizmoPainterFixtures.createCamera(), GizmoPainterFixtures.createScaler());
        TranslateGizmo2DPainter.paintLabels(labels, gizmo,
            GizmoPainterFixtures.createCamera(), GizmoPainterFixtures.createScaler());

        // Assert
        assertThat(GizmoPainterFixtures.countLabels(flat)).isEqualTo(3);
        assertThat(flat.getPrimitivesInDrawingOrder().size()).isGreaterThan(3);
        assertThat(labels.getPrimitivesInDrawingOrder()).hasSize(3);
        assertThat(labels.getPrimitivesInDrawingOrder())
            .extracting(Gizmo2DDrawList.Primitive::getText)
            .containsExactlyInAnyOrder("X", "Y", "Z");
    }
}
