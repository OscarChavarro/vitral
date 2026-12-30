package viewer;

// AWT GUI java classes
import java.awt.Component;
import java.awt.event.KeyEvent;
import java.awt.event.KeyListener;
import java.awt.event.MouseEvent;
import java.awt.event.MouseListener;
import java.awt.event.MouseMotionListener;
import java.awt.event.MouseWheelEvent;
import java.awt.event.MouseWheelListener;
import java.io.File;
import java.io.IOException;
import java.util.ArrayList;
import java.util.LinkedHashSet;
import java.util.List;

// JOGL classes
import com.jogamp.opengl.GL4;
import com.jogamp.opengl.GLAutoDrawable;
import com.jogamp.opengl.GLEventListener;

// VSDK classes
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.surface.Md2Mesh;
import vsdk.toolkit.gui.AwtSystem;
import vsdk.toolkit.gui.camera.CameraControllerOrbiter;
import vsdk.toolkit.gui.RendererConfigurationController;
import vsdk.toolkit.gui.controllers.GuiViewerCommandQueue;
import vsdk.toolkit.gui.controllers.GuiViewerController;
import vsdk.toolkit.gui.viewer.md2.Md2ViewerElementPath;
import vsdk.toolkit.gui.viewer.md2.Md2ViewerSelection;
import vsdk.toolkit.gui.viewer.md2.Md2ViewerSelectionGeometry;
import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.geometry.Md2Persistence;
import vsdk.toolkit.io.image.ImagePersistence;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.processing.ImageProcessing;

// Application
import animation.DebuggerAnimationController;
import gui.KeyboardInteractionTechniques;
import gui.MouseInteractionTechniques;
import model.DebuggerModel;
import render.Jogl4DebuggerRenderer;

/**
Shows a Quake II MD2 model with JOGL 4: the mesh lit by the first light, the
three lights as billboards, and a HUD with the animation and the object the
XYZ keys move. It is a component without a window: a `GLEventListener` that
any `GLCanvas` or `GLJPanel` can hold (`attachTo`), with the key and mouse
listeners of that component; `Md2MeshExample` is a host of it.

The host reads the model with `load`, from any `PersistenceElement` (a file,
or a `MonitoredPersistenceElement` that reports what is read). The skin is
the first of the candidate files (`skinCandidates`) that exists in the folder
of the model, corrected with a gamma of 2; a skin that cannot be decoded
becomes a test pattern, and a model without a skin found is drawn without
one.

The escape key is left to the host.

As a `GuiViewerController`, it shows the element of the model its host
selects (the paths of `Md2ViewerElementPath`): a triangle or an OpenGL command
is highlighted in red, the HUD describes it and labels its vertices, and the
camera moves to center it, keeping its direction and distance; the orbit then
turns around it. Selecting the whole model, or nothing, removes the highlight
and centers the camera on the model again. A command that arrives while a
file loads is applied when it is loaded.

Hosts in other threads or processes push their commands into
`getCommandQueue()`, which `display` applies once per frame; the methods of
`GuiViewerController` are meant for the thread that draws.

It comes from the former `Md2MeshExample` and mirrors `Md2AssetViewer` of the
TypeScript port (`typescript/webgl/src/main/vsdk/toolkit/gui/viewer/md2`).
*/
public class Md2AssetViewer implements GuiViewerController, GLEventListener,
    KeyListener, MouseListener, MouseMotionListener, MouseWheelListener {
    private static final double TEXTURE_GAMMA_CORRECTION = 2.0;
    private static final String[] SKIN_EXTENSIONS = {"jpg", "png", "pcx", "tga"};
    private static final double CAMERA_MOVE_MILLISECONDS = 250;
    private static final double CAMERA_MOVE_EPSILON = 1.0e-6;
    /** The vertical of MD2 models, which the camera keeps upright while it moves to a selection. */
    private static final Vector3Dd MODEL_UP = new Vector3Dd(0, 0, 1);

    /** An element the host asked for. */
    private static final class Request {
        private final String elementName;
        private final String type;

        private Request(String elementName, String type)
        {
            this.elementName = elementName;
            this.type = type;
        }
    }

    /** A move of the camera toward a selection, in progress. */
    private static final class CameraMove {
        private final long startNanoseconds;
        private final Vector3Dd fromFocus;
        private final Vector3Dd shift;
        private final Vector3Dd fromDirection;
        private final Vector3Dd turn;
        private final double angle;
        private final double distance;

        private CameraMove(long startNanoseconds, Vector3Dd fromFocus,
            Vector3Dd shift, Vector3Dd fromDirection, Vector3Dd turn,
            double angle, double distance)
        {
            this.startNanoseconds = startNanoseconds;
            this.fromFocus = fromFocus;
            this.shift = shift;
            this.fromDirection = fromDirection;
            this.turn = turn;
            this.angle = angle;
            this.distance = distance;
        }
    }

    private final DebuggerModel model;
    private final CameraControllerOrbiter orbiter;
    private final RendererConfigurationController qualityController;
    private final KeyboardInteractionTechniques keyboardInteractionTechniques;
    private final MouseInteractionTechniques mouseInteractionTechniques;
    private final Jogl4DebuggerRenderer renderer;
    private final DebuggerAnimationController animationController;
    private final GuiViewerCommandQueue commandQueue;

    private Component glComponent;
    private boolean glInitialized;
    private boolean rendererReset;
    private boolean disposed;
    private boolean loaded;
    private Request request;
    private CameraMove cameraMove;

    public Md2AssetViewer()
    {
        model = new DebuggerModel();
        orbiter = new CameraControllerOrbiter(model.getCamera());
        orbiter.setDeltaMovement(10);
        qualityController = new RendererConfigurationController(model.getQualitySelection());
        keyboardInteractionTechniques = new KeyboardInteractionTechniques(model);
        mouseInteractionTechniques = new MouseInteractionTechniques(model);
        renderer = new Jogl4DebuggerRenderer(model);
        animationController = new DebuggerAnimationController();
        commandQueue = new GuiViewerCommandQueue();
        glComponent = null;
        glInitialized = false;
        rendererReset = false;
        disposed = false;
        loaded = false;
        request = null;
        cameraMove = null;
    }

    /**
    Plugs the viewer into a JOGL component (a `GLCanvas` or a `GLJPanel`):
    its GL events, keys and mouse.
    */
    public <T extends Component & GLAutoDrawable> void attachTo(T canvas)
    {
        glComponent = canvas;
        canvas.addGLEventListener(this);
        canvas.addMouseListener(this);
        canvas.addMouseMotionListener(this);
        canvas.addMouseWheelListener(this);
        canvas.addKeyListener(this);
    }

    /** The queue whose commands `display` applies once per frame. */
    public GuiViewerCommandQueue getCommandQueue()
    {
        return commandQueue;
    }

    public DebuggerModel getModel()
    {
        return model;
    }

    /**
    Reads a model. Call it before the viewer is shown, or from the thread
    that draws.
    @param primary the model, read from its start; the caller closes it
    @param primaryName the file name of the model, without folders
    @param folder the folder of the model, where its skin is looked for;
    null for none
    @throws IOException when the model cannot be read or is not a Quake II
    MD2 model of version 8
    */
    public void load(PersistenceElement primary, String primaryName,
        File folder) throws IOException
    {
        animationController.stop();
        loaded = false;
        request = null;
        model.setSelection(null);
        Md2Mesh mesh = new Md2Mesh();
        boolean read;
        try {
            read = new Md2Persistence().read(primary, null, mesh);
        }
        catch ( java.io.EOFException e ) {
            throw new IOException("MD2 file \"" + primaryName + "\" ends before its data", e);
        }
        if ( !read || mesh.getNumFrames() == 0 ) {
            throw new IOException("\"" + primaryName + "\" is not a Quake II MD2 model of version 8");
        }
        Image skin = loadSkin(folder, primaryName, mesh.getSkinNames());
        if ( skin instanceof RGBImageUncompressed ) {
            ImageProcessing.gammaCorrection((RGBImageUncompressed)skin,
                TEXTURE_GAMMA_CORRECTION);
        }
        if ( skin != null ) {
            mesh.setSkins(new Image[] {skin});
        }
        mesh.setCurrentAnimationInd((short)0);
        model.setMd2Mesh(mesh);
        rendererReset = glInitialized;
        loaded = true;
        applyRequest();
        if ( glComponent != null && glInitialized ) {
            animationController.start(mesh, glComponent);
        }
        repaint();
    }

    @Override
    public void selectElement(String elementName, String type)
    {
        request = new Request(elementName, type);
        applyRequest();
    }

    @Override
    public void unselectAllElements()
    {
        request = null;
        applyRequest();
    }

    /** The candidate names of the skin: the names of the model, then the files named as the model. */
    public static List<String> skinCandidates(String primaryName, List<String> skinNames)
    {
        LinkedHashSet<String> candidates = new LinkedHashSet<>();
        for ( String name : skinNames ) {
            String fileName = name.substring(name.lastIndexOf('/') + 1);
            int dot = fileName.lastIndexOf('.');
            String base = dot < 0 ? fileName : fileName.substring(0, dot);
            candidates.add(fileName);
            for ( String extension : SKIN_EXTENSIONS ) {
                candidates.add(base + "." + extension);
            }
        }
        int dot = primaryName.lastIndexOf('.');
        String base = dot < 0 ? primaryName : primaryName.substring(0, dot);
        for ( String extension : SKIN_EXTENSIONS ) {
            candidates.add(base + "." + extension);
        }
        return new ArrayList<>(candidates);
    }

    private static Image loadSkin(File folder, String primaryName, List<String> skinNames)
    {
        if ( folder == null ) {
            return null;
        }
        File skinFile = null;
        for ( String candidate : skinCandidates(primaryName, skinNames) ) {
            File file = new File(folder, candidate);
            if ( file.isFile() ) {
                skinFile = file;
                break;
            }
        }
        if ( skinFile == null ) {
            return null;
        }
        try {
            return ImagePersistence.importRGB(skinFile);
        }
        catch ( Exception e ) {
            Logger.reportMessage(null, VSDK.WARNING, "Md2AssetViewer.loadSkin",
                "The skin could not be decoded, using a test pattern: " + e);
            RGBImageUncompressed pattern = new RGBImageUncompressed();
            pattern.init(64, 64);
            pattern.createTestPattern();
            return pattern;
        }
    }

    //= GLEventListener ======================================================

    @Override
    public void init(GLAutoDrawable drawable)
    {
        GL4 gl = drawable.getGL().getGL4();
        if ( gl.isGL4() ) {
            String version = gl.glGetString(GL4.GL_VERSION);
            String[] parts = version.split("[ .]", 3);
            try {
                int major = Integer.parseInt(parts[0]);
                int minor = Integer.parseInt(parts[1]);
                if ( major < 4 || (major == 4 && minor < 1) ) {
                    throw new IllegalStateException(
                        "Md2AssetViewer requires OpenGL 4.1+. Current context is " + version);
                }
            } catch ( RuntimeException ex ) {
                throw new IllegalStateException(
                    "Unable to parse OpenGL version string: " + version, ex);
            }
        }
        if ( glComponent == null && drawable instanceof Component ) {
            glComponent = (Component)drawable;
        }
        renderer.init(drawable);
        glInitialized = true;
        rendererReset = false;
        if ( loaded && glComponent != null &&
             animationController.getAnimatedMesh() != model.getMd2Mesh() ) {
            animationController.start(model.getMd2Mesh(), glComponent);
        }
    }

    @Override
    public void display(GLAutoDrawable drawable)
    {
        if ( disposed ) {
            return;
        }
        commandQueue.applyPending(this);
        if ( rendererReset ) {
            renderer.dispose(drawable);
            renderer.init(drawable);
            rendererReset = false;
        }
        stepCameraMove();
        renderer.display(drawable);
    }

    @Override
    public void reshape(GLAutoDrawable drawable, int x, int y, int width, int height)
    {
        renderer.reshape(drawable, width, height);
    }

    @Override
    public void dispose(GLAutoDrawable drawable)
    {
        disposed = true;
        cameraMove = null;
        animationController.stop();
        renderer.dispose(drawable);
        glInitialized = false;
    }

    //= Selection ============================================================

    /** Shows the element of the last command of the host, once the model is loaded. */
    private void applyRequest()
    {
        if ( !loaded || disposed ) {
            return;
        }
        Request current = request;
        if ( current == null || Md2ViewerElementPath.isRoot(current.elementName) ) {
            model.setSelection(null);
            moveCameraTo(new Vector3Dd(), null);
            repaint();
            return;
        }
        Md2Mesh mesh = model.getMd2Mesh();
        Md2ViewerSelection selection = Md2ViewerElementPath.parse(current.elementName,
            current.type, mesh);
        model.setSelection(selection);
        Md2ViewerSelectionGeometry geometry = selection == null ? null :
            Md2ViewerSelectionGeometry.build(mesh, selection);
        if ( geometry != null ) {
            moveCameraTo(geometry.getCenter(), geometry.getNormal());
        }
        repaint();
    }

    /**
    Moves the camera, keeping its distance to the point of interest, until it
    looks at the target, which the orbit then turns around. With a facing
    direction, it also turns around the target until it looks at it from that
    side, against that direction; without one, it keeps its direction. The
    camera is kept upright, with the vertical of the model up; looking along
    it, the camera keeps the side it had.
    */
    private void moveCameraTo(Vector3Dd target, Vector3Dd facing)
    {
        cameraMove = null;
        Camera camera = model.getCamera();
        Vector3Dd fromFocus = orbiter.getPointOfInterest();
        Vector3Dd fromPosition = new Vector3Dd(camera.getPosition());
        double distance = fromPosition.distance(fromFocus);
        if ( distance < CAMERA_MOVE_EPSILON ) {
            return;
        }
        Vector3Dd fromDirection = fromPosition.subtract(fromFocus).multiply(1 / distance);
        Vector3Dd toDirection = facing != null ? facing : fromDirection;
        double angle = Math.acos(Math.max(-1, Math.min(1, fromDirection.dotProduct(toDirection))));
        Vector3Dd shift = target.subtract(fromFocus);
        if ( shift.length() < CAMERA_MOVE_EPSILON && angle < CAMERA_MOVE_EPSILON ) {
            return;
        }
        Vector3Dd turn = turnAxis(fromDirection, toDirection);
        cameraMove = new CameraMove(System.nanoTime(), fromFocus, shift,
            fromDirection, turn, angle, distance);
    }

    /** Places the camera where the move in progress is at this time. */
    private void stepCameraMove()
    {
        CameraMove move = cameraMove;
        if ( move == null ) {
            return;
        }
        double elapsed = (System.nanoTime() - move.startNanoseconds) / 1.0e6;
        double s = Math.min(1, elapsed / CAMERA_MOVE_MILLISECONDS);
        double eased = s * (2 - s);
        Camera camera = model.getCamera();
        Vector3Dd focus = move.fromFocus.add(move.shift.multiply(eased));
        Vector3Dd direction = move.fromDirection
            .multiply(Math.cos(eased * move.angle))
            .add(move.turn.multiply(Math.sin(eased * move.angle)));
        camera.setPosition(focus.add(direction.multiply(move.distance)));
        camera.setFocusedPositionMaintainingOrthogonality(focus);
        camera.setUpMaintainingOrthogonality(MODEL_UP);
        orbiter.setPointOfInterest(focus);
        if ( s < 1 ) {
            repaint();
        }
        else {
            cameraMove = null;
        }
    }

    /**
    @return the unit vector perpendicular to `from`, in the plane of `from`
    and `to`, toward `to`; any perpendicular one when they are parallel
    */
    private static Vector3Dd turnAxis(Vector3Dd from, Vector3Dd to)
    {
        Vector3Dd toward = to.subtract(from.multiply(from.dotProduct(to)));
        if ( toward.length() > CAMERA_MOVE_EPSILON ) {
            return toward.normalized();
        }
        Vector3Dd axis = Math.abs(from.x()) < 0.9 ? new Vector3Dd(1, 0, 0) : new Vector3Dd(0, 1, 0);
        return from.crossProduct(axis).normalized();
    }

    private void repaint()
    {
        if ( glComponent != null ) {
            glComponent.repaint();
        }
    }

    //= Mouse ================================================================

    @Override
    public void mouseEntered(MouseEvent e) {
        vsdk.toolkit.gui.MouseEvent mouseEvent = AwtSystem.awt2vsdkEvent(e);
        mouseInteractionTechniques.processMouseEnteredEvent(mouseEvent);
        e.getComponent().requestFocusInWindow();
    }

    @Override
    public void mouseExited(MouseEvent e) {
        vsdk.toolkit.gui.MouseEvent mouseEvent = AwtSystem.awt2vsdkEvent(e);
        mouseInteractionTechniques.processMouseExitedEvent(mouseEvent);
    }

    @Override
    public void mousePressed(MouseEvent e) {
        vsdk.toolkit.gui.MouseEvent mouseEvent = AwtSystem.awt2vsdkEvent(e);
        if (mouseInteractionTechniques.processMousePressedEvent(mouseEvent)) {
            repaint();
        }
        if (orbiter.processMousePressedEvent(mouseEvent)) {
            repaint();
        }
    }

    @Override
    public void mouseReleased(MouseEvent e) {
        vsdk.toolkit.gui.MouseEvent mouseEvent = AwtSystem.awt2vsdkEvent(e);
        if (mouseInteractionTechniques.processMouseReleasedEvent(mouseEvent)) {
            repaint();
        }
        if (orbiter.processMouseReleasedEvent(mouseEvent)) {
            repaint();
        }
    }

    @Override
    public void mouseClicked(MouseEvent e) {
        vsdk.toolkit.gui.MouseEvent mouseEvent = AwtSystem.awt2vsdkEvent(e);
        if (mouseInteractionTechniques.processMouseClickedEvent(mouseEvent)) {
            repaint();
        }
        if (orbiter.processMouseClickedEvent(mouseEvent)) {
            repaint();
        }
    }

    @Override
    public void mouseMoved(MouseEvent e) {
        vsdk.toolkit.gui.MouseEvent mouseEvent = AwtSystem.awt2vsdkEvent(e);
        if (mouseInteractionTechniques.processMouseMovedEvent(mouseEvent)) {
            repaint();
        }
        if (orbiter.processMouseMovedEvent(mouseEvent)) {
            repaint();
        }
    }

    @Override
    public void mouseDragged(MouseEvent e) {
        vsdk.toolkit.gui.MouseEvent mouseEvent = AwtSystem.awt2vsdkEvent(e);
        if (mouseInteractionTechniques.processMouseDraggedEvent(mouseEvent)) {
            repaint();
        }
        if (orbiter.processMouseDraggedEvent(mouseEvent)) {
            repaint();
        }
    }

    @Override
    public void mouseWheelMoved(MouseWheelEvent e) {
        vsdk.toolkit.gui.MouseEvent mouseEvent = AwtSystem.awt2vsdkEvent(e);
        if (mouseInteractionTechniques.processMouseWheelEvent(mouseEvent)) {
            repaint();
        }
        if (orbiter.processMouseWheelEvent(mouseEvent)) {
            repaint();
        }
    }

    //= Keys =================================================================

    @Override
    public void keyPressed(KeyEvent e) {
        vsdk.toolkit.gui.KeyEvent keyEvent = AwtSystem.awt2vsdkEvent(e);
        if ( keyEvent.getKeycode() == vsdk.toolkit.gui.KeyEvent.KEY_ESC ) {
            return;
        }

        if ( keyboardInteractionTechniques.processKeyPressedEvent(keyEvent) ) {
            repaint();
        }
        boolean redirectToCamera = !(KeyboardInteractionTechniques.isMovementKey(keyEvent) &&
            model.getSelectedObject() >= 0);
        if ( redirectToCamera && orbiter.processKeyPressedEvent(keyEvent) ) {
            repaint();
        }
        if ( qualityController.processKeyPressedEvent(keyEvent) ) {
            repaint();
        }
    }

    @Override
    public void keyReleased(KeyEvent e) {
        vsdk.toolkit.gui.KeyEvent keyEvent = AwtSystem.awt2vsdkEvent(e);

        if (keyboardInteractionTechniques.processKeyReleasedEvent(keyEvent)) {
            repaint();
        }
        if (orbiter.processKeyReleasedEvent(keyEvent)) {
            repaint();
        }
        if (qualityController.processKeyReleasedEvent(keyEvent)) {
            repaint();
        }
    }

    @Override
    public void keyTyped(KeyEvent e) {
    }
}
