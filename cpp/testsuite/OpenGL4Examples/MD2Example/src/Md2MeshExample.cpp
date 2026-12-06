#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <glad/gl.h>
#include "vsdk/toolkit/render/opengl4/OpenGL4Loader.h"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "java/io/File.h"
#include "java/io/IOException.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/Integer.h"
#include "java/lang/NumberFormatException.h"
#include "java/lang/System.h"
#include "java/net/Socket.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/GlfwLabelImageProvider.h"
#include "vsdk/toolkit/gui/GlfwSystem.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommand.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommandFilePoller.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommandQueue.h"
#include "vsdk/toolkit/io/ConcurrentPersistenceEventQueue.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/MonitoredPersistenceElement.h"
#include "vsdk/toolkit/io/SocketGuiViewerCommandReceiver.h"
#include "viewer/Md2AssetViewer.h"

/*
A window that shows a Quake II MD2 model with `Md2AssetViewer`, and connects
it to external tools (`doc/modularVisualizerPluginsPlan.md`):

    Md2MeshExample [model.md2] [--events file] [--commands file]
                   [--connect host:port] [--select elementName type]

- `--events file`: reads the model through a `MonitoredPersistenceElement`
  and writes its events as NDJSON to the file
  (`doc/persistenceEventFormat.md`).
- `--commands file`: polls the file for `GuiViewerCommand` lines.
- `--connect host:port`: connects to an external tool; the events go out
  and the commands come in on the same socket.
- `--select elementName type`: applies one command at start.

Without a model, it shows `etc/md2/samourai.md2`. Escape ends it.

C++ port of Java's `Md2MeshExample`. C++ port notes: the window is a GLFW
one; the events of the model go to a `ConcurrentPersistenceEventQueue` for
each destination, which is written as NDJSON once the model is read (Java
writes them from a `SocketPersistenceEventReporter` thread while it reads;
the model is read in the thread that draws in both ports, so the lines are
the same); and the command file is polled from the loop of the window.
*/

static const char* const ASSETS_PATH = "../../../../";
static const int WINDOW_WIDTH = 640;
static const int WINDOW_HEIGHT = 480;
static const long long COMMAND_POLL_MILLISECONDS = 100;

/// The command line, parsed
class Options {
public:
    java::String modelPath;
    java::String eventsPath;
    java::String commandsPath;
    java::String connectHost;
    int connectPort;
    java::String selectElementName;
    java::String selectType;
    bool select;

    Options()
        : modelPath(java::String(ASSETS_PATH) + "etc/md2/samourai.md2"),
          connectPort(0), select(false)
    {
    }
};

/// Hands each event to every queue (Java: the lambda over the sinks)
class FanOutPersistenceEventSink : public PersistenceEventSink {
public:
    java::ArrayList<ConcurrentPersistenceEventQueue*> sinks;

    virtual void accept(const PersistenceEvent& event) override
    {
        for ( long i = 0; i < sinks.size(); i++ ) {
            sinks.get(i)->accept(event);
        }
    }
};

static void usage(const java::String& problem)
{
    std::fprintf(stderr, "Md2MeshExample: %s\n", problem.c_str());
    std::fprintf(stderr, "Usage: Md2MeshExample [model.md2] [--events file] "
        "[--commands file] [--connect host:port] [--select elementName type]\n");
    std::exit(1);
}

static java::String value(int argc, char** argv, int i, const char* option)
{
    if ( i >= argc ) {
        usage(java::String(option) + " needs a value");
    }
    return java::String(argv[i]);
}

static Options parse(int argc, char** argv)
{
    Options options;
    bool modelGiven = false;
    for ( int i = 1; i < argc; i++ ) {
        java::String arg(argv[i]);
        if ( arg.equals("--events") ) {
            options.eventsPath = value(argc, argv, ++i, "--events");
        }
        else if ( arg.equals("--commands") ) {
            options.commandsPath = value(argc, argv, ++i, "--commands");
        }
        else if ( arg.equals("--connect") ) {
            java::String address = value(argc, argv, ++i, "--connect");
            int colon = address.lastIndexOf(':');
            if ( colon <= 0 ) {
                usage("--connect needs host:port");
            }
            options.connectHost = address.substring(0, colon);
            try {
                options.connectPort = java::Integer::parseInt(address.substring(colon + 1));
            }
            catch ( const java::NumberFormatException& ) {
                usage("--connect needs a numeric port");
            }
        }
        else if ( arg.equals("--select") ) {
            options.selectElementName = value(argc, argv, ++i, "--select");
            options.selectType = value(argc, argv, ++i, "--select");
            options.select = true;
        }
        else {
            if ( arg.startsWith("--") || modelGiven ) {
                usage(java::String("unknown argument ") + arg);
            }
            options.modelPath = arg;
            modelGiven = true;
        }
    }
    return options;
}

/// The folder of a path, empty for none (Java: `getAbsoluteFile().getParentFile()`)
static java::String folderOf(const java::String& path)
{
    int slash = path.lastIndexOf('/');
    if ( slash < 0 ) {
        return java::String(".");
    }
    if ( slash == 0 ) {
        return java::String("/");
    }
    return path.substring(0, slash);
}

static void writeAll(java::OutputStream* output, const java::String& text)
{
    output->write((const unsigned char*)text.c_str(), 0, (int)text.length());
    output->flush();
}

class Md2MeshExample {
public:
    Md2MeshExample()
        : window(nullptr), viewer(&labelImageProvider), socket(nullptr),
          receiver(nullptr), poller(nullptr), lastPollMilliseconds(0)
    {
    }

    ~Md2MeshExample()
    {
        closeTransports();
        if ( window != nullptr ) {
            glfwMakeContextCurrent(window);
            viewer.dispose();
            glfwDestroyWindow(window);
            window = nullptr;
            glfwTerminate();
        }
    }

    bool createWindow()
    {
        if ( !glfwInit() ) {
            std::fprintf(stderr, "Failed to initialize GLFW\n");
            return false;
        }
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
        glfwWindowHint(GLFW_DEPTH_BITS, 24);
        window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT,
            "VITRAL Quake MD2 mesh test - OpenGL4", nullptr, nullptr);
        if ( window == nullptr ) {
            std::fprintf(stderr, "Failed to create GLFW window\n");
            glfwTerminate();
            return false;
        }
        glfwShowWindow(window);
        glfwFocusWindow(window);
        glfwMakeContextCurrent(window);
        glfwSetWindowUserPointer(window, this);
        glfwSwapInterval(1);

        glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
        glfwSetKeyCallback(window, keyCallback);
        glfwSetMouseButtonCallback(window, mouseButtonCallback);
        glfwSetCursorPosCallback(window, cursorPosCallback);
        glfwSetCursorEnterCallback(window, cursorEnterCallback);
        glfwSetScrollCallback(window, scrollCallback);

        if ( !OpenGL4Loader::load(glfwGetProcAddress) ) {
            return false;
        }
        viewer.attachTo([]() { glfwPostEmptyEvent(); });
        return true;
    }

    /// Connects the transports of the commands and reads the model
    void start(const Options& options)
    {
        GuiViewerCommandQueue* queue = viewer.getCommandQueue();

        if ( !options.connectHost.isEmpty() ) {
            socket = new java::net::Socket(options.connectHost, options.connectPort);
            if ( !socket->isConnected() ) {
                throw java::IOException(java::String("Cannot connect to ") +
                    options.connectHost + ":" + java::String::valueOf(options.connectPort));
            }
            receiver = new SocketGuiViewerCommandReceiver(queue, socket);
            receiver->start();
        }
        if ( options.select ) {
            queue->push(GuiViewerCommand::selectElement(options.selectElementName,
                options.selectType));
        }
        loadModel(options);
        if ( !options.commandsPath.isEmpty() ) {
            poller = new GuiViewerCommandFilePoller(java::File(options.commandsPath));
        }
    }

    void run()
    {
        viewer.init();
        int framebufferWidth = 0;
        int framebufferHeight = 0;
        glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
        viewer.reshape(framebufferWidth, framebufferHeight);

        while ( !glfwWindowShouldClose(window) ) {
            glfwWaitEventsTimeout(COMMAND_POLL_MILLISECONDS / 1000.0);
            pollCommands();
            viewer.display();
            glfwSwapBuffers(window);
        }
    }

    void closeTransports()
    {
        if ( receiver != nullptr ) {
            try {
                receiver->close();
            }
            catch ( const java::IOException& e ) {
                std::fprintf(stderr, "Md2MeshExample: %s\n", e.getMessage().c_str());
            }
            delete receiver;
            receiver = nullptr;
        }
        if ( socket != nullptr ) {
            socket->close();
            delete socket;
            socket = nullptr;
        }
        delete poller;
        poller = nullptr;
    }

private:
    GLFWwindow* window;
    GlfwLabelImageProvider labelImageProvider;
    Md2AssetViewer viewer;
    java::net::Socket* socket;
    SocketGuiViewerCommandReceiver* receiver;
    GuiViewerCommandFilePoller* poller;
    long long lastPollMilliseconds;

    /**
    Reads the model, through a monitor that reports its events when `--events`
    or `--connect` ask for them.
    */
    void loadModel(const Options& options)
    {
        java::File modelFile(options.modelPath);
        ConcurrentPersistenceEventQueue fileEvents;
        ConcurrentPersistenceEventQueue socketEvents;
        FanOutPersistenceEventSink sinks;

        if ( !options.eventsPath.isEmpty() ) {
            sinks.sinks.add(&fileEvents);
        }
        if ( socket != nullptr ) {
            sinks.sinks.add(&socketEvents);
        }

        FilePersistenceElement* file = FilePersistenceElement::open(
            options.modelPath.c_str(), FilePersistenceElement::OPEN_READ);
        if ( file == nullptr ) {
            throw java::IOException(options.modelPath + " (No such file or directory)");
        }
        MonitoredPersistenceElement* source = sinks.sinks.isEmpty() ? nullptr :
            new MonitoredPersistenceElement(file, &sinks);
        try {
            viewer.load(source != nullptr ? (PersistenceElement*)source : file,
                modelFile.getName(), folderOf(options.modelPath));
        }
        catch ( ... ) {
            closeSource(source, file);
            reportEvents(options, fileEvents, socketEvents);
            throw;
        }
        closeSource(source, file);
        reportEvents(options, fileEvents, socketEvents);
    }

    static void closeSource(MonitoredPersistenceElement* source,
        FilePersistenceElement* file)
    {
        if ( source != nullptr ) {
            source->close();
            delete source;
        }
        else {
            file->close();
        }
        delete file;
    }

    /// Writes the events of the model as NDJSON to the file and to the socket
    void reportEvents(const Options& options,
        ConcurrentPersistenceEventQueue& fileEvents,
        ConcurrentPersistenceEventQueue& socketEvents)
    {
        if ( !options.eventsPath.isEmpty() ) {
            java::String lines;
            fileEvents.drainAsNdjson(&lines);
            FILE* out = std::fopen(options.eventsPath.c_str(), "wb");
            if ( out == nullptr ) {
                throw java::IOException(options.eventsPath + " (cannot be written)");
            }
            std::fwrite(lines.c_str(), 1, lines.length(), out);
            std::fclose(out);
        }
        if ( socket != nullptr ) {
            java::String lines;
            socketEvents.drainAsNdjson(&lines);
            writeAll(socket->getOutputStream(), lines);
        }
    }

    void pollCommands()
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
            poller->poll(viewer.getCommandQueue());
        }
        catch ( const java::IOException& e ) {
            Logger::reportMessage("Md2MeshExample", Logger::WARNING,
                "Md2MeshExample", java::String("Cannot read the commands: ") + e.getMessage());
        }
    }

    static Md2MeshExample* of(GLFWwindow* win)
    {
        return static_cast<Md2MeshExample*>(glfwGetWindowUserPointer(win));
    }

    static void framebufferSizeCallback(GLFWwindow* win, int width, int height)
    {
        Md2MeshExample* app = of(win);
        if ( app != nullptr ) {
            app->viewer.reshape(width, height);
        }
    }

    static void keyCallback(GLFWwindow* win, int key, int, int action, int mods)
    {
        Md2MeshExample* app = of(win);
        if ( app == nullptr ) {
            return;
        }
        KeyEvent event = GlfwSystem::glfw2vsdkKeyEvent(key, mods);
        if ( action == GLFW_PRESS || action == GLFW_REPEAT ) {
            if ( event.keycode == KeyEvent::KEY_ESC ) {
                glfwSetWindowShouldClose(win, GLFW_TRUE);
                return;
            }
            app->viewer.keyPressed(event);
        }
        else if ( action == GLFW_RELEASE ) {
            app->viewer.keyReleased(event);
        }
    }

    static void mouseButtonCallback(GLFWwindow* win, int button, int action, int)
    {
        Md2MeshExample* app = of(win);
        if ( app == nullptr ) {
            return;
        }
        double xpos = 0.0;
        double ypos = 0.0;
        glfwGetCursorPos(win, &xpos, &ypos);
        MouseEvent event = GlfwSystem::glfw2vsdkMouseEvent(button, action, xpos, ypos);
        if ( action == GLFW_PRESS ) {
            app->viewer.mousePressed(event);
        }
        else if ( action == GLFW_RELEASE ) {
            app->viewer.mouseReleased(event);
            app->viewer.mouseClicked(event);
        }
    }

    static void cursorPosCallback(GLFWwindow* win, double xpos, double ypos)
    {
        Md2MeshExample* app = of(win);
        if ( app == nullptr ) {
            return;
        }
        MouseEvent event = GlfwSystem::glfw2vsdkMotionEvent(xpos, ypos);
        int leftButton = glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_LEFT);
        int middleButton = glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_MIDDLE);
        int rightButton = glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_RIGHT);
        int modifiers = 0;
        if ( leftButton == GLFW_PRESS ) modifiers |= MouseEvent::BUTTON1_DOWN_MASK;
        if ( middleButton == GLFW_PRESS ) modifiers |= MouseEvent::BUTTON2_DOWN_MASK;
        if ( rightButton == GLFW_PRESS ) modifiers |= MouseEvent::BUTTON3_DOWN_MASK;
        event.setModifiers(modifiers);
        if ( modifiers != 0 ) {
            app->viewer.mouseDragged(event);
        }
        else {
            app->viewer.mouseMoved(event);
        }
    }

    static void cursorEnterCallback(GLFWwindow* win, int entered)
    {
        Md2MeshExample* app = of(win);
        if ( app == nullptr ) {
            return;
        }
        double xpos = 0.0;
        double ypos = 0.0;
        glfwGetCursorPos(win, &xpos, &ypos);
        MouseEvent event = GlfwSystem::glfw2vsdkMotionEvent(xpos, ypos);
        if ( entered ) {
            app->viewer.mouseEntered(event);
        }
        else {
            app->viewer.mouseExited(event);
        }
    }

    static void scrollCallback(GLFWwindow* win, double xoffset, double yoffset)
    {
        Md2MeshExample* app = of(win);
        if ( app != nullptr ) {
            app->viewer.mouseWheelMoved(GlfwSystem::glfw2vsdkWheelEvent(xoffset, yoffset));
        }
    }

    Md2MeshExample(const Md2MeshExample& other);
    Md2MeshExample& operator=(const Md2MeshExample& other);
};

int main(int argc, char** argv)
{
    Options options = parse(argc, argv);
    Md2MeshExample example;
    if ( !example.createWindow() ) {
        return 1;
    }
    try {
        example.start(options);
        example.run();
    }
    catch ( const java::IOException& e ) {
        Logger::reportMessage("Md2MeshExample", Logger::ERROR, "Md2MeshExample",
            java::String("Input/Output error: ") + e.getMessage());
        example.closeTransports();
        return 1;
    }
    catch ( const java::IllegalStateException& e ) {
        Logger::reportMessage("Md2MeshExample", Logger::ERROR, "Md2MeshExample",
            e.getMessage());
        return 1;
    }
    return 0;
}
