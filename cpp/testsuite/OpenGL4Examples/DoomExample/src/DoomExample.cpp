#include <glad/gl.h>
#include "vsdk/toolkit/render/opengl4/OpenGL4Loader.h"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "java/io/IOException.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/GlfwSystem.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "viewer/DoomMapViewer.h"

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

static const char* const ASSETS_PATH = "../../../../";
static const int WINDOW_WIDTH = 960;
static const int WINDOW_HEIGHT = 600;

/**
The command line, parsed
*/
class Options {
public:
    Options(int argc, char** argv)
        : wadPath(java::String(ASSETS_PATH) + "etc/wad/doom.wad"), mapName(),
          skyFlat("F_SKY1"), skyTexture(), valid(true)
    {
        for ( int i = 1; i < argc; i++ ) {
            const java::String argument(argv[i]);
            if ( argument.equals("--map") && i + 1 < argc ) {
                mapName = java::String(argv[++i]);
            }
            else if ( argument.equals("--sky") && i + 1 < argc ) {
                skyFlat = java::String(argv[++i]);
            }
            else if ( argument.equals("--sky-texture") && i + 1 < argc ) {
                skyTexture = java::String(argv[++i]);
            }
            else if ( argument.startsWith("--") ) {
                valid = false;
            }
            else {
                wadPath = argument;
            }
        }
    }

    const java::String& getWadPath() const { return wadPath; }
    const java::String& getMapName() const { return mapName; }
    const java::String& getSkyFlat() const { return skyFlat; }
    const java::String& getSkyTexture() const { return skyTexture; }
    bool isValid() const { return valid; }

private:
    java::String wadPath;
    java::String mapName;
    java::String skyFlat;
    java::String skyTexture;
    bool valid;
};

/**
The GLFW window, which forwards its events to the viewer
*/
class DoomExample {
public:
    explicit DoomExample(GLFWwindow* inWindow, DoomMapViewer* inViewer)
        : window(inWindow), viewer(inViewer)
    {
        glfwSetWindowUserPointer(window, this);
        glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
        glfwSetKeyCallback(window, keyCallback);
        glfwSetMouseButtonCallback(window, mouseButtonCallback);
        glfwSetCursorPosCallback(window, cursorPosCallback);
        glfwSetScrollCallback(window, scrollCallback);
    }

    void run()
    {
        glfwSetWindowTitle(window, viewer->getTitle().c_str());
        int width = 0;
        int height = 0;
        glfwGetFramebufferSize(window, &width, &height);
        viewer->reshape(width, height);
        while ( !glfwWindowShouldClose(window) ) {
            // In GAME_MODE the player moves with the time: a frame at least
            // each tic of the engine
            if ( viewer->isAnimated() ) {
                viewer->tick(glfwGetTime());
            }
            viewer->display();
            glfwSwapBuffers(window);
            if ( viewer->isAnimated() ) {
                glfwWaitEventsTimeout(1.0 / FRAMES_PER_SECOND);
            }
            else {
                glfwWaitEvents();
            }
        }
        viewer->dispose();
    }

private:
    /// The frames per second while the camera moves: twice the tics of the engine
    static constexpr double FRAMES_PER_SECOND = 70.0;
    GLFWwindow* window;
    DoomMapViewer* viewer;

    static DoomExample* of(GLFWwindow* win)
    {
        return static_cast<DoomExample*>(glfwGetWindowUserPointer(win));
    }

    static void framebufferSizeCallback(GLFWwindow* win, int width, int height)
    {
        of(win)->viewer->reshape(width, height);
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
            glfwSetWindowTitle(win, app->viewer->getTitle().c_str());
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
    const Options options(argc, argv);
    if ( !options.isValid() ) {
        reportError("Usage: DoomExample [file.wad] [--map name] [--sky flat] [--sky-texture name]");
        return 2;
    }
    if ( !glfwInit() ) {
        reportError("Failed to initialize GLFW");
        return 1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    glfwWindowHint(GLFW_DEPTH_BITS, 24);
    GLFWwindow* window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "DoomExample", nullptr, nullptr);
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
            DoomMapViewer viewer(options.getWadPath(), options.getMapName(),
                options.getSkyFlat(), options.getSkyTexture());
            DoomExample example(window, &viewer);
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
