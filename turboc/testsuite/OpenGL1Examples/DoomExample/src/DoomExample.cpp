#include <stdio.h>
#include <stdlib.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Loader.h"
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/GlutLabelImageProvider.h"
#include "vsdk/toolkit/gui/GlutSystem.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommand.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommandFilePoller.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommandQueue.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerController.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerElementPath.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPaletteSelection.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadLump.h"
#include "vsdk/toolkit/io/image/doom/DoomPalettePersistence.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1RGBColorPaletteRenderer.h"
#include "vsdk/toolkit/gui/WindowSystemOptions.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "options/DoomExampleOptions.h"
#include "viewer/DoomMapViewer.h"

/*
A window that shows the maps of a WAD file with `DoomMapViewer`:

    DoomExample [--map NAME] [--sky FLAT] [--sky-texture NAME] [--select PATH]
                [--select-type TYPE] [--commands FILE] [-geometry WxH+X+Y]
                [-title TEXT] [-display NAME] [-iconic] [FILE.wad]

(`--help` lists the options, `DoomExampleOptions`; the window takes the
window system options, `WindowSystemOptions`.)

- `FILE.wad`: the WAD file; without it, `etc/wad/doom.wad`. VITRAL has no
  WAD files: copy yours to `etc/wad` (doom.wad, or freedoom1.wad of Freedoom,
  https://freedoom.github.io/).
- `--map NAME`: the first map to show (E1M1, MAP01); without it, the first
  map of the file.
- `--sky FLAT`: the flat of the ceilings of the sky, which are not drawn;
  F_SKY1 without it (Hexen: F_SKY, Strife: F_SKY001).
- `--sky-texture NAME`: the sky texture of every map; without it, the one
  of the Doom engine for each map (Strife: SKYMNT02).
- `--select PATH`, `--select-type TYPE`: a `selectElement` command applied
  at start, such as `--select 'wad.contents.PLAYPAL.palette[3].color[12]'`.
- `--commands FILE`: polls the file for `GuiViewerCommand` lines.

As a `GuiViewerController`, the window shows the elements its host selects
(the paths of `DoomViewerElementPath`): a palette of PLAYPAL, or one of its
colors, is drawn over the map by `OpenGL1RGBColorPaletteRenderer`, with two
white triangles that point to the selected color.

The player walks on the map, without a game: no weapon, no doors that open,
no exits; it goes through the lines with a sector behind them (the doors),
and only the one sided walls stop it. Page Down and Page Up change the map,
going round; Shift-2 and Shift-1 go to the next and the previous map, and
stop at the last and the first one. The function keys change the
configuration of the renderer (F8 or T: textures); Escape ends it. Tab goes
to the free camera over the map, where a yellow arrow shows where the player
is and where it looks.

C++ port of the DoomExample of the cpp port (OpenGL 4, GLFW), with GLUT and
the OpenGL 1 renderers, as the MD2Example of this port. C++ port notes:
without exceptions (Turbo C++ 3.0), the viewer reports what it could not
read (`DoomMapViewer::getProblem`); the frames of the walk come from a GLUT
timer, 70 times per second, instead of the wait with a timeout of GLFW.
*/

static const int WINDOW_WIDTH = 960;
static const int WINDOW_HEIGHT = 600;
/// The frames per second while the camera moves: twice the tics of the engine
static const int FRAME_MILLISECONDS = 1000 / 70;

static void
reportError(const String &message)
{
    Logger::reportMessage("DoomExample", Logger::ERROR, "DoomExample", message);
}

/// The milliseconds between two polls of the file of commands
static const int POLL_MILLISECONDS = 100;

/**
The GLUT window, which forwards its events to the viewer, and draws over the
map the palette its host selects
*/
class DoomExampleApp : public GuiViewerController {
private:
    DoomMapViewer *viewer;
    BOOLEAN titleFollowsViewer;
    String wadFile;
    GlutLabelImageProvider labelImageProvider;
    OpenGL1RGBColorPaletteRenderer paletteRenderer;
    GuiViewerCommandQueue commandQueue;
    GuiViewerCommandFilePoller *poller;
    int lastPollMilliseconds;
    WadDirectory *directory;
    // C++ port note: Java keeps the palettes of every lump read; here, those
    // of the lump read last
    String paletteLump;
    ArrayList<RGBColorPalette *> palettes;
    const RGBColorPalette *hudPalette;
    String hudName;
    int hudColor;
    int width;
    int height;

    DoomExampleApp(const DoomExampleApp &other);
    DoomExampleApp &operator=(const DoomExampleApp &other);

public:
    /**
    @param inTitleFollowsViewer whether the title of the window is the one of
    the viewer (the map shown), FALSE when `-title` gives it
    */
    explicit DoomExampleApp(BOOLEAN inTitleFollowsViewer):
        viewer(NULL), titleFollowsViewer(inTitleFollowsViewer), wadFile(), labelImageProvider(),
        paletteRenderer(&labelImageProvider), commandQueue(), poller(NULL), lastPollMilliseconds(0),
        directory(NULL), paletteLump(), palettes(), hudPalette(NULL), hudName(), hudColor(-1),
        width(WINDOW_WIDTH), height(WINDOW_HEIGHT)
    {
    }

    virtual void selectElement(const String &elementName, const String &type)
    {
        DoomViewerPaletteSelection *selection = DoomViewerElementPath::paletteOf(elementName, type);
        String problem;

        hudPalette = NULL;
        if ( selection == NULL ) {
            return;
        }
        if ( !readPalettes(selection->getLump(), &problem) ) {
            reportError(String("The palette could not be read: ") + problem);
        }
        else if ( paletteLump.equals(selection->getLump()) && selection->getPalette() < palettes.size() ) {
            hudPalette = palettes.get(selection->getPalette());
            hudName = selection->getPaletteName();
            hudColor = (int)selection->getColor();
        }
        delete selection;
    }

    virtual void unselectAllElements()
    {
        hudPalette = NULL;
    }

    void updateTitle()
    {
        if ( titleFollowsViewer ) {
            glutSetWindowTitle(viewer->getTitle().c_str());
        }
    }

    ~DoomExampleApp()
    {
        delete viewer;
        delete poller;
        delete directory;
        releasePalettes();
    }

    GuiViewerCommandQueue *getCommandQueue()
    {
        return &commandQueue;
    }

    BOOLEAN start(const DoomExampleOptions &options)
    {
        if ( !OpenGL1Loader::load() ) {
            reportError("Failed to load OpenGL 1");
            return FALSE;
        }
        viewer = new DoomMapViewer(options.getWadFile(), options.getMapName(), options.getSkyFlat(),
                                   options.getSkyTexture());
        if ( viewer == NULL ) {
            return FALSE;
        }
        if ( !viewer->getProblem().isEmpty() ) {
            String message("Input/Output error: ");

            message += viewer->getProblem();
            message += ". VITRAL has no WAD files: copy yours to etc/wad";
            reportError(message);
            return FALSE;
        }
        wadFile = options.getWadFile();
        if ( !options.getSelectPath().isEmpty() ) {
            commandQueue.push(GuiViewerCommand::selectElement(options.getSelectPath(), options.getSelectType()));
        }
        if ( !options.getCommandsFile().isEmpty() ) {
            poller = new GuiViewerCommandFilePoller(options.getCommandsFile());
        }
        updateTitle();
        return TRUE;
    }

    void display()
    {
        commandQueue.applyPending(this);
        viewer->display();
        if ( hudPalette != NULL ) {
            paletteRenderer.draw(hudPalette, hudName, hudColor, 0, 0, width, height);
        }
        glutSwapBuffers();
    }

    void reshape(int inWidth, int inHeight)
    {
        width = inWidth;
        height = inHeight;
        viewer->reshape(inWidth, inHeight);
        glutPostRedisplay();
    }

    /**
    In GAME_MODE the player moves with the time: a frame at least each tic of the engine
    */
    void frame()
    {
        const int now = glutGet(GLUT_ELAPSED_TIME);

        if ( poller != NULL && now - lastPollMilliseconds >= POLL_MILLISECONDS ) {
            lastPollMilliseconds = now;
            poller->poll(&commandQueue);
            if ( poller->getLastStatus() != PERSISTENCE_OK ) {
                Logger::reportMessage("DoomExample", Logger::WARNING, "DoomExample",
                                      String("Cannot read the commands of \"") + poller->getFileName() + "\"");
            }
            if ( commandQueue.applyPending(this) > 0 ) {
                glutPostRedisplay();
            }
        }
        if ( viewer->isAnimated() ) {
            viewer->tick(glutGet(GLUT_ELAPSED_TIME) / 1000.0);
            glutPostRedisplay();
        }
    }

    void keyPressed(const KeyEvent &event)
    {
        if ( event.keycode == KeyEvent::KEY_ESC ) {
            close();
        }
        if ( !viewer->keyPressed(event) ) {
            String message("Input/Output error: ");

            message += viewer->getProblem();
            reportError(message);
        }
        updateTitle();
        glutPostRedisplay();
    }

    void keyReleased(const KeyEvent &event)
    {
        viewer->keyReleased(event);
        glutPostRedisplay();
    }

    void mouse(int button, int state, int x, int y)
    {
        int direction;

        if ( GlutSystem::isWheelButton(button, &direction) ) {
            if ( state == GLUT_DOWN ) {
                viewer->mouseWheelMoved(GlutSystem::glut2vsdkWheelEvent(0, direction, x, y));
                glutPostRedisplay();
            }
            return;
        }
        GlutSystem::updateMouseButtonsState(button, state);
        if ( state == GLUT_DOWN ) {
            viewer->mousePressed(GlutSystem::glut2vsdkMouseEvent(button, state, x, y));
        }
        else {
            const MouseEvent event = GlutSystem::glut2vsdkMouseEvent(button, state, x, y);

            viewer->mouseReleased(event);
            viewer->mouseClicked(event);
        }
        glutPostRedisplay();
    }

    void motion(int x, int y, BOOLEAN dragged)
    {
        MouseEvent event = GlutSystem::glut2vsdkMotionEvent(x, y);

        if ( dragged ) {
            event.setModifiers(GlutSystem::getMouseButtonsDownMask());
            viewer->mouseDragged(event);
        }
        else {
            viewer->mouseMoved(event);
        }
        glutPostRedisplay();
    }

    void close()
    {
        paletteRenderer.disposeGlResources();
        viewer->dispose();
        delete viewer;
        viewer = NULL;
        GlutSystem::releaseResources();
        // Classic GLUT never returns from its main loop
        exit(0);
    }

private:
    /**
    Reads the palettes of a lump, unless they are the ones read last; none
    when the WAD has no such lump. FALSE, with the problem, when they can not
    be read.
    */
    BOOLEAN readPalettes(const String &lumpName, String *outProblem)
    {
        FilePersistenceElement *wad;
        BOOLEAN read = TRUE;
        long index;

        if ( paletteLump.equals(lumpName) ) {
            return TRUE;
        }
        wad = FilePersistenceElement::open(wadFile.c_str(), FilePersistenceElement::OPEN_READ);
        if ( wad == NULL ) {
            *outProblem = wadFile + " (No such file or directory)";
            return FALSE;
        }
        if ( directory == NULL ) {
            WadDirectory *imported = new WadDirectory();
            if ( WadArchivePersistence::importDirectory(*wad, imported, outProblem) ) {
                directory = imported;
            }
            else {
                delete imported;
                read = FALSE;
            }
        }
        index = read ? directory->findLump(lumpName) : -1;
        if ( index >= 0 ) {
            const WadLump &lump = directory->getLump(index);
            ArrayList<RGBColorPalette *> imported;
            if ( wad->seek(lump.getPosition()) != PERSISTENCE_OK ) {
                *outProblem = "can not seek the lump";
                read = FALSE;
            }
            else if ( DoomPalettePersistence::importPalettes(*wad, lump.getSize(), &imported, outProblem) ) {
                releasePalettes();
                palettes = imported;
                paletteLump = lumpName;
            }
            else {
                read = FALSE;
            }
        }
        wad->close();
        delete wad;
        return read;
    }

    void releasePalettes()
    {
        long k;

        for ( k = 0; k < palettes.size(); k++ ) {
            delete palettes.get(k);
        }
        palettes.clear();
        paletteLump = "";
    }
};

static DoomExampleApp *app = NULL;

static void
displayCallback()
{
    app->display();
}

static void
reshapeCallback(int width, int height)
{
    app->reshape(width, height);
}

static void
timerCallback(int /*value*/)
{
    app->frame();
    glutTimerFunc(FRAME_MILLISECONDS, timerCallback, 0);
}

static void
keyboardCallback(unsigned char key, int, int)
{
    app->keyPressed(GlutSystem::glut2vsdkKeyEvent(key, glutGetModifiers()));
}

static void
keyboardUpCallback(unsigned char key, int, int)
{
    app->keyReleased(GlutSystem::glut2vsdkKeyEvent(key, glutGetModifiers()));
}

static void
specialCallback(int key, int, int)
{
    app->keyPressed(GlutSystem::glut2vsdkSpecialKeyEvent(key, glutGetModifiers()));
}

static void
specialUpCallback(int key, int, int)
{
    app->keyReleased(GlutSystem::glut2vsdkSpecialKeyEvent(key, glutGetModifiers()));
}

static void
mouseCallback(int button, int state, int x, int y)
{
    app->mouse(button, state, x, y);
}

static void
motionCallback(int x, int y)
{
    app->motion(x, y, TRUE);
}

static void
passiveMotionCallback(int x, int y)
{
    app->motion(x, y, FALSE);
}

int
main(int argc, char **argv)
{
    DoomExampleOptions options;
    WindowSystemOptions windowOptions(WINDOW_WIDTH, WINDOW_HEIGHT, "DoomExample", FALSE);
    CommandLineParser parser("DoomExample", "[options] [FILE.wad]");
    options.configure(parser);
    parser.addGroup(windowOptions);
    const CommandLineParseResult result = parser.parse(argc, argv);
    int exitCode = 0;
    if ( CommandLineParser::reportOutcome(parser, result, &exitCode) ) {
        return exitCode;
    }
    options.takeOperands(result);

    GlutSystem::initialize(argv[0], windowOptions);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
    GlutSystem::createWindow(windowOptions);

    app = new DoomExampleApp(!windowOptions.isTitleGiven());
    if ( !app->start(options) ) {
        delete app;
        return 1;
    }

    glutDisplayFunc(displayCallback);
    glutReshapeFunc(reshapeCallback);
    glutKeyboardFunc(keyboardCallback);
    glutKeyboardUpFunc(keyboardUpCallback);
    glutSpecialFunc(specialCallback);
    glutSpecialUpFunc(specialUpCallback);
    glutMouseFunc(mouseCallback);
    glutMotionFunc(motionCallback);
    glutPassiveMotionFunc(passiveMotionCallback);
    glutTimerFunc(FRAME_MILLISECONDS, timerCallback, 0);

    glutMainLoop();
    return 0;
}
