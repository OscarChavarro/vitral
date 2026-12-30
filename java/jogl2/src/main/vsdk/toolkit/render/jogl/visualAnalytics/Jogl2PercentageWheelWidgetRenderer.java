//= References:                                                             =
//= [.wGOOD2014] "Good Infographics", example available at                  =
//= http://awesome.good.is/transparency/web/1010/political-climate-chart/   =
//=     interactive.html                                                    =

package vsdk.toolkit.render.jogl.visualAnalytics;

// Java Swing/Awt classes
import java.awt.Font;
import com.jogamp.opengl.util.awt.TextRenderer;
import com.jogamp.opengl.GL2;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.gui.AwtSystem;
import vsdk.toolkit.gui.visualAnalytics.PercentageWheelWidget;
import vsdk.toolkit.render.LabelImageCache;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.jogl.Jogl2Renderer;
import vsdk.toolkit.render.jogl.gizmo.Jogl2Gizmo3DDrawListRenderer;
import vsdk.toolkit.render.visualAnalytics.PercentageWheelWidgetPainter;

/**
Draws a `PercentageWheelWidget` in OpenGL immediate mode: the wheel built by
`PercentageWheelWidgetPainter`, and its texts, laid out by the same painter,
with the JOGL `TextRenderer`.
*/
public class Jogl2PercentageWheelWidgetRenderer extends Jogl2Renderer {
    private static final TextRenderer joglTextRendererSmall;
    private static final TextRenderer joglTextRendererBig;
    private static final int fontSize =
        PercentageWheelWidgetPainter.SECTOR_TEXT_FONT_SIZE;
    // Measures the characters of the sector texts
    private static final LabelImageCache characterMeasurer;
    /// Depth of the texts over the wheel
    private static final double TEXT_DEPTH = 0.004;

    static {
        joglTextRendererSmall = new TextRenderer(new Font("Arial", Font.PLAIN, fontSize), true, true);
        joglTextRendererBig = new TextRenderer(new Font("Arial", Font.PLAIN, fontSize*3), true, true);
        characterMeasurer = new LabelImageCache(AwtSystem::calculateLabelImage);
    }

    private static void
    drawCharJOGL(GL2 gl, PercentageWheelWidgetPainter.TextPlacement text)
    {
        TextRenderer r = text.isBig() ? joglTextRendererBig : joglTextRendererSmall;

        gl.glMatrixMode(GL2.GL_PROJECTION);
        gl.glPushMatrix();
        gl.glMatrixMode(GL2.GL_MODELVIEW);
        gl.glPushMatrix();
        gl.glTranslated(text.getX(), text.getY(), TEXT_DEPTH);
        gl.glRotated(text.getRotation(), 0, 0, -1);
        gl.glScaled(text.getScale(), text.getScale(), 1);

        r.begin3DRendering();
        r.setColor((float)text.getColor().r(), (float)text.getColor().g(),
            (float)text.getColor().b(), 1.0f);
        r.draw3D(text.getText(), 0.0f, 0.0f, 0.0f, 0.05f);
        r.endRendering();

        gl.glMatrixMode(GL2.GL_MODELVIEW);
        gl.glPopMatrix();
        gl.glMatrixMode(GL2.GL_PROJECTION);
        gl.glPopMatrix();
        gl.glMatrixMode(GL2.GL_MODELVIEW);
    }

    /**
    Draws widget on current OpenGL context.
    @param gl OpenGL/JOGL context
    @param widget Widget to be drawn
    */
    public static void draw(GL2 gl, PercentageWheelWidget widget)
    {
        Vector3Dd pos = widget.getPosition();
        double s = widget.getScale();
        Gizmo3DDrawList wheel = new Gizmo3DDrawList();

        gl.glPushMatrix();
        gl.glPushAttrib(GL2.GL_DEPTH_BITS | GL2.GL_TEXTURE_2D );
        gl.glDisable(GL2.GL_TEXTURE_2D);
        gl.glDisable(GL2.GL_DEPTH_TEST);

        // Wheel, in the space of the widget
        gl.glLoadIdentity();
        gl.glTranslated(pos.x(), pos.y(), pos.z());
        gl.glScaled(s, s, 1);
        PercentageWheelWidgetPainter.paintWheel(wheel, widget);
        Jogl2Gizmo3DDrawListRenderer.drawWithCurrentMatrices(gl, wheel);

        // Texts
        gl.glLoadIdentity();
        gl.glTranslated(pos.x(), pos.y(), pos.z());
        gl.glScaled(s, s, s);
        for ( PercentageWheelWidgetPainter.TextPlacement text :
              PercentageWheelWidgetPainter.layoutSectorTexts(widget,
                  characterMeasurer) ) {
            drawCharJOGL(gl, text);
        }
        for ( PercentageWheelWidgetPainter.TextPlacement text :
              PercentageWheelWidgetPainter.layoutTitle(widget) ) {
            drawCharJOGL(gl, text);
        }

        gl.glPopAttrib();
        gl.glPopMatrix();
    }
}
