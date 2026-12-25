#ifndef __WINDOW_INTERACTION__
#define __WINDOW_INTERACTION__

struct GLFWwindow;
class CameraController;
class VulkanRenderer;

/**
GLFW window events of the interactive mode: mouse and keyboard go to the
vitral camera controller (as vsdk events) and to `KeyboardInteraction`;
framebuffer size changes resize the renderer.
*/
class WindowInteraction {
  public:
    WindowInteraction();

    void attach(GLFWwindow *window, VulkanRenderer *renderer,
        CameraController *cameraController);
    /** @return true once per screenshot key press */
    bool takeScreenshotRequest();

  private:
    void onKeyboard(int key, int action, int mods);
    void onMouseMotion(double x, double y);
    void onMouseButton(int button, int action);
    void onMouseWheel(double delta);

    static WindowInteraction *fromWindow(GLFWwindow *window);
    static void keyCallback(
        GLFWwindow *window, int key, int scancode, int action, int mods);
    static void cursorPositionCallback(GLFWwindow *window, double x, double y);
    static void mouseButtonCallback(
        GLFWwindow *window, int button, int action, int mods);
    static void scrollCallback(GLFWwindow *window, double x, double y);
    static void framebufferSizeCallback(GLFWwindow *window, int w, int h);

    GLFWwindow *window;
    VulkanRenderer *renderer;
    CameraController *cameraController;
    int mouseButtonMask;
    bool screenshotRequested;
};

#endif
