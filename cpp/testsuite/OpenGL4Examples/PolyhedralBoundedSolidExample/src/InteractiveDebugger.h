#ifndef __POLYHEDRAL_EXAMPLE_INTERACTIVE_DEBUGGER__
#define __POLYHEDRAL_EXAMPLE_INTERACTIVE_DEBUGGER__

#include "java/util/concurrent/atomic/AtomicLong.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/gui/GlfwLabelImageProvider.h"
#include "animation/SolidAnimationController.h"
#include "gui/DebuggerKeyboardInteractionTechniques.h"
#include "gui/DebuggerMouseInteractionTechniques.h"
#include "models/SolidModelNames.h"
#include "render/Jogl4DebuggerRenderer.h"

struct GLFWwindow;
class DebuggerModel;
class WindowSystemOptions;

/**
C++ port of Java's `InteractiveDebugger`.

C++ port notes:
- The Swing `JFrame` with its `GLCanvas` is one GLFW window; the AWT
  listeners are GLFW callbacks. GLFW has no "clicked" nor "entered" mouse
  events of its own: a press released without motion is a click and the
  cursor enter callback gives the entered/exited events.
- `repaintCanvas` asks for a new frame; frames are drawn by the event loop
  on the thread owning the OpenGL context (the animation thread only asks
  for them, as Java's `GLCanvas.display` from that thread is serialized by
  JOGL).
- Full screen switches the same window to the primary monitor (and back to
  the windowed bounds), instead of making a new frame; the macOS native full
  screen path does not apply.
*/
class InteractiveDebugger {
public:
    /**
    @param windowOptions size, place, title and state of the window (not
    copied: they must outlive the debugger)
    */
    InteractiveDebugger(DebuggerModel& model,
        const WindowSystemOptions& windowOptions);
    ~InteractiveDebugger();

    static void launch(DebuggerModel& model,
        const WindowSystemOptions& windowOptions);

    /// Defaults of the window system options of the program
    static const char* getDefaultWindowTitle();
    static int getDefaultWindowWidth();
    static int getDefaultWindowHeight();

private:
    static const char* const DEFAULT_WINDOW_TITLE;
    static const int DEFAULT_WINDOW_WIDTH = 1024;
    static const int DEFAULT_WINDOW_HEIGHT = 768;

    DebuggerModel& model;
    const WindowSystemOptions& windowOptions;
    DebuggerKeyboardInteractionTechniques keyboardInteractionTechniques;
    DebuggerMouseInteractionTechniques mouseInteractionTechniques;
    GlfwLabelImageProvider labels;
    Jogl4DebuggerRenderer joglDebuggerRenderer;
    SolidAnimationController solidAnimationController;
    bool shutdownRequested;
    /// Frames asked for (by any thread) and not drawn yet
    java::AtomicLong pendingRepaints;
    bool mouseMovedSincePress;

    class KeyActions;

    bool createMainWindow(bool fullScreenMode);
    void run();
    void rebuildSolid();
    void repaintCanvas();
    void displayFrame();
    void exportCurrentSolidToStl();
    Vector3Dd calculateSolidCenter();
    void recenterOrbiterAfterModelChange(SolidModelNames previousModelName,
        const Vector3Dd& previousPointOfInterest);
    void toggleFullscreenMode();
    void shutdownApplication();

    static InteractiveDebugger* of(GLFWwindow* window);
    static void framebufferSizeCallback(GLFWwindow* window, int width,
        int height);
    static void windowRefreshCallback(GLFWwindow* window);
    static void windowCloseCallback(GLFWwindow* window);
    static void keyCallback(GLFWwindow* window, int key, int scancode,
        int action, int mods);
    static void mouseButtonCallback(GLFWwindow* window, int button,
        int action, int mods);
    static void cursorPosCallback(GLFWwindow* window, double x, double y);
    static void cursorEnterCallback(GLFWwindow* window, int entered);
    static void scrollCallback(GLFWwindow* window, double xoffset,
        double yoffset);
};

#endif
