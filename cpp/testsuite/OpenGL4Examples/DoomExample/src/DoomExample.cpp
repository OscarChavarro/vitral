#include <glad/gl.h>
#include "vsdk/toolkit/render/opengl4/OpenGL4Loader.h"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "java/io/IOException.h"
#include "java/lang/IllegalStateException.h"
#include "java/io/File.h"
#include "java/lang/String.h"
#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/GlfwLabelImageProvider.h"
#include "vsdk/toolkit/gui/GlfwSystem.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommand.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommandFilePoller.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommandQueue.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerController.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerElementPath.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"
#include "vsdk/toolkit/io/image/doom/DoomPalettePersistence.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4RGBColorPaletteRenderer.h"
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
  at start; `--commands FILE`: a file polled for `GuiViewerCommand` lines.

As a `GuiViewerController`, the window shows the elements its host selects
(the paths of `DoomViewerElementPath`): a palette of PLAYPAL, or one of its
colors, is drawn over the map by `OpenGL4RGBColorPaletteRenderer`, with two
white triangles pointing to the selected color; any other selection removes
it. The commands go through `getCommandQueue()` and are applied once per
frame, before the frame is drawn.

The player walks on the map, without a game: no weapon, no doors that open,
no exits; it goes through the lines with a sector behind them (the doors),
and only the one sided walls stop it. Page Down and Page Up change the map,
going round; Shift-2 and Shift-1 go to the next and the previous map, and
stop at the last and the first one. The function keys change the
configuration of the renderer (F8 or T: textures); Escape ends it. Tab goes
to the free camera over the map, where a yellow arrow shows where the player
is and where it looks.
*/

static const int WINDOW_WIDTH = 960;
static const int WINDOW_HEIGHT = 600;

/**
The GLFW window, which forwards its events to the viewer and draws the
palette its host selects over the map
*/
class DoomExample : public GuiViewerController {
public:
    /**
    @param inWadFile the WAD file, read again for the palettes
    @param inTitleFollowsViewer whether the title of the window is the one of
    the viewer (the map shown), false when `-title` gives it
    */
    DoomExample(GLFWwindow* inWindow, DoomMapViewer* inViewer, const java::String& inWadFile,
                bool inTitleFollowsViewer)
        : window(inWindow), viewer(inViewer), wadFile(inWadFile), titleFollowsViewer(inTitleFollowsViewer),
          labelImageProvider(), paletteRenderer(&labelImageProvider), commandQueue(), poller(nullptr),
          lastPollMilliseconds(0), directory(nullptr), paletteLump(), palettes(), hudPalette(nullptr), hudName(),
          hudColor(-1), width(WINDOW_WIDTH), height(WINDOW_HEIGHT)
    {
        glfwSetWindowUserPointer(window, this);
        glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
        glfwSetKeyCallback(window, keyCallback);
        glfwSetMouseButtonCallback(window, mouseButtonCallback);
        glfwSetCursorPosCallback(window, cursorPosCallback);
        glfwSetScrollCallback(window, scrollCallback);
    }

    ~DoomExample()
    {
        delete poller;
        delete directory;
        releasePalettes();
    }

    /// The commands of the host, applied once per frame
    GuiViewerCommandQueue* getCommandQueue()
    {
        return &commandQueue;
    }

    /// Polls a file for commands from now on
    void pollCommands(const java::String& file)
    {
        delete poller;
        poller = new GuiViewerCommandFilePoller(java::File(file));
    }

    virtual void selectElement(const java::String& elementName, const java::String& type) override
    {
        DoomViewerPaletteSelection* selection = DoomViewerElementPath::paletteOf(elementName, type);
        hudPalette = nullptr;
        if ( selection == nullptr ) {
            return;
        }
        try {
            readPalettes(selection->getLump());
            if ( paletteLump.equals(selection->getLump()) && selection->getPalette() < palettes.size() ) {
                hudPalette = palettes.get(selection->getPalette());
                hudName = selection->getPaletteName();
                hudColor = selection->getColor();
            }
        }
        catch ( const java::IOException& e ) {
            Logger::reportMessage("DoomExample", Logger::ERROR, "DoomExample",
                java::String("The palette could not be read: ") + e.getMessage());
        }
        delete selection;
    }

    virtual void unselectAllElements() override
    {
        hudPalette = nullptr;
    }

    void run()
    {
        updateTitle();
        glfwGetFramebufferSize(window, &width, &height);
        viewer->reshape(width, height);
        while ( !glfwWindowShouldClose(window) ) {
            readCommands();
            commandQueue.applyPending(this);
            // In GAME_MODE the player moves with the time: a frame at least
            // each tic of the engine
            if ( viewer->isAnimated() ) {
                viewer->tick(glfwGetTime());
            }
            viewer->display();
            if ( hudPalette != nullptr ) {
                paletteRenderer.draw(hudPalette, hudName, hudColor, 0, 0, width, height);
            }
            glfwSwapBuffers(window);
            if ( viewer->isAnimated() ) {
                glfwWaitEventsTimeout(1.0 / FRAMES_PER_SECOND);
            }
            else if ( poller != nullptr ) {
                glfwWaitEventsTimeout(COMMAND_POLL_MILLISECONDS / 1000.0);
            }
            else {
                glfwWaitEvents();
            }
        }
        paletteRenderer.disposeGlResources();
        viewer->dispose();
    }

private:
    /// The frames per second while the camera moves: twice the tics of the engine
    static constexpr double FRAMES_PER_SECOND = 70.0;
    static constexpr int COMMAND_POLL_MILLISECONDS = 100;
    GLFWwindow* window;
    DoomMapViewer* viewer;
    java::String wadFile;
    bool titleFollowsViewer;
    GlfwLabelImageProvider labelImageProvider;
    OpenGL4RGBColorPaletteRenderer paletteRenderer;
    GuiViewerCommandQueue commandQueue;
    GuiViewerCommandFilePoller* poller;
    long long lastPollMilliseconds;
    WadDirectory* directory;
    // C++ port note: Java keeps the palettes of every lump read; here, those
    // of the last one
    java::String paletteLump;
    java::ArrayList<RGBColorPalette*> palettes;
    const RGBColorPalette* hudPalette;
    java::String hudName;
    int hudColor;
    int width;
    int height;

    void readCommands()
    {
        if ( poller == nullptr ) {
            return;
        }
        long long now = java::System::currentTimeMillis();
        if ( now - lastPollMilliseconds < COMMAND_POLL_MILLISECONDS ) {
            return;
        }
        lastPollMilliseconds = now;
        try {
            poller->poll(&commandQueue);
        }
        catch ( const java::IOException& e ) {
            Logger::reportMessage("DoomExample", Logger::WARNING, "DoomExample",
                java::String("Cannot read the commands: ") + e.getMessage());
        }
    }

    /// Reads the palettes of a lump, unless they are the ones read last; none when the WAD has no such lump
    void readPalettes(const java::String& lumpName)
    {
        if ( paletteLump.equals(lumpName) ) {
            return;
        }
        FilePersistenceElement* wad = FilePersistenceElement::open(wadFile.c_str(),
            FilePersistenceElement::OPEN_READ);
        if ( wad == nullptr ) {
            throw java::IOException(wadFile + " (No such file or directory)");
        }
        try {
            if ( directory == nullptr ) {
                directory = new WadDirectory(WadArchivePersistence::importDirectory(*wad));
            }
            const int index = directory->findLump(lumpName);
            if ( index >= 0 ) {
                const WadLump& lump = directory->getLump(index);
                wad->seek(lump.getPosition());
                java::ArrayList<RGBColorPalette*> read = DoomPalettePersistence::importPalettes(*wad,
                    lump.getSize());
                releasePalettes();
                palettes = read;
                paletteLump = lumpName;
            }
        }
        catch ( ... ) {
            wad->close();
            delete wad;
            throw;
        }
        wad->close();
        delete wad;
    }

    void releasePalettes()
    {
        for ( int k = 0; k < palettes.size(); k++ ) {
            delete palettes.get(k);
        }
        palettes.clear();
        paletteLump = "";
    }

    void updateTitle()
    {
        if ( titleFollowsViewer ) {
            glfwSetWindowTitle(window, viewer->getTitle().c_str());
        }
    }

    static DoomExample* of(GLFWwindow* win)
    {
        return static_cast<DoomExample*>(glfwGetWindowUserPointer(win));
    }

    static void framebufferSizeCallback(GLFWwindow* win, int newWidth, int newHeight)
    {
        DoomExample* app = of(win);
        app->width = newWidth;
        app->height = newHeight;
        app->viewer->reshape(newWidth, newHeight);
    }

    static void keyCallback(GLFWwindow* win, int key, int, int action, int mods)
    {
        DoomExample* app = of(win);
        const KeyEvent event = GlfwSystem::glfw2vsdkKeyEvent(key, mods);
        if ( action == GLFW_PRESS || action == GLFW_REPEAT ) {
            if ( event.keycode == KeyEvent::KEY_ESC ) {
                glfwSetWindowShouldClose(win, GLFW_TRUE);
                return;
            }
            try {
                app->viewer->keyPressed(event);
            }
            catch ( const java::IOException& e ) {
                Logger::reportMessage("DoomExample", Logger::ERROR, "DoomExample",
                    java::String("Input/Output error: ") + e.getMessage());
            }
            app->updateTitle();
        }
        else if ( action == GLFW_RELEASE ) {
            app->viewer->keyReleased(event);
        }
    }

    static void mouseButtonCallback(GLFWwindow* win, int button, int action, int)
    {
        DoomExample* app = of(win);
        double x = 0.0;
        double y = 0.0;
        glfwGetCursorPos(win, &x, &y);
        MouseEvent event = GlfwSystem::glfw2vsdkMouseEvent(button, action, x, y);
        if ( action == GLFW_PRESS ) {
            app->viewer->mousePressed(event);
        }
        else if ( action == GLFW_RELEASE ) {
            app->viewer->mouseReleased(event);
            app->viewer->mouseClicked(event);
        }
    }

    static void cursorPosCallback(GLFWwindow* win, double x, double y)
    {
        DoomExample* app = of(win);
        MouseEvent event = GlfwSystem::glfw2vsdkMotionEvent(x, y);
        int modifiers = 0;
        if ( glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS ) {
            modifiers |= MouseEvent::BUTTON1_DOWN_MASK;
        }
        if ( glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_MIDDLE) == GLFW_PRESS ) {
            modifiers |= MouseEvent::BUTTON2_DOWN_MASK;
        }
        if ( glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS ) {
            modifiers |= MouseEvent::BUTTON3_DOWN_MASK;
        }
        event.setModifiers(modifiers);
        if ( modifiers != 0 ) {
            app->viewer->mouseDragged(event);
        }
        else {
            app->viewer->mouseMoved(event);
        }
    }

    static void scrollCallback(GLFWwindow* win, double xoffset, double yoffset)
    {
        of(win)->viewer->mouseWheelMoved(GlfwSystem::glfw2vsdkWheelEvent(xoffset, yoffset));
    }

    DoomExample(const DoomExample& other);
    DoomExample& operator=(const DoomExample& other);
};

static void reportError(const java::String& message)
{
    Logger::reportMessage("DoomExample", Logger::ERROR, "DoomExample", message);
}

int main(int argc, char** argv)
{
    DoomExampleOptions options;
    WindowSystemOptions windowOptions(WINDOW_WIDTH, WINDOW_HEIGHT, "DoomExample", false);
    CommandLineParser parser("DoomExample", "[options] [FILE.wad]");
    options.configure(parser);
    parser.addGroup(windowOptions);
    const CommandLineParseResult result = parser.parse(argc, argv);
    int exitCode = 0;
    if ( CommandLineParser::reportOutcome(parser, result, &exitCode) ) {
        return exitCode;
    }
    options.takeOperands(result);

    GlfwSystem::prepareInitialization(windowOptions);
    if ( !glfwInit() ) {
        reportError("Failed to initialize GLFW");
        return 1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    glfwWindowHint(GLFW_DEPTH_BITS, 24);
    GLFWwindow* window = GlfwSystem::createWindow(windowOptions);
    if ( window == nullptr ) {
        reportError("Failed to create GLFW window");
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    int status = 0;
    if ( !OpenGL4Loader::load(glfwGetProcAddress) ) {
        reportError("Failed to load OpenGL 4");
        status = 1;
    }
    else {
        try {
            DoomMapViewer viewer(options.getWadFile(), options.getMapName(),
                options.getSkyFlat(), options.getSkyTexture());
            DoomExample example(window, &viewer, options.getWadFile(), !windowOptions.isTitleGiven());
            if ( !options.getSelectPath().isEmpty() ) {
                example.getCommandQueue()->push(GuiViewerCommand::selectElement(options.getSelectPath(),
                    options.getSelectType()));
            }
            if ( !options.getCommandsFile().isEmpty() ) {
                example.pollCommands(options.getCommandsFile());
            }
            example.run();
        }
        catch ( const java::IOException& e ) {
            reportError(java::String("Input/Output error: ") + e.getMessage() +
                ". VITRAL has no WAD files: copy yours to etc/wad");
            status = 1;
        }
        catch ( const java::IllegalStateException& e ) {
            reportError(e.getMessage());
            status = 1;
        }
    }
    glfwDestroyWindow(window);
    glfwTerminate();
    return status;
}
