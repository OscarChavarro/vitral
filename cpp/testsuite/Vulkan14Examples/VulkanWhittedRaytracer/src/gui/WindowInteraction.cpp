#include <GLFW/glfw3.h>

#include "gui/KeyboardInteraction.h"
#include "gui/WindowInteraction.h"
#include "render/orchestration/VulkanRenderer.h"
#include "vsdk/toolkit/gui/camera/CameraController.h"
#include "vsdk/toolkit/gui/GlfwSystem.h"

WindowInteraction::WindowInteraction()
    : window(nullptr), renderer(nullptr), cameraController(nullptr),
      mouseButtonMask(0), screenshotRequested(false)
{
}

void
WindowInteraction::attach(GLFWwindow *inWindow, VulkanRenderer *inRenderer,
    CameraController *inCameraController)
{
    window = inWindow;
    renderer = inRenderer;
    cameraController = inCameraController;
    glfwSetWindowUserPointer(window, this);
    glfwSetKeyCallback(window, &keyCallback);
    glfwSetCursorPosCallback(window, &cursorPositionCallback);
    glfwSetMouseButtonCallback(window, &mouseButtonCallback);
    glfwSetScrollCallback(window, &scrollCallback);
    glfwSetFramebufferSizeCallback(window, &framebufferSizeCallback);
}

bool
WindowInteraction::takeScreenshotRequest()
{
    const bool requested = screenshotRequested;
    screenshotRequested = false;
    return requested;
}

void
WindowInteraction::onKeyboard(int key, int action, int mods)
{
    if (action != GLFW_RELEASE) {
        if (key == GLFW_KEY_ESCAPE) {
            glfwSetWindowShouldClose(window, 1);
            return;
        }
        if (KeyboardInteraction::onKeyPressed(key, action == GLFW_REPEAT,
                renderer->getAnimationController(), renderer->getSettings())) {
            screenshotRequested = true;
        }
    }

    if (KeyboardInteraction::isReservedKey(key)) {
        return;
    }
    KeyEvent keyEvent = GlfwSystem::glfw2vsdkKeyEvent(key, mods);
    if (action == GLFW_PRESS) {
        cameraController->processKeyPressedEvent(keyEvent);
    }
    else if (action == GLFW_RELEASE) {
        cameraController->processKeyReleasedEvent(keyEvent);
    }
}

void
WindowInteraction::onMouseMotion(double x, double y)
{
    MouseEvent event = GlfwSystem::glfw2vsdkMotionEvent(
        static_cast<int>(x), static_cast<int>(y));
    event.setModifiers(mouseButtonMask);
    if (mouseButtonMask != 0) {
        cameraController->processMouseDraggedEvent(event);
    }
    else {
        cameraController->processMouseMovedEvent(event);
    }
}

void
WindowInteraction::onMouseButton(int button, int action)
{
    int buttonMask = 0;
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        buttonMask = MouseEvent::BUTTON1_DOWN_MASK;
    }
    else if (button == GLFW_MOUSE_BUTTON_MIDDLE) {
        buttonMask = MouseEvent::BUTTON2_DOWN_MASK;
    }
    else if (button == GLFW_MOUSE_BUTTON_RIGHT) {
        buttonMask = MouseEvent::BUTTON3_DOWN_MASK;
    }

    double x;
    double y;
    glfwGetCursorPos(window, &x, &y);
    MouseEvent event = GlfwSystem::glfw2vsdkMouseEvent(button, action, x, y);
    if (action == GLFW_PRESS) {
        mouseButtonMask |= buttonMask;
        event.setModifiers(mouseButtonMask);
        cameraController->processMousePressedEvent(event);
    }
    else if (action == GLFW_RELEASE) {
        mouseButtonMask &= ~buttonMask;
        event.setModifiers(mouseButtonMask);
        cameraController->processMouseReleasedEvent(event);
    }
}

void
WindowInteraction::onMouseWheel(double delta)
{
    MouseEvent event = GlfwSystem::glfw2vsdkWheelEvent(
        0.0, static_cast<double>(static_cast<int>(delta)));
    event.setModifiers(mouseButtonMask);
    cameraController->processMouseWheelEvent(event);
}

WindowInteraction *
WindowInteraction::fromWindow(GLFWwindow *window)
{
    return static_cast<WindowInteraction *>(glfwGetWindowUserPointer(window));
}

void
WindowInteraction::keyCallback(
    GLFWwindow *window, int key, int scancode, int action, int mods)
{
    (void)scancode;
    fromWindow(window)->onKeyboard(key, action, mods);
}

void
WindowInteraction::cursorPositionCallback(GLFWwindow *window, double x, double y)
{
    fromWindow(window)->onMouseMotion(x, y);
}

void
WindowInteraction::mouseButtonCallback(
    GLFWwindow *window, int button, int action, int mods)
{
    (void)mods;
    fromWindow(window)->onMouseButton(button, action);
}

void
WindowInteraction::scrollCallback(GLFWwindow *window, double x, double y)
{
    (void)x;
    fromWindow(window)->onMouseWheel(y);
}

void
WindowInteraction::framebufferSizeCallback(GLFWwindow *window, int w, int h)
{
    if (w > 0 && h > 0) {
        fromWindow(window)->renderer->resize(
            static_cast<uint32_t>(w), static_cast<uint32_t>(h));
    }
}
