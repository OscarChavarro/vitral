// Java Awt/Swing classes
import java.awt.BorderLayout;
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
import java.util.HashMap;
import java.util.Map;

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
import vsdk.toolkit.common.commandLineOptions.CommandLineParseResult;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.gui.AwtSystem;
import vsdk.toolkit.gui.WindowSystemOptions;
import vsdk.toolkit.gui.controllers.GuiViewerCommand;
import vsdk.toolkit.gui.controllers.GuiViewerCommandFilePoller;
import vsdk.toolkit.gui.controllers.GuiViewerCommandQueue;
import vsdk.toolkit.gui.controllers.GuiViewerController;
import vsdk.toolkit.gui.viewer.doom.DoomViewerElementPath;
import vsdk.toolkit.gui.viewer.doom.DoomViewerPaletteSelection;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.geometry.doom.wad.WadArchivePersistence;
import vsdk.toolkit.io.geometry.doom.wad.WadDirectory;
import vsdk.toolkit.io.geometry.doom.wad.WadLump;
import vsdk.toolkit.io.image.doom.DoomPalettePersistence;
import vsdk.toolkit.media.RGBColorPalette;
import vsdk.toolkit.render.jogl.Jogl4RGBColorPaletteRenderer;
import vsdk.toolkit.render.jogl.Jogl4Renderer;

import viewer.DoomMapViewer;

/*
A window that shows the maps of a WAD file with `DoomMapViewer`:

    DoomExample [file.wad] [--map name] [--sky flat] [--sky-texture name]
        [--select path] [--select-type type] [--commands file]

- `file.wad`: the WAD file; without it, `etc/wad/doom.wad`. VITRAL has no
  WAD files: copy yours to `etc/wad` (doom.wad, or freedoom1.wad of Freedoom,
  https://freedoom.github.io/).
- `--map name`: the first map to show (E1M1, MAP01); without it, the first
  map of the file.
- `--sky flat`: the flat of the ceilings of the sky, which are not drawn;
  F_SKY1 without it (Hexen: F_SKY, Strife: F_SKY001).
- `--sky-texture name`: the sky texture of every map; without it, the one
  of the Doom engine for each map (Strife: SKYMNT02).
- `--select path`, `--select-type type`: a `selectElement` command applied
  at start; `--commands file`: a file polled for `GuiViewerCommand` lines.

As a `GuiViewerController`, the window shows the elements its host selects
(the paths of `DoomViewerElementPath`): a palette of PLAYPAL, or one of its
colors, is drawn over the map by `Jogl4RGBColorPaletteRenderer`, with two
white triangles pointing to the selected color; any other selection removes
it. The commands go through `getCommandQueue()` and are applied once per
frame, in `display`.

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
    GuiViewerController,
    GLEventListener,
    KeyListener,
    MouseListener,
    MouseMotionListener,
    MouseWheelListener
{
    private static final int WINDOW_WIDTH = 960;
    private static final int WINDOW_HEIGHT = 600;
    /// The frames per second while the camera moves: twice the tics of the engine
    private static final double FRAMES_PER_SECOND = 70.0;
    private static final int COMMAND_POLL_MILLISECONDS = 100;

    private final DoomMapViewer viewer;
    // The title of the window is the one of the viewer, unless -title gives one
    private final boolean titleFromViewer;
    private final long startNanoseconds;
    private final String wadFile;
    private final GuiViewerCommandQueue commandQueue;
    private final Jogl4RGBColorPaletteRenderer paletteRenderer;
    private final Map<String, ArrayList<RGBColorPalette>> palettes;
    private WadDirectory directory;
    private RGBColorPalette hudPalette;
    private String hudName;
    private int hudColor;
    private int width;
    private int height;
    private boolean closing;
    private GLCanvas canvas;
    private JFrame frame;
    private Timer timer;

    private DoomExample(DoomMapViewer inViewer, String inWadFile, boolean inTitleFromViewer)
    {
        viewer = inViewer;
        wadFile = inWadFile;
        titleFromViewer = inTitleFromViewer;
        startNanoseconds = System.nanoTime();
        commandQueue = new GuiViewerCommandQueue();
        paletteRenderer = new Jogl4RGBColorPaletteRenderer(AwtSystem::calculateLabelImage);
        palettes = new HashMap<String, ArrayList<RGBColorPalette>>();
        directory = null;
        hudPalette = null;
        hudName = "";
        hudColor = -1;
        width = WINDOW_WIDTH;
        height = WINDOW_HEIGHT;
        closing = false;
    }

    /**
    The commands of the host, applied once per frame by `display`
    */
    public GuiViewerCommandQueue getCommandQueue()
    {
        return commandQueue;
    }

    @Override
    public void selectElement(String elementName, String type)
    {
        DoomViewerPaletteSelection selection = DoomViewerElementPath.paletteOf(elementName, type);
        hudPalette = null;
        if ( selection == null ) {
            return;
        }
        try {
            ArrayList<RGBColorPalette> lumpPalettes = palettesOf(selection.getLump());
            if ( lumpPalettes != null && selection.getPalette() < lumpPalettes.size() ) {
                hudPalette = lumpPalettes.get(selection.getPalette());
                hudName = selection.getPaletteName();
                hudColor = selection.getColor();
            }
        }
        catch ( IOException e ) {
            reportError("The palette could not be read: " + e.getMessage());
        }
    }

    @Override
    public void unselectAllElements()
    {
        hudPalette = null;
    }

    /**
    The palettes of a lump, read once; null when the WAD has no such lump
    */
    private ArrayList<RGBColorPalette> palettesOf(String lumpName) throws IOException
    {
        ArrayList<RGBColorPalette> cached = palettes.get(lumpName);
        if ( cached != null ) {
            return cached;
        }
        FilePersistenceElement wad = new FilePersistenceElement(new File(wadFile));
        try {
            if ( directory == null ) {
                directory = WadArchivePersistence.importDirectory(wad);
            }
            final int index = directory.findLump(lumpName);
            if ( index < 0 ) {
                return null;
            }
            WadLump lump = directory.getLump(index);
            wad.seek(lump.getPosition());
            ArrayList<RGBColorPalette> lumpPalettes = DoomPalettePersistence.importPalettes(wad, lump.getSize());
            palettes.put(lumpName, lumpPalettes);
            return lumpPalettes;
        }
        finally {
            wad.close();
        }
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
        final DoomExampleOptions options = new DoomExampleOptions();
        final WindowSystemOptions windowOptions = new WindowSystemOptions(WINDOW_WIDTH, WINDOW_HEIGHT,
            "DoomExample", false);
        CommandLineParser parser = new CommandLineParser("DoomExample", "[options] [FILE.wad]");
        options.configure(parser);
        parser.addGroup(windowOptions);
        CommandLineParseResult result = parser.parse(args);
        int[] exitCode = {0};
        if ( CommandLineParser.reportOutcome(parser, result, exitCode) ) {
            System.exit(exitCode[0]);
        }
        options.takeOperands(result);
        if ( !Jogl4Renderer.verifyOpenGLAvailability() ) {
            reportError("Failed to load OpenGL 4");
            System.exit(1);
        }

        DoomMapViewer viewer = null;
        try {
            viewer = new DoomMapViewer(options.getWadFile(), options.getMapName(),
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

        DoomExample instance = new DoomExample(viewer, options.getWadFile(), !windowOptions.isTitleGiven());
        instance.fillGUIWithCanvas();
        if ( !options.getSelectPath().isEmpty() ) {
            instance.commandQueue.push(GuiViewerCommand.selectElement(options.getSelectPath(),
                options.getSelectType()));
        }

        instance.frame = new JFrame(viewer.getTitle());
        instance.frame.add(instance.canvas, BorderLayout.CENTER);
        instance.frame.setDefaultCloseOperation(WindowConstants.DO_NOTHING_ON_CLOSE);
        instance.frame.setSize(WINDOW_WIDTH, WINDOW_HEIGHT);
        instance.frame.addKeyListener(instance);
        instance.frame.addWindowListener(new java.awt.event.WindowAdapter() {
            @Override
            public void windowClosing(java.awt.event.WindowEvent e)
            {
                instance.requestClose();
            }
        });
        AwtSystem.applyWindowSystemOptions(instance.frame, windowOptions);
        if ( instance.titleFromViewer ) {
            instance.frame.setTitle(viewer.getTitle());
        }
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
        if ( !options.getCommandsFile().isEmpty() ) {
            instance.pollCommands(new File(options.getCommandsFile()));
        }
    }

    /**
    Polls a file for commands, and draws a frame when some arrive
    */
    private void pollCommands(File file)
    {
        GuiViewerCommandFilePoller poller = new GuiViewerCommandFilePoller(file);
        Timer commandTimer = new Timer(COMMAND_POLL_MILLISECONDS, (e) -> {
            try {
                if ( poller.poll(commandQueue) > 0 ) {
                    canvas.repaint();
                }
            }
            catch ( IOException ex ) {
                reportError("Cannot read the commands: " + ex.getMessage());
            }
        });
        commandTimer.start();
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
        commandQueue.applyPending(this);
        if ( viewer.isAnimated() ) {
            viewer.tick(currentTime());
        }
        viewer.display(gl);
        if ( hudPalette != null ) {
            paletteRenderer.draw(gl, hudPalette, hudName, hudColor, 0, 0, width, height);
        }
    }

    @Override
    public void init(GLAutoDrawable drawable)
    {
    }

    @Override
    public void dispose(GLAutoDrawable drawable)
    {
        paletteRenderer.disposeGlResources(drawable.getGL().getGL4());
        viewer.dispose(drawable.getGL().getGL4());
    }

    @Override
    public void reshape(GLAutoDrawable drawable, int x, int y, int xSize, int ySize)
    {
        width = xSize;
        height = ySize;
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
        if ( titleFromViewer ) {
            frame.setTitle(viewer.getTitle());
        }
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
