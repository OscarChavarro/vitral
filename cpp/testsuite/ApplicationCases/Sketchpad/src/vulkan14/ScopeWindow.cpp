#include <cstdio>

#include <GLFW/glfw3.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/sketchpad/shell/SketchpadShell.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"

#include "vulkan14/ScopeWindow.h"

typedef SketchpadAction A;

static const double PANEL_PERIOD = 0.15;
static const double WHEEL_ZOOM = 0.15;
static const double WHEEL_SIZE = 1.05;
// Of the perspective, for half of the scope
static const double ORBIT_ANGLE = 1.5;
static const double WHEEL_ANGLE = 3.14159265358979323846 / 36.0;
static const double KNOB_PER_PIXEL = 0.01;
static const double ARROW_STEP = 0.1;

ScopeWindow::ScopeWindow(SketchpadShell &inShell)
    : shell(inShell), output(display), windowRef(nullptr), presentedRef(nullptr), panelWait(0.0), panning(false),
      turningKnob(NO_KNOB), lastX(0.0), lastY(0.0)
{
    shell.getWorkspace().getUserSession().setShowingTracking(true);
}

void
ScopeWindow::attach(GLFWwindow *inWindowRef)
{
    windowRef = inWindowRef;
    glfwSetWindowUserPointer(windowRef, this);
    glfwSetCursorPosCallback(windowRef, &ScopeWindow::motionCallback);
    glfwSetMouseButtonCallback(windowRef, &ScopeWindow::buttonCallback);
    glfwSetScrollCallback(windowRef, &ScopeWindow::wheelCallback);
    glfwSetKeyCallback(windowRef, &ScopeWindow::keyCallback);
    glfwSetCharCallback(windowRef, &ScopeWindow::characterCallback);
    glfwSetFramebufferSizeCallback(windowRef, &ScopeWindow::sizeCallback);
    glfwSetCursorEnterCallback(windowRef, &ScopeWindow::enterCallback);
}

bool
ScopeWindow::toScope(double windowX, double windowY, double &outX, double &outY) const
{
    return display.getFace().windowToCalligraphic(windowX, windowY, outX, outY) && outX >= -1.0 && outX <= 1.0 &&
        outY >= -1.0 && outY <= 1.0;
}

/** In pixels of the image, that in some screens are not those of the window */
void
ScopeWindow::getCursor(double &outX, double &outY) const
{
    int windowWidth = 1;
    int windowHeight = 1;
    int width = 1;
    int height = 1;
    glfwGetWindowSize(windowRef, &windowWidth, &windowHeight);
    glfwGetFramebufferSize(windowRef, &width, &height);
    glfwGetCursorPos(windowRef, &outX, &outY);
    outX *= static_cast<double>(width) / (windowWidth < 1 ? 1 : windowWidth);
    outY *= static_cast<double>(height) / (windowHeight < 1 ? 1 : windowHeight);
}

bool
ScopeWindow::isShiftDown() const
{
    return glfwGetKey(windowRef, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
        glfwGetKey(windowRef, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS;
}

void
ScopeWindow::onMotion()
{
    double windowX;
    double windowY;
    double x;
    double y;
    getCursor(windowX, windowY);
    if ( turningKnob != NO_KNOB ) {
        shell.turnKnob(turningKnob, KNOB_PER_PIXEL * (windowX - lastX));
    }
    else if ( panning ) {
        double fromX;
        double fromY;
        toScope(lastX, lastY, fromX, fromY);
        toScope(windowX, windowY, x, y);
        if ( isShiftDown() ) {
            // So does the drawing in space
            shell.orbit(ORBIT_ANGLE * (fromX - x), ORBIT_ANGLE * (fromY - y));
        }
        else {
            // The page follows the pointer
            shell.turnKnob(A::KNOB_X, fromX - x);
            shell.turnKnob(A::KNOB_Y, fromY - y);
        }
    }
    else if ( toScope(windowX, windowY, x, y) ) {
        shell.movePointer(x, y);
    }
    else {
        shell.losePointer();
    }
    lastX = windowX;
    lastY = windowY;
}

void
ScopeWindow::onMouseButton(int button, bool pressed)
{
    double windowX;
    double windowY;
    double x;
    double y;
    getCursor(windowX, windowY);
    const bool inside = toScope(windowX, windowY, x, y);
    if ( !pressed ) {
        panning = false;
        turningKnob = NO_KNOB;
        if ( button == GLFW_MOUSE_BUTTON_LEFT ) {
            shell.releasePointer(x < -1.0 ? -1.0 : x > 1.0 ? 1.0 : x, y < -1.0 ? -1.0 : y > 1.0 ? 1.0 : y);
        }
        return;
    }
    lastX = windowX;
    lastY = windowY;
    if ( !inside ) {
        const int action = panel.find(windowX, windowY);
        if ( action >= A::KNOB_X ) {
            turningKnob = action;
        }
        else if ( button == GLFW_MOUSE_BUTTON_RIGHT && action == A::NEXT_TYPE ) {
            shell.choose(A::PREVIOUS_TYPE);
        }
        else if ( button == GLFW_MOUSE_BUTTON_RIGHT && action == A::NEXT_PICTURE ) {
            shell.choose(A::PREVIOUS_PICTURE);
        }
        else if ( action >= 0 ) {
            shell.choose(action);
        }
        panelWait = 0.0;
        return;
    }
    if ( button == GLFW_MOUSE_BUTTON_LEFT ) {
        shell.pressPointer(x, y);
    }
    else if ( button == GLFW_MOUSE_BUTTON_RIGHT ) {
        shell.pressSecondPointer(x, y);
    }
    else {
        panning = true;
    }
}

void
ScopeWindow::onWheel(double amount)
{
    double windowX;
    double windowY;
    double x;
    double y;
    getCursor(windowX, windowY);
    if ( !toScope(windowX, windowY, x, y) ) {
        const int action = panel.find(windowX, windowY);
        if ( action >= A::KNOB_X ) {
            shell.turnKnob(action, (action == A::KNOB_TURN ? WHEEL_ANGLE : ARROW_STEP) * amount);
        }
        return;
    }
    const bool control = glfwGetKey(windowRef, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS ||
        glfwGetKey(windowRef, GLFW_KEY_RIGHT_CONTROL) == GLFW_PRESS;
    if ( shell.getWorkspace().getPlayer().isActive() ) {
        return;
    }
    if ( control ) {
        shell.getWorkspace().getUserSession().turnKnob(amount > 0.0 ? WHEEL_SIZE : 1.0 / WHEEL_SIZE, 0.0);
    }
    else if ( isShiftDown() ) {
        shell.turnKnob(A::KNOB_TURN, WHEEL_ANGLE * amount);
    }
    else {
        shell.turnKnob(A::KNOB_SCALE, -WHEEL_ZOOM * amount);
    }
}

void
ScopeWindow::onKey(int key)
{
    CrtSettings &settings = display.getSettings();
    switch ( key ) {
      case GLFW_KEY_ESCAPE:
        shell.pressKey(27);
        break;
      case GLFW_KEY_ENTER:
      case GLFW_KEY_KP_ENTER:
        shell.pressKey(13);
        break;
      case GLFW_KEY_BACKSPACE:
        shell.pressKey(8);
        break;
      case GLFW_KEY_LEFT:
        shell.turnKnob(A::KNOB_X, -ARROW_STEP);
        break;
      case GLFW_KEY_RIGHT:
        shell.turnKnob(A::KNOB_X, ARROW_STEP);
        break;
      case GLFW_KEY_DOWN:
        shell.turnKnob(A::KNOB_Y, -ARROW_STEP);
        break;
      case GLFW_KEY_UP:
        shell.turnKnob(A::KNOB_Y, ARROW_STEP);
        break;
      case GLFW_KEY_F2:
        display.nextPhosphor();
        break;
      case GLFW_KEY_F3:
        settings.setBeamOrder(static_cast<BeamOrder::Value>((settings.getBeamOrder() + 1) % (BeamOrder::TWINKLE + 1)));
        presentedRef = nullptr;
        break;
      case GLFW_KEY_F4:
        display.setDisplayModel(settings.getDisplayModel() == DisplayModel::STORAGE ? DisplayModel::REFRESH :
            DisplayModel::STORAGE);
        break;
      case GLFW_KEY_F5:
        settings.setPlain(!settings.isPlain());
        break;
      case GLFW_KEY_F6:
        settings.setSpotRateLimited(!settings.isSpotRateLimited());
        presentedRef = nullptr;
        break;
      default:
        break;
    }
}

void
ScopeWindow::describeDisplay()
{
    static const char *const ORDERS[] = {"GREEDY", "GIVEN", "INTERLACED", "TWINKLE"};
    char text[128];
    const CrtSettings &settings = display.getSettings();
    if ( settings.getDisplayModel() == DisplayModel::STORAGE ) {
        snprintf(text, sizeof(text), "STORAGE TUBE");
    }
    else {
        // Rounded, so that the panel is not drawn again for nothing
        snprintf(text, sizeof(text), "%s %s %ld SPOTS %.0f HZ", display.getPhosphor().getName().c_str(),
            ORDERS[settings.getBeamOrder()], display.getSpotCount(), display.getRefreshEstimate());
    }
    shell.setDeviceStatus(text);
}

void
ScopeWindow::updatePanel(double seconds)
{
    panelWait -= seconds;
    if ( panelWait > 0.0 ) {
        return;
    }
    describeDisplay();
    java::String text;
    const java::ArrayList<java::String> lines = shell.getStatus();
    for ( long i = 0; i < lines.size(); i++ ) {
        text = text + lines.get(i) + "\n";
    }
    for ( int i = 0; i < A::KNOB_X; i++ ) {
        text = text + shell.getValue(i) + (shell.isLit(i) ? "!" : ".");
    }
    if ( text.equals(panelText) ) {
        return;
    }
    panelText = text;
    panelWait = PANEL_PERIOD;
    const VkExtent2D extent = renderer.getExtent();
    RGBImageUncompressed image;
    if ( image.init(static_cast<int>(extent.width), static_cast<int>(extent.height)) ) {
        panel.draw(image, shell);
        renderer.setSurround(&image);
    }
}

void
ScopeWindow::drawFrame(double seconds)
{
    bool again = false;
    if ( renderer.takeResizedFlag() ) {
        const VkExtent2D extent = renderer.getExtent();
        display.setWindowSize(static_cast<int>(extent.width), static_cast<int>(extent.height));
        panel.setWindowSize(static_cast<int>(extent.width), static_cast<int>(extent.height));
        panelText = "";
        panelWait = 0.0;
        again = true;
    }
    SketchpadSession &session = shell.getWorkspace().getVisibleSession();
    if ( shell.takeRedraw() ) {
        display.eraseAll();
        again = true;
    }
    if ( &session != presentedRef || display.needsPicture() ) {
        again = true;
    }
    presentedRef = &session;
    session.setShowingTracking(true);
    session.present(output, again);
    updatePanel(seconds);
    display.advance(seconds, frame);
    renderer.drawFrame(frame);
}

ScopeWindow *
ScopeWindow::fromWindow(GLFWwindow *windowRef)
{
    return static_cast<ScopeWindow *>(glfwGetWindowUserPointer(windowRef));
}

void
ScopeWindow::motionCallback(GLFWwindow *windowRef, double /*x*/, double /*y*/)
{
    fromWindow(windowRef)->onMotion();
}

void
ScopeWindow::buttonCallback(GLFWwindow *windowRef, int button, int action, int /*mods*/)
{
    fromWindow(windowRef)->onMouseButton(button, action == GLFW_PRESS);
}

void
ScopeWindow::wheelCallback(GLFWwindow *windowRef, double /*x*/, double y)
{
    fromWindow(windowRef)->onWheel(y);
}

void
ScopeWindow::keyCallback(GLFWwindow *windowRef, int key, int /*scancode*/, int action, int /*mods*/)
{
    if ( action != GLFW_RELEASE ) {
        fromWindow(windowRef)->onKey(key);
    }
}

void
ScopeWindow::characterCallback(GLFWwindow *windowRef, unsigned int code)
{
    if ( code >= ' ' && code <= '~' ) {
        fromWindow(windowRef)->shell.pressKey(static_cast<char>(code));
        fromWindow(windowRef)->panelWait = 0.0;
    }
}

void
ScopeWindow::sizeCallback(GLFWwindow *windowRef, int width, int height)
{
    fromWindow(windowRef)->renderer.resize(static_cast<uint32_t>(width), static_cast<uint32_t>(height));
}

void
ScopeWindow::enterCallback(GLFWwindow *windowRef, int entered)
{
    if ( entered == GLFW_FALSE ) {
        fromWindow(windowRef)->shell.losePointer();
    }
}
