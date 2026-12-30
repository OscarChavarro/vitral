import java.awt.BorderLayout;
import java.util.ArrayList;
import java.awt.Dimension;
import java.awt.event.KeyEvent;
import java.awt.event.KeyListener;
import java.awt.event.MouseEvent;
import java.awt.event.MouseListener;
import java.awt.event.MouseMotionListener;
import java.awt.event.MouseWheelEvent;
import java.awt.event.MouseWheelListener;
import java.awt.event.WindowAdapter;
import java.awt.event.WindowEvent;

import javax.swing.JFrame;
import javax.swing.SwingUtilities;
import javax.swing.Timer;
import javax.swing.WindowConstants;

import com.jogamp.opengl.GL4;
import com.jogamp.opengl.GLAutoDrawable;
import com.jogamp.opengl.GLCapabilities;
import com.jogamp.opengl.GLEventListener;
import com.jogamp.opengl.GLProfile;
import com.jogamp.opengl.awt.GLCanvas;

import gui.Animation;
import gui.ShadersKeyboardInteractionTechniques;
import gui.ShadersMouseInteractionTechniques;
import model.ShaderOperationMode;
import model.ShadersModel;
import options.ShadersExampleOptions;
import render.JogHudRenderer;
import render.SoftwareRaycaster;
import vsdk.toolkit.common.commandLineOptions.CommandLineParseResult;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.gui.AwtSystem;
import vsdk.toolkit.gui.WindowSystemOptions;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.light.AmbientLight;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.render.jogl.Jogl4CameraRenderer;
import vsdk.toolkit.render.jogl.Jogl4GeometryRenderer;
import vsdk.toolkit.render.jogl.Jogl4ImageRenderer;
import vsdk.toolkit.render.jogl.Jogl4Renderer;
import vsdk.toolkit.render.jogl.volume.Jogl4SphereRenderer;

public class ShadersExample extends JFrame implements
    GLEventListener,
    MouseListener,
    MouseMotionListener,
    MouseWheelListener,
    KeyListener
{
    private static final int WINDOW_WIDTH = 1100;
    private static final int WINDOW_HEIGHT = 900;
    private static final double FULL_ROTATION_RADIANS = 2.0 * Math.PI;
    private static final double LIGHT_ROTATION_PERIOD_SECONDS = 8.0;
    private static final double LIGHT_ANGULAR_SPEED_RAD_PER_SECOND =
        FULL_ROTATION_RADIANS / LIGHT_ROTATION_PERIOD_SECONDS;

    private ShadersModel model;
    private ShadersKeyboardInteractionTechniques keyboardInteractionTechniques;
    private ShadersMouseInteractionTechniques mouseInteractionTechniques;
    private Animation animation;
    private Timer animationTimer;
    private SoftwareRaycaster softwareRaycaster;
    private JogHudRenderer hudRenderer;

    private GLCanvas canvas;
    private ShaderOperationMode lastRenderingMode;
    private double lightAnimationAngleRadians;
    private long lastLightTickNanos;

    private boolean closing;
    private boolean glResourcesReleased;

    public ShadersExample()
    {
        super("VITRAL JOGL4 Shaders Example");

        GLProfile profile = GLProfile.get(GLProfile.GL4);
        GLCapabilities caps = new GLCapabilities(profile);
        caps.setDepthBits(32);
        canvas = new GLCanvas(caps);

        canvas.addGLEventListener(this);
        canvas.addMouseListener(this);
        canvas.addMouseMotionListener(this);
        canvas.addMouseWheelListener(this);
        canvas.addKeyListener(this);
        canvas.setFocusable(true);

        add(canvas, BorderLayout.CENTER);
        setDefaultCloseOperation(WindowConstants.DO_NOTHING_ON_CLOSE);
        addWindowListener(new WindowAdapter() {
            @Override
            public void windowClosing(WindowEvent e)
            {
                requestClose();
            }
        });

        createModel();
    }

    private void createModel()
    {
        model = ShadersModel.createDefault();
        keyboardInteractionTechniques = new ShadersKeyboardInteractionTechniques();
        mouseInteractionTechniques = new ShadersMouseInteractionTechniques();
        animation = new Animation();
        softwareRaycaster = new SoftwareRaycaster();
        hudRenderer = new JogHudRenderer();
        lastRenderingMode = model.getRenderingMode();
        lightAnimationAngleRadians = 0.0;
        lastLightTickNanos = -1L;
        animationTimer = new Timer(Animation.FRAME_DELAY_MILLIS, e -> {
            animation.tick(model);
            animateLightIfNeeded();
            softwareRaycaster.invalidateSnapshot();
            if ( model.getRenderingMode() == ShaderOperationMode.SOFTWARE ) {
                renderSoftwareFrame();
            }
            if ( canvas != null ) {
                canvas.repaint();
            }
        });
        animationTimer.setCoalesce(true);
    }

    @Override
    public Dimension getPreferredSize()
    {
        return new Dimension(WINDOW_WIDTH, WINDOW_HEIGHT);
    }

    /**
    Gives to the model of the window the settings of the options that were
    given
    */
    private void applyOptions(ShadersExampleOptions options)
    {
        OfflineControl.applyModelOptions(model, options);
        if ( options.isMethodGiven() ) {
            model.setRenderingMode(options.getMethod());
        }
        model.setShowHud(options.isHudShown());
    }

    public static void main(String[] args)
    {
        ShadersExampleOptions options = new ShadersExampleOptions();
        WindowSystemOptions windowOptions = new WindowSystemOptions(WINDOW_WIDTH, WINDOW_HEIGHT,
            "VITRAL JOGL4 Shaders Example", false);
        CommandLineParser parser = new CommandLineParser("ShadersExample", "[options]");
        options.configure(parser);
        parser.addGroup(windowOptions);
        CommandLineParseResult result = parser.parse(args);
        options.checkCombinations(result);
        int[] exitCode = {0};
        if ( CommandLineParser.reportOutcome(parser, result, exitCode) ) {
            System.exit(exitCode[0]);
        }

        if ( options.isOffline() ) {
            OfflineControl.run(options);
            return;
        }

        if ( !Jogl4Renderer.verifyOpenGLAvailability() ) {
            System.out.println("Can not start OpenGL/JOGL.");
            return;
        }

        SwingUtilities.invokeLater(() -> {
            ShadersExample app = new ShadersExample();
            app.applyOptions(options);
            app.pack();
            AwtSystem.applyWindowSystemOptions(app, windowOptions);
            app.setVisible(true);
            app.canvas.requestFocusInWindow();
        });
    }

    @Override
    public void init(GLAutoDrawable drawable)
    {
        GL4 gl = drawable.getGL().getGL4();
        int[] major = new int[1];
        int[] minor = new int[1];
        gl.glGetIntegerv(GL4.GL_MAJOR_VERSION, major, 0);
        gl.glGetIntegerv(GL4.GL_MINOR_VERSION, minor, 0);

        if ( major[0] < 4 || (major[0] == 4 && minor[0] < 1) ) {
            throw new IllegalStateException(
                "ShadersExample requires OpenGL 4.1+. Current context is "
                    + major[0] + "." + minor[0]);
        }
    }

    @Override
    public void display(GLAutoDrawable drawable)
    {
        GL4 gl = drawable.getGL().getGL4();

        gl.glEnable(GL4.GL_DEPTH_TEST);
        gl.glClearColor(0, 0, 0, 1);
        gl.glClear(GL4.GL_COLOR_BUFFER_BIT | GL4.GL_DEPTH_BUFFER_BIT);

        Matrix4x4d modelRotation = new Matrix4x4d().axisRotation(
            model.getSphereRotationAngleRadians(),
            0.0,
            0.0,
            1.0);

        if ( model.getRenderingMode() == ShaderOperationMode.SOFTWARE ) {
            if ( lastRenderingMode != ShaderOperationMode.SOFTWARE ) {
                softwareRaycaster.invalidateSnapshot();
            }
            if ( !model.isAnimationEnabled() ) {
                // Keep CPU and GPU paths aligned: same camera + same model transform.
                softwareRaycaster.render(
                    model,
                    model.getCamera(),
                    modelRotation);
            }
            drawSoftwareHud(gl, model.getSoftwareFrameImage());
            hudRenderer.draw(gl, model);
            lastRenderingMode = ShaderOperationMode.SOFTWARE;
            return;
        }
        lastRenderingMode = ShaderOperationMode.OPENGL_4_1;

        if ( model.getGeometryFixture() != null ) {
            // The drawable mesh of the geometry the software path traces,
            // under its lights: a white ambient light and the point light
            ArrayList<Light> lights = new ArrayList<Light>();
            lights.add(new AmbientLight(new ColorRgb(1, 1, 1)));
            lights.add(model.getLight());
            Jogl4GeometryRenderer.draw(
                gl,
                model.getGeometryFixture().getDrawableMesh(),
                model.getCamera(),
                lights,
                model.getActiveMaterialForCurrentShading(),
                model.getQuality(),
                null,
                null,
                modelRotation);
        }
        else {
            // The lights of the software path: a white ambient light and the point light
            ArrayList<Light> lights = new ArrayList<Light>();
            lights.add(new AmbientLight(new ColorRgb(1, 1, 1)));
            lights.add(model.getLight());
            Jogl4SphereRenderer.draw(
                gl,
                model.getSphere(),
                model.getCamera(),
                lights,
                model.getActiveMaterialForCurrentShading(),
                model.getQuality(),
                model.getTextureMap(),
                model.getBumpMapHeightRgb(),
                modelRotation,
                model.getSphereMeridians(),
                model.getSphereParallels());
        }
        hudRenderer.draw(gl, model);
    }

    @Override
    public void dispose(GLAutoDrawable drawable)
    {
        GL4 gl = drawable.getGL().getGL4();
        if ( !glResourcesReleased ) {
            if ( animationTimer != null ) {
                animationTimer.stop();
            }
            Jogl4SphereRenderer.dispose(gl);
            Jogl4GeometryRenderer.dispose(gl);
            Jogl4ImageRenderer.unload(gl, model.getTextureMap());
            Jogl4ImageRenderer.unload(gl, model.getBumpMapHeightRgb());
            Jogl4ImageRenderer.unload(gl, model.getSoftwareFrameImage());
            Jogl4ImageRenderer.dispose(gl);
            Jogl4CameraRenderer.dispose(gl);
            if ( hudRenderer != null ) {
                hudRenderer.dispose();
            }
            glResourcesReleased = true;
        }
    }

    @Override
    public void reshape(GLAutoDrawable drawable, int x, int y, int width, int height)
    {
        GL4 gl = drawable.getGL().getGL4();
        int surfaceWidth = Math.max(1, drawable.getSurfaceWidth());
        int surfaceHeight = Math.max(1, drawable.getSurfaceHeight());
        gl.glViewport(0, 0, surfaceWidth, surfaceHeight);
        Image previousSoftwareImage = model.getSoftwareFrameImage();
        model.updateSoftwareViewportAndCamera(surfaceWidth, surfaceHeight);
        softwareRaycaster.invalidateSnapshot();
        if ( previousSoftwareImage != null &&
             previousSoftwareImage != model.getSoftwareFrameImage() ) {
            Jogl4ImageRenderer.unload(gl, previousSoftwareImage);
        }
    }

    @Override
    public void mouseEntered(MouseEvent e)
    {
        mouseInteractionTechniques.processMouseEntered(canvas);
    }

    @Override
    public void mouseExited(MouseEvent e)
    {
        mouseInteractionTechniques.processMouseExited();
    }

    @Override
    public void mousePressed(MouseEvent e)
    {
        if ( mouseInteractionTechniques.processMousePressed(model, e) ) {
            canvas.repaint();
        }
    }

    @Override
    public void mouseReleased(MouseEvent e)
    {
        if ( mouseInteractionTechniques.processMouseReleased(model, e) ) {
            canvas.repaint();
        }
    }

    @Override
    public void mouseClicked(MouseEvent e)
    {
        if ( mouseInteractionTechniques.processMouseClicked(model, e) ) {
            canvas.repaint();
        }
    }

    @Override
    public void mouseMoved(MouseEvent e)
    {
        if ( mouseInteractionTechniques.processMouseMoved(model, e) ) {
            canvas.repaint();
        }
    }

    @Override
    public void mouseDragged(MouseEvent e)
    {
        if ( mouseInteractionTechniques.processMouseDragged(model, e) ) {
            canvas.repaint();
        }
    }

    @Override
    public void mouseWheelMoved(MouseWheelEvent e)
    {
        if ( mouseInteractionTechniques.processMouseWheelMoved(model, e) ) {
            canvas.repaint();
        }
    }

    @Override
    public void keyPressed(KeyEvent e)
    {
        vsdk.toolkit.gui.KeyEvent event = AwtSystem.awt2vsdkEvent(e);
        if ( keyboardInteractionTechniques.processPressed(
            event,
            model,
            new ShadersKeyboardInteractionTechniques.Actions() {
                @Override
                public void requestExit()
                {
                    requestClose();
                }

                @Override
                public void animationStateChanged()
                {
                    if ( model.isAnimationEnabled() ||
                         model.isLightAnimationEnabled() ) {
                        animation.reset();
                        animationTimer.start();
                    }
                    else {
                        animationTimer.stop();
                        animation.reset();
                    }
                }

            }) ) {
            canvas.repaint();
        }
    }

    @Override
    public void keyReleased(KeyEvent e)
    {
        if ( keyboardInteractionTechniques.processReleased(
            AwtSystem.awt2vsdkEvent(e),
            model) ) {
            canvas.repaint();
        }
    }

    @Override
    public void keyTyped(KeyEvent e)
    {
    }

    private void requestClose()
    {
        if ( closing ) {
            return;
        }
        closing = true;

        Runnable shutdown = () -> {
            if ( animationTimer != null ) {
                animationTimer.stop();
            }
            setVisible(false);
            if ( canvas != null ) {
                try {
                    canvas.destroy();
                }
                catch (Throwable ignored) {
                }
            }
            if ( isDisplayable() ) {
                super.dispose();
            }
            System.exit(0);
        };

        if ( SwingUtilities.isEventDispatchThread() ) {
            shutdown.run();
        }
        else {
            SwingUtilities.invokeLater(shutdown);
        }
    }

    private void drawSoftwareHud(GL4 gl, Image image)
    {
        if ( image == null ) {
            return;
        }

        // Force texture re-upload because the underlying RGB image buffer is
        // rewritten by the software raytracer every frame.
        Jogl4ImageRenderer.unload(gl, image);
        Jogl4ImageRenderer.draw(gl, image);
    }

    private void renderSoftwareFrame()
    {
        Matrix4x4d modelRotation = new Matrix4x4d().axisRotation(
            model.getSphereRotationAngleRadians(),
            0.0,
            0.0,
            1.0);
        softwareRaycaster.render(model, model.getCamera(), modelRotation);
    }

    private void animateLightIfNeeded()
    {
        if ( !model.isLightAnimationEnabled() ) {
            lastLightTickNanos = -1L;
            return;
        }

        long now = System.nanoTime();
        if ( lastLightTickNanos < 0L ) {
            lastLightTickNanos = now;
            return;
        }

        double elapsedSeconds = (now - lastLightTickNanos) / 1_000_000_000.0;
        lastLightTickNanos = now;
        if ( elapsedSeconds < 0.0 ) {
            return;
        }
        if ( elapsedSeconds > 0.25 ) {
            elapsedSeconds = 0.25;
        }

        lightAnimationAngleRadians +=
            LIGHT_ANGULAR_SPEED_RAD_PER_SECOND * elapsedSeconds;
        Matrix4x4d rotation = new Matrix4x4d().axisRotation(
            lightAnimationAngleRadians,
            0.0,
            -1.0,
            0.0);
        Vector3Dd baseLightPosition = new Vector3Dd(1.0, -3.0, 1.0);
        model.getLight().setPosition(rotation.multiply(baseLightPosition));
    }
}
