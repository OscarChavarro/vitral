#include <GLFW/glfw3.h>

#include "gui/WindowInteraction.h"
#include "simulation/CrtSimulation.h"
#include "vsdk/toolkit/gui/camera/CameraController.h"
#include "vsdk/toolkit/gui/GlfwSystem.h"
#include "vsdk/toolkit/render/vulkan14/crt/VulkanCrtRenderer.h"

WindowInteraction::WindowInteraction()
    : window(nullptr), simulation(nullptr), renderer(nullptr),
      cameraController(nullptr), mouseButtonMask(0), cameraChanged(false)
{
}

void
WindowInteraction::attach(GLFWwindow *inWindow, CrtSimulation *inSimulation,
    VulkanCrtRenderer *inRenderer, CameraController *inCameraController)
{
    window = inWindow;
    simulation = inSimulation;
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
WindowInteraction::takeCameraChanged()
{
    const bool changed = cameraChanged;
    cameraChanged = false;
    return changed;
}

bool
WindowInteraction::onSimulatorKey(int key)
{
    switch (key) {
    case GLFW_KEY_SPACE:
        simulation->eraseAll();
        return true;
    case GLFW_KEY_0:
    case GLFW_KEY_KP_0:
        simulation->burnInAndErase();
        return true;
    case GLFW_KEY_1:
    case GLFW_KEY_KP_1:
        simulation->getDisplay().toggleSlowMotion();
        return true;
    case GLFW_KEY_EQUAL:
    case GLFW_KEY_KP_ADD:
        simulation->getDisplay().changeSlowMotionFactor(2.0);
        return true;
    case GLFW_KEY_MINUS:
    case GLFW_KEY_KP_SUBTRACT:
        simulation->getDisplay().changeSlowMotionFactor(0.5);
        return true;
    case GLFW_KEY_ENTER:
    case GLFW_KEY_KP_ENTER:
        simulation->requestRedraw();
        return true;
    case GLFW_KEY_T:
        simulation->toggleDisplayModel();
        return true;
    case GLFW_KEY_C:
        simulation->getDisplay().nextPhosphor();
        return true;
    case GLFW_KEY_H:
        simulation->toggleHiddenLines();
        return true;
    default:
        return false;
    }
}

void
WindowInteraction::onKeyboard(int key, int action, int mods)
{
    if (action == GLFW_PRESS && key == GLFW_KEY_ESCAPE) {
        glfwSetWindowShouldClose(window, 1);
        return;
    }
    if (action == GLFW_PRESS && onSimulatorKey(key)) {
        return;
    }
    switch (key) {
    case GLFW_KEY_SPACE: case GLFW_KEY_0: case GLFW_KEY_KP_0: case GLFW_KEY_1:
    case GLFW_KEY_KP_1: case GLFW_KEY_EQUAL: case GLFW_KEY_KP_ADD:
    case GLFW_KEY_MINUS: case GLFW_KEY_KP_SUBTRACT: case GLFW_KEY_ENTER:
    case GLFW_KEY_KP_ENTER: case GLFW_KEY_T: case GLFW_KEY_C: case GLFW_KEY_H:
        // Repeats and releases of simulator keys never reach the camera
        return;
    default:
        break;
    }
    KeyEvent keyEvent = GlfwSystem::glfw2vsdkKeyEvent(key, mods);
    if (action == GLFW_PRESS || action == GLFW_REPEAT) {
        cameraChanged |= cameraController->processKeyPressedEvent(keyEvent);
    }
    else if (action == GLFW_RELEASE) {
        cameraChanged |= cameraController->processKeyReleasedEvent(keyEvent);
    }
}

void
WindowInteraction::onMouseMotion(double x, double y)
{
    MouseEvent event = GlfwSystem::glfw2vsdkMotionEvent(
        static_cast<int>(x), static_cast<int>(y));
    event.setModifiers(mouseButtonMask);
    if (mouseButtonMask != 0) {
        cameraChanged |= cameraController->processMouseDraggedEvent(event);
    }
    else {
        cameraChanged |= cameraController->processMouseMovedEvent(event);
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
        cameraChanged |= cameraController->processMousePressedEvent(event);
    }
    else if (action == GLFW_RELEASE) {
        mouseButtonMask &= ~buttonMask;
        event.setModifiers(mouseButtonMask);
        cameraChanged |= cameraController->processMouseReleasedEvent(event);
    }
}

void
WindowInteraction::onMouseWheel(double delta)
{
    MouseEvent event = GlfwSystem::glfw2vsdkWheelEvent(
        0.0, static_cast<double>(static_cast<int>(delta)));
    event.setModifiers(mouseButtonMask);
    cameraChanged |= cameraController->processMouseWheelEvent(event);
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
