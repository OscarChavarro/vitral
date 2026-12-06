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

#include "java/util/ArrayList.txx"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/GlutLabelImageProvider.h"
#include "vsdk/toolkit/gui/GlutSystem.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommand.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommandFilePoller.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommandQueue.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/MonitoredPersistenceElement.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "io/NdjsonFilePersistenceEventSink.h"
#include "viewer/Md2AssetViewer.h"

/*
A window that shows a Quake II MD2 model with `Md2AssetViewer`, and connects
it to external tools (`doc/modularVisualizerPluginsPlan.md`):

    Md2MeshExample [model.md2] [--events file] [--commands file]
                   [--select elementName type]

- `--events file`: reads the model through a `MonitoredPersistenceElement`
  and writes its events as NDJSON to the file
  (`doc/persistenceEventFormat.md`).
- `--commands file`: polls the file for `GuiViewerCommand` lines.
- `--select elementName type`: applies one command at start.

Without a model, it shows `etc/md2/samourai.md2`. Escape ends it.

C++ port of Java's `Md2MeshExample` (jogl4 MD2Example), with GLUT. C++ port
note: the Turbo C++ port has no `--connect host:port` (no socket transport
in its base library); the commands are polled at each frame, 24 times per
second, which also advances the animation.
*/

#define DEFAULT_MODEL "../../../../etc/md2/samourai.md2"

static const int WINDOW_WIDTH = 640;
static const int WINDOW_HEIGHT = 480;
/// 24 frames per second, as Java's `AnimationEventGenerator`
static const int FRAME_MILLISECONDS = 1000 / 24;

/** The command line, parsed */
class Options {
public:
    const char *modelPath;
    const char *eventsPath;
    const char *commandsPath;
    const char *selectElementName;
    const char *selectType;

    Options():
        modelPath(DEFAULT_MODEL), eventsPath(NULL), commandsPath(NULL),
        selectElementName(NULL), selectType(NULL)
    {
    }
};

static void
usage(const char *problem, const char *argument)
{
    fprintf(stderr, "Md2MeshExample: %s%s\n", problem, argument != NULL ? argument : "");
    fprintf(stderr, "Usage: Md2MeshExample [model.md2] [--events file] "
            "[--commands file] [--select elementName type]\n");
    exit(1);
}

static const char *
value(int argc, char **argv, int i, const char *option)
{
    if ( i >= argc ) {
        usage(option, " needs a value");
    }
    return argv[i];
}

static Options
parse(int argc, char **argv)
{
    Options options;
    BOOLEAN modelGiven = FALSE;
    int i;

    for ( i = 1; i < argc; i++ ) {
        if ( strcmp(argv[i], "--events") == 0 ) {
            i++;
            options.eventsPath = value(argc, argv, i, "--events");
        }
        else if ( strcmp(argv[i], "--commands") == 0 ) {
            i++;
            options.commandsPath = value(argc, argv, i, "--commands");
        }
        else if ( strcmp(argv[i], "--select") == 0 ) {
            i++;
            options.selectElementName = value(argc, argv, i, "--select");
            i++;
            options.selectType = value(argc, argv, i, "--select");
        }
        else if ( strcmp(argv[i], "--connect") == 0 ) {
            usage("--connect is not available in the Turbo C++ port", NULL);
        }
        else {
            if ( strncmp(argv[i], "--", 2) == 0 || modelGiven ) {
                usage("unknown argument ", argv[i]);
            }
            options.modelPath = argv[i];
            modelGiven = TRUE;
        }
    }
    return options;
}

class Md2MeshExampleApp {
private:
    GlutLabelImageProvider labelImageProvider;
    Md2AssetViewer viewer;
    GuiViewerCommandFilePoller *poller;

    Md2MeshExampleApp(const Md2MeshExampleApp &other);
    Md2MeshExampleApp &operator=(const Md2MeshExampleApp &other);

    /**
    Reads the model, through a monitor that writes its events when
    `--events` asks for them.
    */
    BOOLEAN loadModel(const Options &options)
    {
        String path(options.modelPath);
        int slash = path.lastIndexOf('/');
        String name = path.substring(slash + 1);
        String folder(".");
        FilePersistenceElement *file =
            FilePersistenceElement::open(options.modelPath, FilePersistenceElement::OPEN_READ);
        NdjsonFilePersistenceEventSink sink;
        MonitoredPersistenceElement *monitored = NULL;
        BOOLEAN loaded;

        if ( slash == 0 ) {
            folder = "/";
        }
        else if ( slash > 0 ) {
            folder = path.substring(0, slash);
        }
        if ( file == NULL ) {
            fprintf(stderr, "Md2MeshExample: cannot open the MD2 file \"%s\"\n",
                    options.modelPath);
            return FALSE;
        }
        if ( options.eventsPath != NULL ) {
            if ( !sink.open(options.eventsPath) ) {
                fprintf(stderr, "Md2MeshExample: cannot create \"%s\"\n", options.eventsPath);
                file->close();
                delete file;
                return FALSE;
            }
            monitored = new MonitoredPersistenceElement(file, &sink);
        }
        if ( monitored != NULL ) {
            loaded = viewer.load(monitored, name, folder);
            monitored->close();
            delete monitored;
        }
        else {
            loaded = viewer.load(file, name, folder);
            file->close();
        }
        delete file;
        sink.close();
        if ( !loaded ) {
            fprintf(stderr, "Md2MeshExample: %s\n", viewer.getLoadProblem().c_str());
        }
        return loaded;
    }

public:
    Md2MeshExampleApp(): labelImageProvider(), viewer(&labelImageProvider), poller(NULL)
    {
    }

    ~Md2MeshExampleApp()
    {
        delete poller;
    }

    BOOLEAN start(const Options &options)
    {
        if ( !OpenGL1Loader::load() ) {
            return FALSE;
        }
        if ( options.selectElementName != NULL ) {
            viewer.getCommandQueue()->push(GuiViewerCommand::selectElement(
                String(options.selectElementName), String(options.selectType)));
        }
        if ( !loadModel(options) ) {
            return FALSE;
        }
        if ( options.commandsPath != NULL ) {
            poller = new GuiViewerCommandFilePoller(String(options.commandsPath));
        }
        viewer.init();
        return TRUE;
    }

    void display()
    {
        if ( viewer.display() ) {
            glutPostRedisplay();
        }
        glutSwapBuffers();
    }

    void reshape(int width, int height)
    {
        viewer.reshape(width, height);
        glutPostRedisplay();
    }

    /** One frame of the animation: the commands of the file, then a repaint */
    void frame()
    {
        if ( poller != NULL ) {
            poller->poll(viewer.getCommandQueue());
            if ( poller->getLastStatus() != PERSISTENCE_OK ) {
                Logger::reportMessage("Md2MeshExample", Logger::WARNING, "frame",
                                      String("Cannot read the commands of \"") +
                                      poller->getFileName() + "\"");
            }
        }
        glutPostRedisplay();
    }

    void keyPressed(const KeyEvent &event)
    {
        if ( event.keycode == KeyEvent::KEY_ESC ) {
            close();
        }
        if ( viewer.keyPressed(event) ) {
            glutPostRedisplay();
        }
    }

    void keyReleased(const KeyEvent &event)
    {
        if ( viewer.keyReleased(event) ) {
            glutPostRedisplay();
        }
    }

    void mouse(int button, int state, int x, int y)
    {
        int direction;
        BOOLEAN repaint;

        if ( GlutSystem::isWheelButton(button, &direction) ) {
            if ( state == GLUT_DOWN &&
                 viewer.mouseWheelMoved(GlutSystem::glut2vsdkWheelEvent(0, direction, x, y)) ) {
                glutPostRedisplay();
            }
            return;
        }
        GlutSystem::updateMouseButtonsState(button, state);
        if ( state == GLUT_DOWN ) {
            repaint = viewer.mousePressed(GlutSystem::glut2vsdkMouseEvent(button, state, x, y));
        }
        else {
            repaint = viewer.mouseReleased(GlutSystem::glut2vsdkMouseEvent(button, state, x, y));
        }
        if ( repaint ) {
            glutPostRedisplay();
        }
    }

    void motion(int x, int y, BOOLEAN dragged)
    {
        MouseEvent event = GlutSystem::glut2vsdkMotionEvent(x, y);
        BOOLEAN repaint;

        if ( dragged ) {
            event.setModifiers(GlutSystem::getMouseButtonsDownMask());
            repaint = viewer.mouseDragged(event);
        }
        else {
            repaint = viewer.mouseMoved(event);
        }
        if ( repaint ) {
            glutPostRedisplay();
        }
    }

    void close()
    {
        viewer.dispose();
        GlutSystem::releaseResources();
        // Classic GLUT never returns from its main loop
        exit(0);
    }
};

static Md2MeshExampleApp *app = NULL;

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
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
    glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    glutCreateWindow("VITRAL Quake MD2 mesh test - OpenGL1");

    app = new Md2MeshExampleApp();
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
