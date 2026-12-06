package vsdk.toolkit.render.jogl;

// Java basic classes
import java.util.ArrayList;

// JOGL classes
import com.jogamp.opengl.GL2;

// VSDK classes
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.gui.HudIcon;

/**
Draws `HudIcon`s over the viewport, each one with its image at its position.
*/
public class Jogl2HudIconRenderer extends Jogl2Renderer {

    public static void draw(GL2 gl, ArrayList<HudIcon> hudIcons, Camera camera) {
        int i;

        for (i = 0; i < hudIcons.size(); i++) {
            HudIcon icon = hudIcons.get(i);
            drawImageOn2DWindow(gl, icon.getImage(), camera, icon.getX(), icon.getY());
        }
    }
}
