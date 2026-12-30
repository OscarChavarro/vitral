// Basic java classes
import java.io.File;
import java.nio.file.Paths;

// AWT GUI java classes
import java.awt.BorderLayout;
import java.awt.Desktop;
import java.awt.Dimension;
import java.awt.GraphicsConfiguration;
import java.awt.GraphicsEnvironment;
import java.awt.Rectangle;
import java.awt.geom.AffineTransform;
import java.awt.event.KeyEvent;
import java.awt.event.KeyListener;
import java.awt.event.MouseEvent;
import java.awt.event.MouseListener;
import java.awt.event.MouseMotionListener;
import java.awt.event.MouseWheelEvent;
import java.awt.event.MouseWheelListener;
import java.awt.event.WindowAdapter;
import java.awt.event.WindowEvent;

// Swing GUI java classes
import javax.swing.JFrame;

// JOGL classes
import com.jogamp.opengl.GLCapabilities;
import com.jogamp.opengl.GLProfile;
import com.jogamp.opengl.awt.GLCanvas;

// VSDK classes
import vsdk.toolkit.io.geometry.EnvironmentPersistence;
import vsdk.toolkit.gui.camera.CameraController;
import vsdk.toolkit.gui.camera.CameraControllerOrbiter;
import vsdk.toolkit.gui.RendererConfigurationController;
import vsdk.toolkit.gui.AwtSystem;
import vsdk.toolkit.gui.WindowSystemOptions;
import vsdk.toolkit.common.commandLineOptions.CommandLineParseResult;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.render.LabelImageProvider;
import vsdk.toolkit.gui.tangibleInterfaces.TangibleInterfaceNetworkClient;

// Application classes
import animation.AnimationController;
import awt.FileSelectorDialog;
import gui.SolidTextureKeyboardInteractionTechniques;
import gui.SolidTextureMouseInteractionTechniques;
import gui.TangibleInterfaceInteractionTechniques;
import model.SolidTextureModel;
import options.SolidTextureExampleOptions;
import render.Jogl4DebuggerRenderer;

public class SolidTextureExample
    extends JFrame implements MouseListener, MouseMotionListener, MouseWheelListener, KeyListener {
    private static final String WINDOW_TITLE = "VITRAL mesh test - JOGL";

    private SolidTextureModel model;
    private CameraController cameraController;
    private RendererConfigurationController qualityController;
    private SolidTextureMouseInteractionTechniques mouseInteractionTechniques;
    private SolidTextureKeyboardInteractionTechniques keyboardInteractionTechniques;
    private GLCanvas canvas;
    private Jogl4DebuggerRenderer renderer;

    public SolidTextureExample(String fileName) {
        super(WINDOW_TITLE);
        File file = null;

        model = new SolidTextureModel();

        //-----------------------------------------------------------------
        if ( fileName == null ) {
            FileSelectorDialog selectorDialog = new FileSelectorDialog();
            file = selectorDialog.selectGeometryFile();
        }
        else {
            file = new File(fileName);
        }

        //-----------------------------------------------------------------
        if ( file != null ) {
            try {
                EnvironmentPersistence.importEnvironment(file, model.getScene());
                model.configureInitialViewAndLightToScene();
            }
            catch ( Exception ex ) {
                System.err.println("Failed to read file.");
                ex.printStackTrace();
                System.exit(0);
            }
        }
        else {
            System.err.println("File not specified");
            System.exit(0);
        }

        //-----------------------------------------------------------------
        GLCapabilities glCaps = new GLCapabilities(GLProfile.get(GLProfile.GL4));
        glCaps.setDepthBits(64);
        canvas = new GLCanvas(glCaps);

        canvas.addMouseListener(this);
        canvas.addMouseMotionListener(this);
        canvas.addKeyListener(this);
        AwtSystem.enableKeyboardInteraction(canvas);

        this.add(canvas, BorderLayout.CENTER);
        this.setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);

        cameraController = new CameraControllerOrbiter(model.getCamera());
        qualityController = new RendererConfigurationController(model.getQualitySelection());
        mouseInteractionTechniques = new SolidTextureMouseInteractionTechniques(cameraController);
        keyboardInteractionTechniques =
            new SolidTextureKeyboardInteractionTechniques(model, cameraController, qualityController);

        LabelImageProvider labelImageProvider = AwtSystem::calculateLabelImage;
        renderer = new Jogl4DebuggerRenderer(model, Paths.get("../../../../etc/glslShaders"),
            labelImageProvider);
        // Overlay texts (input gizmo boxes) follow the screen resolution
        GraphicsConfiguration configuration = GraphicsEnvironment
            .getLocalGraphicsEnvironment().getDefaultScreenDevice()
            .getDefaultConfiguration();
        Rectangle bounds = configuration.getBounds();
        AffineTransform transform = configuration.getDefaultTransform();
        renderer.getViewportSet().getElementScaler().setScreenResolution(
            (int)Math.round(bounds.width * transform.getScaleX()),
            (int)Math.round(bounds.height * transform.getScaleY()));
        canvas.addGLEventListener(renderer);

        AnimationController animationController = new AnimationController();
        animationController.start(model, canvas);
    }

    public SolidTextureModel getModel() {
        return model;
    }

    public Dimension getPreferredSize() {
        return new Dimension(640, 480);
    }

    public static void main(String[] args) {
        JFrame f;
        SolidTextureExample app;

        SolidTextureExampleOptions options = new SolidTextureExampleOptions();
        WindowSystemOptions windowOptions = new WindowSystemOptions(0, 0, WINDOW_TITLE, false);
        CommandLineParser parser = new CommandLineParser("SolidTextureExample", "[options] [FILE]");
        options.configure(parser);
        parser.addGroup(windowOptions);
        CommandLineParseResult result = parser.parse(args);
        int[] exitCode = {0};
        if ( CommandLineParser.reportOutcome(parser, result, exitCode) ) {
            System.exit(exitCode[0]);
        }
        options.takeOperands(result);

        app = new SolidTextureExample(options.getSceneFile());
        options.applyTo(app.getModel());
        System.out.println("Searching tangible interface server on " + app.getModel().getTangibleServiceUrl());

        TangibleInterfaceNetworkClient tangibleInterfaceClient =
            new TangibleInterfaceNetworkClient(app.getModel().getTangibleServiceUrl());
        tangibleInterfaceClient.addListener(
            new TangibleInterfaceInteractionTechniques(app.getModel(), app.canvas::repaint));
        tangibleInterfaceClient.run();

        f = app;

        f.addWindowListener(new WindowAdapter() {
            @Override
            public void windowOpened(WindowEvent e) {
                app.requestKeyboardFocus();
            }
        });
        f.pack();
        // A normal window covering the whole usable area of the desktop (not
        // full screen: menu bars, docks and task bars stay visible)
        f.setBounds(GraphicsEnvironment.getLocalGraphicsEnvironment()
            .getMaximumWindowBounds());
        AwtSystem.applyWindowSystemOptions(f, windowOptions);
        f.setVisible(true);
    }

    /**
    Asks the window manager to make this application the foreground one and
    gives the keyboard focus to the canvas, so key presses reach it without
    the user having to select the window first (i.e. when launched from a
    terminal, which otherwise keeps the focus).
    */
    private void requestKeyboardFocus() {
        if ( Desktop.isDesktopSupported() &&
             Desktop.getDesktop().isSupported(Desktop.Action.APP_REQUEST_FOREGROUND) ) {
            Desktop.getDesktop().requestForeground(true);
        }
        toFront();
        requestFocus();
        canvas.requestFocusInWindow();
    }

    public void mouseEntered(MouseEvent e) {
        canvas.requestFocusInWindow();
    }

    public void mouseExited(MouseEvent e) {
    }

    public void mousePressed(MouseEvent e) {
        if (mouseInteractionTechniques.processMousePressedEvent(AwtSystem.awt2vsdkEvent(e))) {
            canvas.repaint();
        }
    }

    public void mouseReleased(MouseEvent e) {
        if (mouseInteractionTechniques.processMouseReleasedEvent(AwtSystem.awt2vsdkEvent(e))) {
            canvas.repaint();
        }
    }

    public void mouseClicked(MouseEvent e) {
        if (mouseInteractionTechniques.processMouseClickedEvent(AwtSystem.awt2vsdkEvent(e))) {
            canvas.repaint();
        }
    }

    public void mouseMoved(MouseEvent e) {
        if (mouseInteractionTechniques.processMouseMovedEvent(AwtSystem.awt2vsdkEvent(e))) {
            canvas.repaint();
        }
    }

    public void mouseDragged(MouseEvent e) {
        if (mouseInteractionTechniques.processMouseDraggedEvent(AwtSystem.awt2vsdkEvent(e))) {
            canvas.repaint();
        }
    }

    public void mouseWheelMoved(MouseWheelEvent e) {
        if (mouseInteractionTechniques.processMouseWheelEvent(AwtSystem.awt2vsdkEvent(e))) {
            canvas.repaint();
        }
    }

    public void keyPressed(KeyEvent e) {
        if ( keyboardInteractionTechniques.processKeyPressedEvent(AwtSystem.awt2vsdkEvent(e)) ) {
            canvas.repaint();
        }
    }

    public void keyReleased(KeyEvent e) {
        if (keyboardInteractionTechniques.processKeyReleasedEvent(AwtSystem.awt2vsdkEvent(e))) {
            canvas.repaint();
        }
    }

    public void keyTyped(KeyEvent e) {
        ;
    }

    public GLCanvas getCanvas() {
        return canvas;
    }
}
