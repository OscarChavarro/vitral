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
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/GlutLabelImageProvider.h"
#include "vsdk/toolkit/gui/GlutSystem.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/WindowSystemOptions.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommand.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommandFilePoller.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommandQueue.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/MonitoredPersistenceElement.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "io/NdjsonFilePersistenceEventSink.h"
#include "options/Md2ExampleOptions.h"
#include "viewer/Md2AssetViewer.h"

/*
A window that shows a Quake II MD2 model with `Md2AssetViewer`, and connects
it to external tools (`doc/agents/modularVisualizerPluginsPlan.md`):

    Md2MeshExample [--events FILE] [--commands FILE] [--select NAME TYPE]
                   [-geometry WxH+X+Y] [-title TEXT] [-display NAME] [-iconic]
                   [MODEL.md2]

(`--help` lists the options, `Md2ExampleOptions`; the window takes the
window system options, `WindowSystemOptions`.)

- `--events FILE`: reads the model through a `MonitoredPersistenceElement`
  and writes its events as NDJSON to the file
  (`doc/persistenceEventFormat.md`).
- `--commands FILE`: polls the file for `GuiViewerCommand` lines.
- `--select NAME TYPE`: applies one command at start.

Without a model, it shows `etc/md2/samourai.md2`. Escape ends it.

C++ port of Java's `Md2MeshExample` (jogl4 MD2Example), with GLUT. C++ port
note: the Turbo C++ port has no `--connect HOST:PORT` (no socket transport
in its base library); the commands are polled at each frame, 24 times per
second, which also advances the animation.
*/

static const int WINDOW_WIDTH = 640;
static const int WINDOW_HEIGHT = 480;
/// 24 frames per second, as Java's `AnimationEventGenerator`
static const int FRAME_MILLISECONDS = 1000 / 24;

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
    BOOLEAN loadModel(const Md2ExampleOptions &options)
    {
        const String &path = options.getModelFile();
        int slash = path.lastIndexOf('/');
        String name = path.substring(slash + 1);
        String folder(".");
        FilePersistenceElement *file =
            FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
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
                    path.c_str());
            return FALSE;
        }
        if ( !options.getEventsFile().isEmpty() ) {
            if ( !sink.open(options.getEventsFile().c_str()) ) {
                fprintf(stderr, "Md2MeshExample: cannot create \"%s\"\n", options.getEventsFile().c_str());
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

    BOOLEAN start(const Md2ExampleOptions &options)
    {
        if ( !OpenGL1Loader::load() ) {
            return FALSE;
        }
        if ( options.shouldSelect() ) {
            viewer.getCommandQueue()->push(GuiViewerCommand::selectElement(
                options.getSelectElementName(), options.getSelectType()));
        }
        if ( !loadModel(options) ) {
            return FALSE;
        }
        if ( !options.getCommandsFile().isEmpty() ) {
            poller = new GuiViewerCommandFilePoller(options.getCommandsFile());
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
        if ( event.getKeycode() == KeyEvent::KEY_ESC ) {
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
    Md2ExampleOptions options;
    WindowSystemOptions windowOptions(WINDOW_WIDTH, WINDOW_HEIGHT,
        "VITRAL Quake MD2 mesh test - OpenGL1", FALSE);
    CommandLineParser parser("Md2MeshExample", "[options] [MODEL.md2]");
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
