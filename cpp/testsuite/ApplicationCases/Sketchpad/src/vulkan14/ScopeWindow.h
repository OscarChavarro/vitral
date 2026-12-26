#ifndef __SCOPE_WINDOW__
#define __SCOPE_WINDOW__

#include "vsdk/toolkit/environment/sketchpad/shell/SketchpadPanel.h"
#include "vsdk/toolkit/media/crt/CrtDisplay.h"
#include "vsdk/toolkit/media/crt/CrtFrame.h"
#include "vsdk/toolkit/render/vulkan14/crt/VulkanCrtRenderer.h"

#include "vulkan14/CrtOutput.h"

struct GLFWwindow;
class SketchpadSession;
class SketchpadShell;

/**
The window with the scope and the panel: gives the mouse and the keyboard to
the shell, and draws. It also works without a window, for captures.
*/
class ScopeWindow {
  private:
    static const int NO_KNOB = -1;

    SketchpadShell &shell;
    CrtDisplay display;
    CrtFrame frame;
    CrtOutput output;
    VulkanCrtRenderer renderer;
    SketchpadPanel panel;
    /// BORROW: window of the program, or null; destroyed by the program after this object.
    GLFWwindow *windowRef;
    /// BORROW: session of the workspace presented the last time, only to compare; never deleted here.
    const SketchpadSession *presentedRef;
    // What the panel shows, and the milliseconds until it can change again
    java::String panelText;
    double panelWait;
    bool panning;
    int turningKnob;
    double lastX;
    double lastY;

    bool toScope(double windowX, double windowY, double &outX, double &outY) const;
    void getCursor(double &outX, double &outY) const;
    void describeDisplay();
    void updatePanel(double seconds);

    bool isShiftDown() const;
    void onMotion();
    void onMouseButton(int button, bool pressed);
    void onWheel(double amount);
    void onKey(int key);

    static ScopeWindow *fromWindow(GLFWwindow *windowRef);
    static void motionCallback(GLFWwindow *windowRef, double x, double y);
    static void buttonCallback(GLFWwindow *windowRef, int button, int action, int mods);
    static void wheelCallback(GLFWwindow *windowRef, double x, double y);
    static void keyCallback(GLFWwindow *windowRef, int key, int scancode, int action, int mods);
    static void characterCallback(GLFWwindow *windowRef, unsigned int code);
    static void sizeCallback(GLFWwindow *windowRef, int width, int height);
    static void enterCallback(GLFWwindow *windowRef, int entered);

    ScopeWindow(const ScopeWindow &);
    ScopeWindow &operator=(const ScopeWindow &);

  public:
    explicit ScopeWindow(SketchpadShell &inShell);

    CrtDisplay &getDisplay() { return display; }
    VulkanCrtRenderer &getRenderer() { return renderer; }
    /// BORROW: `inWindowRef`: see `windowRef`.
    void attach(GLFWwindow *inWindowRef);
    /** @param seconds from the previous frame */
    void drawFrame(double seconds);
};

#endif
