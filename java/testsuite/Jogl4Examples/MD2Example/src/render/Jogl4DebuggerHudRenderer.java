package render;

import java.awt.Color;
import java.awt.Font;
import java.awt.Graphics2D;
import java.awt.RenderingHints;
import java.awt.image.BufferedImage;
import java.util.HashMap;
import java.util.Map;
import java.util.function.Consumer;

import com.jogamp.opengl.GL4;
import com.jogamp.opengl.GLAutoDrawable;

import model.DebuggerModel;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.surface.Md2Mesh;
import vsdk.toolkit.gui.viewer.md2.Md2ViewerCornerLabel;
import vsdk.toolkit.gui.viewer.md2.Md2ViewerSelectionGeometry;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.render.jogl.Jogl4ImageRenderer;

/**
The HUD of `Md2AssetViewer`: a black strip across the top of the viewport
with the selected animation on the left and the object the XYZ keys move on
the right and, when an element of the model is selected, a strip across the
bottom that describes it and a label at each of its vertices (red for the
emphasized one). `java.awt.Graphics2D` draws the texts on a `BufferedImage`,
whose pixels are copied into an `RGBImageUncompressed` that
`Jogl4ImageRenderer` draws in a viewport of its own. A text is painted again
only when it or its size changes.
*/
public class Jogl4DebuggerHudRenderer {
    private static final int HUD_HEIGHT = 64;
    private static final int HUD_LEFT = 16;
    private static final int HUD_BASELINE = 42;
    private static final int LABEL_HEIGHT = 24;
    private static final int LABEL_PADDING = 6;
    private static final int LABEL_BASELINE = 17;
    private static final int LABEL_OFFSET = 8;
    private static final int MAX_LABELS = 64;
    private static final Color LABEL_EMPHASIZED = new Color(0xb0, 0x00, 0x00);

    /** A text painted on an image, with the key of what was painted. */
    private static final class HudText {
        private final String key;
        private final RGBImageUncompressed image;

        private HudText(String key, RGBImageUncompressed image)
        {
            this.key = key;
            this.image = image;
        }
    }

    private final DebuggerModel model;
    private final Font hudFont;
    private final Font labelFont;
    private HudText top;
    private HudText bottom;
    private final Map<String, HudText> labels;

    public Jogl4DebuggerHudRenderer(DebuggerModel model)
    {
        this.model = model;
        this.hudFont = new Font("SansSerif", Font.BOLD, 20);
        this.labelFont = new Font("SansSerif", Font.BOLD, 16);
        this.labels = new HashMap<>();
    }

    public void init(GLAutoDrawable drawable)
    {
        // HUD images are painted when their texts are first drawn.
    }

    public void updateViewportSize(int width, int height)
    {
        // HUD images are painted again when their size changes.
    }

    public void draw(GLAutoDrawable drawable, Md2ViewerSelectionGeometry selection)
    {
        if ( drawable == null || model == null ) {
            return;
        }

        GL4 gl = drawable.getGL().getGL4();
        int[] viewport = new int[4];
        gl.glGetIntegerv(GL4.GL_VIEWPORT, viewport, 0);
        int x = viewport[0];
        int y = viewport[1];
        int width = Math.max(1, viewport[2]);
        int height = Math.max(1, viewport[3]);
        int stripHeight = Math.min(HUD_HEIGHT, height);

        if ( selection != null ) {
            model.getCamera().updateVectors();
            for ( Md2ViewerCornerLabel corner : selection.getCorners() ) {
                drawLabel(gl, x, y, width, height, corner.getPosition(),
                    corner.getText(), corner.isEmphasized());
            }
            bottom = strip(gl, bottom, width, stripHeight,
                selection.getDescription(), "");
            drawImage(gl, bottom.image, x, y);
        }
        top = strip(gl, top, width, stripHeight, animationMessage(),
            selectedObjectMessage());
        drawImage(gl, top.image, x, y + height - stripHeight);
        gl.glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
    }

    public void dispose(GLAutoDrawable drawable)
    {
        GL4 gl = drawable.getGL().getGL4();
        if ( top != null ) {
            Jogl4ImageRenderer.unload(gl, top.image);
        }
        if ( bottom != null ) {
            Jogl4ImageRenderer.unload(gl, bottom.image);
        }
        for ( HudText label : labels.values() ) {
            Jogl4ImageRenderer.unload(gl, label.image);
        }
        labels.clear();
        top = null;
        bottom = null;
    }

    private String animationMessage()
    {
        Md2Mesh md2Mesh = model.getMd2Mesh();
        int totalAnimations = Math.max(1, md2Mesh.getMaxAnimationInd() + 1);
        int selectedAnimation = Math.min(md2Mesh.getCurrentAnimationInd() + 1, totalAnimations);
        String animationName = md2Mesh.getNumFrames() > 0 ?
            md2Mesh.getAnimationName(md2Mesh.getCurrentAnimationInd()) : "";
        return "Selected animation [1, 2]: " + selectedAnimation + "/" + totalAnimations
            + " " + animationName.toUpperCase();
    }

    private String selectedObjectMessage()
    {
        return "Selected object to move with XYZ [3, 4]: " +
            (model.getSelectedObject() < 0 ? "Camera" : "Light " + (model.getSelectedObject() + 1));
    }

    /** A black strip with a text on the left and another on the right, painted again only when they change. */
    private HudText strip(GL4 gl, HudText current, int width, int height,
        String left, String right)
    {
        String key = width + "x" + height + "|" + left + "|" + right;
        if ( current != null && current.key.equals(key) ) {
            return current;
        }
        if ( current != null ) {
            Jogl4ImageRenderer.unload(gl, current.image);
        }
        RGBImageUncompressed image = paint(width, height, (g) -> {
            g.setColor(Color.BLACK);
            g.fillRect(0, 0, width, height);
            g.setColor(Color.WHITE);
            g.setFont(hudFont);
            g.drawString(left, HUD_LEFT, HUD_BASELINE);
            int rightX = Math.max(HUD_LEFT, width - HUD_LEFT -
                g.getFontMetrics().stringWidth(right));
            g.drawString(right, rightX, HUD_BASELINE);
        });
        return new HudText(key, image);
    }

    /** A label next to the projection of a vertex; none when the vertex or the label is out of the viewport. */
    private void drawLabel(GL4 gl, int x, int y, int width, int height,
        Vector3Dd position, String text, boolean emphasized)
    {
        Vector3Dd pixel = model.getCamera().projectPoint(position);
        if ( pixel == null ) {
            return;
        }
        HudText label = label(gl, text, emphasized);
        int left = (int)Math.round(pixel.x()) + LABEL_OFFSET;
        int labelBottom = height - (int)Math.round(pixel.y()) + LABEL_OFFSET;
        if ( left + label.image.getXSize() > width ||
             labelBottom + label.image.getYSize() > height ) {
            return;
        }
        drawImage(gl, label.image, x + left, y + labelBottom);
    }

    private HudText label(GL4 gl, String text, boolean emphasized)
    {
        String key = (emphasized ? "!" : " ") + text;
        HudText cached = labels.get(key);
        if ( cached != null ) {
            return cached;
        }
        if ( labels.size() >= MAX_LABELS ) {
            for ( HudText label : labels.values() ) {
                Jogl4ImageRenderer.unload(gl, label.image);
            }
            labels.clear();
        }
        BufferedImage measure = new BufferedImage(1, 1, BufferedImage.TYPE_INT_RGB);
        Graphics2D measureGraphics = measure.createGraphics();
        measureGraphics.setFont(labelFont);
        int width = measureGraphics.getFontMetrics().stringWidth(text) + 2 * LABEL_PADDING;
        measureGraphics.dispose();
        int height = LABEL_HEIGHT;
        RGBImageUncompressed image = paint(width, height, (g) -> {
            g.setColor(emphasized ? LABEL_EMPHASIZED : Color.BLACK);
            g.fillRect(0, 0, width, height);
            g.setColor(Color.WHITE);
            g.setFont(labelFont);
            g.drawString(text, LABEL_PADDING, LABEL_BASELINE);
        });
        HudText label = new HudText(key, image);
        labels.put(key, label);
        return label;
    }

    private static void drawImage(GL4 gl, RGBImageUncompressed image, int x, int y)
    {
        gl.glViewport(x, y, image.getXSize(), image.getYSize());
        Jogl4ImageRenderer.draw(gl, image);
    }

    private static RGBImageUncompressed paint(int width, int height,
        Consumer<Graphics2D> painter)
    {
        BufferedImage buffered = new BufferedImage(width, height,
            BufferedImage.TYPE_INT_RGB);
        Graphics2D g = buffered.createGraphics();
        g.setRenderingHint(
            RenderingHints.KEY_TEXT_ANTIALIASING,
            RenderingHints.VALUE_TEXT_ANTIALIAS_ON);
        painter.accept(g);
        g.dispose();

        RGBImageUncompressed image = new RGBImageUncompressed();
        image.init(width, height);
        for ( int row = 0; row < height; row++ ) {
            for ( int column = 0; column < width; column++ ) {
                int rgb = buffered.getRGB(column, row);
                byte r = (byte)((rgb >> 16) & 0xFF);
                byte gr = (byte)((rgb >> 8) & 0xFF);
                byte b = (byte)(rgb & 0xFF);
                image.putPixel(column, row, r, gr, b);
            }
        }
        return image;
    }
}
