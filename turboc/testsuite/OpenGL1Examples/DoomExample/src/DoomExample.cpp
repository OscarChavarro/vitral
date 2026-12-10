#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Loader.h"
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/GlutSystem.h"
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

C++ port of the DoomExample of the cpp port (OpenGL 4, GLFW), with GLUT and
the OpenGL 1 renderers, as the MD2Example of this port. C++ port notes:
without exceptions (Turbo C++ 3.0), the viewer reports what it could not
read (`DoomMapViewer::getProblem`); the frames of the walk come from a GLUT
timer, 70 times per second, instead of the wait with a timeout of GLFW.
*/

#define DEFAULT_WAD "../../../../etc/wad/doom.wad"

static const int WINDOW_WIDTH = 960;
static const int WINDOW_HEIGHT = 600;
/// The frames per second while the camera moves: twice the tics of the engine
static const int FRAME_MILLISECONDS = 1000 / 70;

/**
The command line, parsed
*/
class Options {
public:
    String wadPath;
    String mapName;
    String skyFlat;
    String skyTexture;
    BOOLEAN valid;

    Options(): wadPath(DEFAULT_WAD), mapName(), skyFlat("F_SKY1"), skyTexture(), valid(TRUE)
    {
    }
};

static Options
parse(int argc, char **argv)
{
    Options options;
    int i;

    for ( i = 1; i < argc; i++ ) {
        if ( strcmp(argv[i], "--map") == 0 && i + 1 < argc ) {
            i++;
            options.mapName = argv[i];
        }
        else if ( strcmp(argv[i], "--sky") == 0 && i + 1 < argc ) {
            i++;
            options.skyFlat = argv[i];
        }
        else if ( strcmp(argv[i], "--sky-texture") == 0 && i + 1 < argc ) {
            i++;
            options.skyTexture = argv[i];
        }
        else if ( strncmp(argv[i], "--", 2) == 0 ) {
            options.valid = FALSE;
        }
        else {
            options.wadPath = argv[i];
        }
    }
    return options;
}

static void
reportError(const String &message)
{
    Logger::reportMessage("DoomExample", Logger::ERROR, "DoomExample", message);
}

/**
The GLUT window, which forwards its events to the viewer
*/
class DoomExampleApp {
private:
    DoomMapViewer *viewer;

    DoomExampleApp(const DoomExampleApp &other);
    DoomExampleApp &operator=(const DoomExampleApp &other);

public:
    DoomExampleApp(): viewer(NULL)
    {
    }

    ~DoomExampleApp()
    {
        delete viewer;
    }

    BOOLEAN start(const Options &options)
    {
        if ( !OpenGL1Loader::load() ) {
            reportError("Failed to load OpenGL 1");
            return FALSE;
        }
        viewer = new DoomMapViewer(options.wadPath, options.mapName, options.skyFlat,
                                   options.skyTexture);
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
        glutSetWindowTitle(viewer->getTitle().c_str());
        return TRUE;
    }

    void display()
    {
        viewer->display();
        glutSwapBuffers();
    }

    void reshape(int width, int height)
    {
        viewer->reshape(width, height);
        glutPostRedisplay();
    }

    /**
    In GAME_MODE the player moves with the time: a frame at least each tic of the engine
    */
    void frame()
    {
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
        glutSetWindowTitle(viewer->getTitle().c_str());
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
        viewer->dispose();
        delete viewer;
        viewer = NULL;
        GlutSystem::releaseResources();
        // Classic GLUT never returns from its main loop
        exit(0);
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
    Options options;

    // GLUT takes its own arguments (as -display) out of the list first
    glutInit(&argc, argv);
    options = parse(argc, argv);
    if ( !options.valid ) {
        reportError("Usage: DoomExample [file.wad] [--map name] [--sky flat] [--sky-texture name]");
        return 2;
    }
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
    glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    glutCreateWindow("DoomExample");

    app = new DoomExampleApp();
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
