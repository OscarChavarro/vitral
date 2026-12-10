// Java Awt/Swing classes
import java.awt.BorderLayout;
import java.awt.Dimension;
import java.awt.event.KeyEvent;
import java.awt.event.KeyListener;
import java.awt.event.MouseEvent;
import java.awt.event.MouseListener;
import java.awt.event.MouseMotionListener;
import java.awt.event.MouseWheelEvent;
import java.awt.event.MouseWheelListener;
import java.io.IOException;

import javax.swing.JFrame;
import javax.swing.Timer;
import javax.swing.WindowConstants;

// JOGL classes
import com.jogamp.opengl.GL4;
import com.jogamp.opengl.GLAutoDrawable;
import com.jogamp.opengl.GLCapabilities;
import com.jogamp.opengl.GLEventListener;
import com.jogamp.opengl.GLProfile;
import com.jogamp.opengl.awt.GLCanvas;

// VitralSDK classes
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.gui.AwtSystem;
import vsdk.toolkit.render.jogl.Jogl4Renderer;

import viewer.DoomMapViewer;

/*
A window that shows the maps of a WAD file with `DoomMapViewer`:

    DoomExample [file.wad] [--map name] [--sky flat] [--sky-texture name]

- `file.wad`: the WAD file; without it, `etc/wad/doom.wad`. VITRAL has no
  WAD files: copy yours to `etc/wad` (doom.wad, or freedoom1.wad of Freedoom,
  https://freedoom.github.io/).
- `--map name`: the first map to show (E1M1, MAP01); without it, the first
  map of the file.
- `--sky flat`: the flat of the ceilings of the sky, which are not drawn;
  F_SKY1 without it (Hexen: F_SKY, Strife: F_SKY001).
- `--sky-texture name`: the sky texture of every map; without it, the one
  of the Doom engine for each map (Strife: SKYMNT02).

The player walks on the map, without a game: no weapon, no doors that open,
no exits; it goes through the lines with a sector behind them (the doors),
and only the one sided walls stop it. Page Down and Page Up change the map,
going round; Shift-2 and Shift-1 go to the next and the previous map, and
stop at the last and the first one. The function keys change the
configuration of the renderer (F8 or T: textures); Escape ends it. Tab goes
to the free camera over the map, where a yellow arrow shows where the player
is and where it looks.
*/
public class DoomExample implements
    GLEventListener,
    KeyListener,
    MouseListener,
    MouseMotionListener,
    MouseWheelListener
{
    private static final String ASSETS_PATH = "../../../../";
    private static final int WINDOW_WIDTH = 960;
    private static final int WINDOW_HEIGHT = 600;
    /// The frames per second while the camera moves: twice the tics of the engine
    private static final double FRAMES_PER_SECOND = 70.0;

    /**
    The command line, parsed
    */
    private static class Options
    {
        private String wadPath;
        private String mapName;
        private String skyFlat;
        private String skyTexture;
        private boolean valid;

        Options(String[] args)
        {
            wadPath = ASSETS_PATH + "etc/wad/doom.wad";
            mapName = "";
            skyFlat = "F_SKY1";
            skyTexture = "";
            valid = true;
            for ( int i = 0; i < args.length; i++ ) {
                final String argument = args[i];
                if ( argument.equals("--map") && i + 1 < args.length ) {
                    mapName = args[++i];
                }
                else if ( argument.equals("--sky") && i + 1 < args.length ) {
                    skyFlat = args[++i];
                }
                else if ( argument.equals("--sky-texture") && i + 1 < args.length ) {
                    skyTexture = args[++i];
                }
                else if ( argument.startsWith("--") ) {
                    valid = false;
                }
                else {
                    wadPath = argument;
                }
            }
        }

        String getWadPath() { return wadPath; }
        String getMapName() { return mapName; }
        String getSkyFlat() { return skyFlat; }
        String getSkyTexture() { return skyTexture; }
        boolean isValid() { return valid; }
    }

    private final DoomMapViewer viewer;
    private final long startNanoseconds;
    private boolean closing;
    private GLCanvas canvas;
    private JFrame frame;
    private Timer timer;

    private DoomExample(DoomMapViewer inViewer)
    {
        viewer = inViewer;
        startNanoseconds = System.nanoTime();
        closing = false;
    }

    private static void reportError(String message)
    {
        Logger.reportMessage("DoomExample", Logger.ERROR, "DoomExample", message);
    }

    private void fillGUIWithCanvas()
    {
        GLProfile profile = GLProfile.get(GLProfile.GL4);
        GLCapabilities caps = new GLCapabilities(profile);
        caps.setDepthBits(24);
        canvas = new GLCanvas(caps);
        canvas.addGLEventListener(this);
        canvas.addMouseListener(this);
        canvas.addMouseMotionListener(this);
        canvas.addMouseWheelListener(this);
        canvas.addKeyListener(this);
        canvas.setFocusable(true);
    }

    public static void main(String[] args)
    {
        final Options options = new Options(args);
        if ( !options.isValid() ) {
            reportError("Usage: DoomExample [file.wad] [--map name] [--sky flat] [--sky-texture name]");
            System.exit(2);
        }
        if ( !Jogl4Renderer.verifyOpenGLAvailability() ) {
            reportError("Failed to load OpenGL 4");
            System.exit(1);
        }

        DoomMapViewer viewer = null;
        try {
            viewer = new DoomMapViewer(options.getWadPath(), options.getMapName(),
                options.getSkyFlat(), options.getSkyTexture());
        }
        catch ( IOException e ) {
            reportError("Input/Output error: " + e.getMessage() +
                ". VITRAL has no WAD files: copy yours to etc/wad");
            System.exit(1);
        }
        catch ( IllegalStateException e ) {
            reportError(e.getMessage());
            System.exit(1);
        }

        DoomExample instance = new DoomExample(viewer);
        instance.fillGUIWithCanvas();

        instance.frame = new JFrame(viewer.getTitle());
        instance.frame.add(instance.canvas, BorderLayout.CENTER);
        instance.frame.setDefaultCloseOperation(WindowConstants.DO_NOTHING_ON_CLOSE);
        Dimension size = new Dimension(WINDOW_WIDTH, WINDOW_HEIGHT);
        instance.frame.setSize(size);
        instance.frame.addKeyListener(instance);
        instance.frame.addWindowListener(new java.awt.event.WindowAdapter() {
            @Override
            public void windowClosing(java.awt.event.WindowEvent e)
            {
                instance.requestClose();
            }
        });
        instance.frame.setVisible(true);
        instance.canvas.requestFocusInWindow();

        // In GAME_MODE the player moves with the time: a frame at least
        // each tic of the engine
        instance.timer = new Timer((int)(1000.0 / FRAMES_PER_SECOND), (e) -> {
            if ( instance.viewer.isAnimated() ) {
                instance.canvas.repaint();
            }
        });
        instance.timer.start();
    }

    /**
    The time since the program started, in seconds
    */
    private double currentTime()
    {
        return (System.nanoTime() - startNanoseconds) / 1.0e9;
    }

    @Override
    public void display(GLAutoDrawable drawable)
    {
        GL4 gl = drawable.getGL().getGL4();
        if ( viewer.isAnimated() ) {
            viewer.tick(currentTime());
        }
        viewer.display(gl);
    }

    @Override
    public void init(GLAutoDrawable drawable)
    {
    }

    @Override
    public void dispose(GLAutoDrawable drawable)
    {
        viewer.dispose(drawable.getGL().getGL4());
    }

    @Override
    public void reshape(GLAutoDrawable drawable, int x, int y, int xSize, int ySize)
    {
        viewer.reshape(drawable.getGL().getGL4(), xSize, ySize);
    }

    @Override
    public void mouseEntered(MouseEvent e)
    {
        canvas.requestFocusInWindow();
    }

    @Override
    public void mouseExited(MouseEvent e)
    {
    }

    @Override
    public void mousePressed(MouseEvent e)
    {
        viewer.mousePressed(AwtSystem.awt2vsdkEvent(e));
        canvas.repaint();
    }

    @Override
    public void mouseReleased(MouseEvent e)
    {
        viewer.mouseReleased(AwtSystem.awt2vsdkEvent(e));
        canvas.repaint();
    }

    @Override
    public void mouseClicked(MouseEvent e)
    {
        viewer.mouseClicked(AwtSystem.awt2vsdkEvent(e));
        canvas.repaint();
    }

    @Override
    public void mouseMoved(MouseEvent e)
    {
        viewer.mouseMoved(AwtSystem.awt2vsdkEvent(e));
        canvas.repaint();
    }

    @Override
    public void mouseDragged(MouseEvent e)
    {
        viewer.mouseDragged(AwtSystem.awt2vsdkEvent(e));
        canvas.repaint();
    }

    @Override
    public void mouseWheelMoved(MouseWheelEvent e)
    {
        viewer.mouseWheelMoved(AwtSystem.awt2vsdkEvent(e));
        canvas.repaint();
    }

    /**
    The viewer handles the keys with the OpenGL context current, as changing
    the map releases the GPU copies of the previous one
    */
    @Override
    public void keyPressed(KeyEvent e)
    {
        if ( e.getKeyCode() == KeyEvent.VK_ESCAPE ) {
            requestClose();
            return;
        }
        final vsdk.toolkit.gui.KeyEvent event = AwtSystem.awt2vsdkEvent(e);
        canvas.invoke(true, (drawable) -> {
            try {
                viewer.keyPressed(drawable.getGL().getGL4(), event);
            }
            catch ( IOException ioException ) {
                Logger.reportMessage("DoomExample", Logger.ERROR, "DoomExample",
                    "Input/Output error: " + ioException.getMessage());
            }
            return true;
        });
        frame.setTitle(viewer.getTitle());
        canvas.repaint();
    }

    @Override
    public void keyReleased(KeyEvent e)
    {
        viewer.keyReleased(AwtSystem.awt2vsdkEvent(e));
        canvas.repaint();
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

        if ( timer != null ) {
            timer.stop();
        }

        if ( canvas != null ) {
            canvas.destroy();
        }

        if ( frame != null ) {
            frame.dispose();
        }

        System.exit(0);
    }
}
