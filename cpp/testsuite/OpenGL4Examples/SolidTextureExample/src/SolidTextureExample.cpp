#include <cstdio>

#include <glad/gl.h>
#include "vsdk/toolkit/render/opengl4/OpenGL4Loader.h"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "java/io/File.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/gui/camera/CameraControllerOrbiter.h"
#include "vsdk/toolkit/gui/GlfwLabelImageProvider.h"
#include "vsdk/toolkit/gui/GlfwSystem.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/RendererConfigurationController.h"
#include "vsdk/toolkit/gui/WindowSystemOptions.h"
#include "vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceNetworkClient.h"
#include "vsdk/toolkit/gui/viewport/ViewportElementScaler.h"
#include "vsdk/toolkit/gui/viewport/ViewportSet.h"
#include "vsdk/toolkit/io/geometry/EnvironmentPersistence.h"
#include "animation/AnimationController.h"
#include "gui/SolidTextureKeyboardInteractionTechniques.h"
#include "gui/SolidTextureMouseInteractionTechniques.h"
#include "gui/TangibleInterfaceInteractionTechniques.h"
#include "model/SolidTextureModel.h"
#include "options/SolidTextureExampleOptions.h"
#include "render/Jogl4DebuggerRenderer.h"

static const int WINDOW_WIDTH = 640;
static const int WINDOW_HEIGHT = 480;

static const char* operationModeName(OperationMode mode)
{
    return mode == OperationMode::MESH_MODEL ? "MESH_MODEL" : "TEXTURE_2D_STACK";
}

class SolidTextureExampleApp {
public:
    SolidTextureExampleApp()
        : window(0), cameraController(0),
          qualityController(0), mouseInteractionTechniques(0),
          keyboardInteractionTechniques(0), tangibleInterfaceClient(0),
          tangibleInteractionTechniques(0), renderer(&model, &labelImageProvider),
          shouldClose(false), titleFollowsModel(true)
    {
    }

    ~SolidTextureExampleApp()
    {
        cleanup();
    }

    bool init(const SolidTextureExampleOptions& options, const WindowSystemOptions& windowOptions)
    {
        titleFollowsModel = !windowOptions.isTitleGiven();
        GlfwSystem::prepareInitialization(windowOptions);
        if ( !glfwInit() ) {
            std::fprintf(stderr, "Failed to initialize GLFW\n");
            return false;
        }
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
        // Without -geometry, a normal window covering the whole usable area of
        // the desktop (not full screen: menu bars, docks and task bars stay
        // visible)
        glfwWindowHint(GLFW_MAXIMIZED, windowOptions.isGeometryGiven() ? GLFW_FALSE : GLFW_TRUE);

        window = GlfwSystem::createWindow(windowOptions);
        if ( window == 0 ) {
            std::fprintf(stderr, "Failed to create GLFW window\n");
            glfwTerminate();
            return false;
        }
        requestKeyboardFocus();
        glfwMakeContextCurrent(window);
        glfwSetWindowUserPointer(window, this);
        glfwSwapInterval(1);
        glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
        glfwSetKeyCallback(window, keyCallback);
        glfwSetMouseButtonCallback(window, mouseButtonCallback);
        glfwSetCursorPosCallback(window, cursorPosCallback);
        glfwSetScrollCallback(window, scrollCallback);

        if ( !OpenGL4Loader::load(glfwGetProcAddress) ) return false;
        if ( !loadScene(options.getSceneFile().c_str()) ) return false;

        options.applyTo(model);
        cameraController = new CameraControllerOrbiter(model.getCamera());
        qualityController = new RendererConfigurationController(model.getQualitySelection());
        mouseInteractionTechniques = new SolidTextureMouseInteractionTechniques(cameraController);
        keyboardInteractionTechniques =
            new SolidTextureKeyboardInteractionTechniques(
                &model, cameraController, qualityController, &shouldClose);

        if ( !renderer.init() ) {
            std::fprintf(stderr, "Failed to initialize solid texture renderer\n");
            return false;
        }
        configureOverlayScreenResolution();
        // The window is maximized when created, so its framebuffer size is
        // only known now
        int framebufferWidth = 0;
        int framebufferHeight = 0;
        glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
        renderer.reshape(framebufferWidth, framebufferHeight);
        animationController.start(&model, [this]() { requestRepaint(); });
        std::printf("Searching tangible interface server on %s\n",
                    model.getTangibleServiceUrl().c_str());
        tangibleInterfaceClient =
            new TangibleInterfaceNetworkClient(model.getTangibleServiceUrl());
        tangibleInteractionTechniques =
            new TangibleInterfaceInteractionTechniques(&model, [this]() { requestRepaint(); });
        tangibleInterfaceClient->addListener(tangibleInteractionTechniques);
        tangibleInterfaceClient->run();
        updateWindowTitle();
        return true;
    }

    void run()
    {
        while ( !glfwWindowShouldClose(window) && !shouldClose ) {
            glfwPollEvents();
            draw();
            glfwSwapBuffers(window);
        }
    }

private:
    GLFWwindow* window;
    SolidTextureModel model;
    CameraControllerOrbiter* cameraController;
    RendererConfigurationController* qualityController;
    SolidTextureMouseInteractionTechniques* mouseInteractionTechniques;
    SolidTextureKeyboardInteractionTechniques* keyboardInteractionTechniques;
    TangibleInterfaceNetworkClient* tangibleInterfaceClient;
    TangibleInterfaceInteractionTechniques* tangibleInteractionTechniques;
    GlfwLabelImageProvider labelImageProvider;
    Jogl4DebuggerRenderer renderer;
    AnimationController animationController;
    bool shouldClose;
    /// Whether the title shows the state of the model (false when -title gives it)
    bool titleFollowsModel;

    bool loadScene(const char* fileName)
    {
        if ( fileName == 0 ) {
            std::fprintf(stderr, "File not specified\n");
            return false;
        }
        java::File file(fileName);
        if ( !file.exists() || !file.canRead() ) {
            std::fprintf(stderr, "Failed to read file: %s\n", fileName);
            return false;
        }
        try {
            EnvironmentPersistence::importEnvironment(file, model.getScene());
            model.configureInitialViewAndLightToScene();
        }
        catch ( ... ) {
            std::fprintf(stderr, "Failed to import scene\n");
            return false;
        }
        return true;
    }

    /**
    Asks the window manager to make this application the foreground one and
    gives it the keyboard focus, so key presses reach it without the user
    having to select the window first (i.e. when launched from a terminal,
    which otherwise keeps the focus).
    */
    void requestKeyboardFocus()
    {
        glfwShowWindow(window);
        glfwFocusWindow(window);
    }

    /**
    Overlay texts (input gizmo boxes) follow the screen resolution, in
    pixels (not in screen coordinates).
    */
    void configureOverlayScreenResolution()
    {
        GLFWmonitor* monitor = glfwGetPrimaryMonitor();
        const GLFWvidmode* mode = monitor != 0 ? glfwGetVideoMode(monitor) : 0;
        if ( mode == 0 ) {
            return;
        }
        float scaleX = 1.0f;
        float scaleY = 1.0f;
        glfwGetMonitorContentScale(monitor, &scaleX, &scaleY);
        renderer.getViewportSet()->getElementScaler()->setScreenResolution(
            (int)(mode->width * scaleX + 0.5f),
            (int)(mode->height * scaleY + 0.5f));
    }

    void draw()
    {
        renderer.display();
    }

    void requestRepaint()
    {
        updateWindowTitle();
        if ( window != 0 ) glfwPostEmptyEvent();
    }

    void updateWindowTitle()
    {
        if ( window == 0 || !titleFollowsModel || !model.isHudVisible() ) return;
        RendererConfiguration* quality = model.getQualitySelection();
        char title[640];
        std::snprintf(title, sizeof(title),
            "VITRAL solid texture - mode[1]=%s size[2,3]=%d texture[4,5]=%s animation[a]=%s ray[r]"
            " render[F1-F3,F8,F7]=%s %s %s %s / %s",
            operationModeName(model.getOperationMode()),
            model.getSolidTextureSize(),
            solidTextureExampleColorName(model.getSelectedSolidTexture()),
            model.isAnimationEnabled() ? "PLAY" : "STOP",
            quality->isPointsSet() ? "POINTS" : "points",
            quality->isWiresSet() ? "WIRES" : "wires",
            quality->isSurfacesSet() ? "SURFACES" : "surfaces",
            quality->isTextureSet() ? "TEXTURE" : "texture",
            ShadingTypeUtil::name(quality->getShadingTypeEnum()));
        glfwSetWindowTitle(window, title);
    }

    void cleanup()
    {
        animationController.stop();
        if ( tangibleInterfaceClient != 0 ) {
            tangibleInterfaceClient->disconnect();
            delete tangibleInterfaceClient;
            tangibleInterfaceClient = 0;
        }
        delete tangibleInteractionTechniques;
        tangibleInteractionTechniques = 0;
        renderer.dispose();
        delete mouseInteractionTechniques;
        delete keyboardInteractionTechniques;
        delete qualityController;
        delete cameraController;
        mouseInteractionTechniques = 0;
        keyboardInteractionTechniques = 0;
        qualityController = 0;
        cameraController = 0;
        if ( window != 0 ) {
            glfwDestroyWindow(window);
            window = 0;
        }
        glfwTerminate();
    }

    static void framebufferSizeCallback(GLFWwindow* win, int width, int height)
    {
        SolidTextureExampleApp* app =
            static_cast<SolidTextureExampleApp*>(glfwGetWindowUserPointer(win));
        if ( app != 0 ) app->renderer.reshape(width, height);
    }

    static void keyCallback(GLFWwindow* win, int key, int, int action, int mods)
    {
        SolidTextureExampleApp* app =
            static_cast<SolidTextureExampleApp*>(glfwGetWindowUserPointer(win));
        if ( app == 0 || app->keyboardInteractionTechniques == 0 ) return;
        KeyEvent event = GlfwSystem::glfw2vsdkKeyEvent(key, mods);
        if ( action == GLFW_PRESS || action == GLFW_REPEAT ) {
            if ( app->keyboardInteractionTechniques->processKeyPressedEvent(event) ) {
                app->requestRepaint();
            }
        }
        else if ( action == GLFW_RELEASE ) {
            if ( app->keyboardInteractionTechniques->processKeyReleasedEvent(event) ) {
                app->requestRepaint();
            }
        }
    }

    static void mouseButtonCallback(GLFWwindow* win, int button, int action, int)
    {
        SolidTextureExampleApp* app =
            static_cast<SolidTextureExampleApp*>(glfwGetWindowUserPointer(win));
        if ( app == 0 || app->mouseInteractionTechniques == 0 ) return;
        double xpos = 0.0, ypos = 0.0;
        glfwGetCursorPos(win, &xpos, &ypos);
        MouseEvent event = GlfwSystem::glfw2vsdkMouseEvent(button, action, xpos, ypos);
        bool repaint = action == GLFW_PRESS ?
            app->mouseInteractionTechniques->processMousePressedEvent(event) :
            app->mouseInteractionTechniques->processMouseReleasedEvent(event);
        if ( repaint ) app->requestRepaint();
    }

    static void cursorPosCallback(GLFWwindow* win, double xpos, double ypos)
    {
        SolidTextureExampleApp* app =
            static_cast<SolidTextureExampleApp*>(glfwGetWindowUserPointer(win));
        if ( app == 0 || app->mouseInteractionTechniques == 0 ) return;
        MouseEvent event = GlfwSystem::glfw2vsdkMotionEvent(xpos, ypos);
        int leftButton = glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_LEFT);
        int middleButton = glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_MIDDLE);
        int rightButton = glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_RIGHT);
        int modifiers = 0;
        if ( leftButton == GLFW_PRESS ) modifiers |= MouseEvent::BUTTON1_DOWN_MASK;
        if ( middleButton == GLFW_PRESS ) modifiers |= MouseEvent::BUTTON2_DOWN_MASK;
        if ( rightButton == GLFW_PRESS ) modifiers |= MouseEvent::BUTTON3_DOWN_MASK;
        event.setModifiers(modifiers);
        bool repaint = (leftButton == GLFW_PRESS || middleButton == GLFW_PRESS ||
                        rightButton == GLFW_PRESS) ?
            app->mouseInteractionTechniques->processMouseDraggedEvent(event) :
            app->mouseInteractionTechniques->processMouseMovedEvent(event);
        if ( repaint ) app->requestRepaint();
    }

    static void scrollCallback(GLFWwindow* win, double xoffset, double yoffset)
    {
        SolidTextureExampleApp* app =
            static_cast<SolidTextureExampleApp*>(glfwGetWindowUserPointer(win));
        if ( app == 0 || app->mouseInteractionTechniques == 0 ) return;
        MouseEvent event = GlfwSystem::glfw2vsdkWheelEvent(xoffset, yoffset);
        if ( app->mouseInteractionTechniques->processMouseWheelEvent(event) ) {
            app->requestRepaint();
        }
    }
};

int main(int argc, char** argv)
{
    SolidTextureExampleOptions options;
    WindowSystemOptions windowOptions(WINDOW_WIDTH, WINDOW_HEIGHT, "VITRAL solid texture test - OpenGL4", false);
    CommandLineParser parser("SolidTextureExample", "[options] FILE");
    options.configure(parser);
    parser.addGroup(windowOptions);
    const CommandLineParseResult result = parser.parse(argc, argv);
    int exitCode = 0;
    if ( CommandLineParser::reportOutcome(parser, result, &exitCode) ) {
        return exitCode;
    }
    options.takeOperands(result);

    SolidTextureExampleApp app;
    if ( !app.init(options, windowOptions) ) return 1;
    app.run();
    return 0;
}
