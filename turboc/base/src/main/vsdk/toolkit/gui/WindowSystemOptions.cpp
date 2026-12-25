#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/WindowSystemOptions.h"

WindowSystemOptions::WindowSystemOptions(int defaultWidth, int defaultHeight, const char *defaultTitleRef, BOOLEAN withFont):
    CommandLineOptionGroup("window", "Window system options"),
    display("display", "NAME", "X display to connect to.", NULL),
    geometry("geometry", "Size and place of the window, in X11 syntax: WIDTHxHEIGHT+X+Y, any part may be "
        "missing, and a negative offset counts from the right or bottom edge of the screen.",
        makeDefaultGeometry(defaultWidth, defaultHeight)),
    title("title", "TEXT", "Title of the window.", defaultTitleRef),
    iconic("iconic", "Start with the window minimized.", FALSE, FALSE),
    font("fn", "FONT", "Font of the window system for the texts of the window.", NULL),
    withFont(withFont),
    defaultWidth(defaultWidth),
    defaultHeight(defaultHeight)
{
    display.setToolkitNative(FALSE);
    geometry.setToolkitNative(FALSE);
    title.setToolkitNative(FALSE);
    iconic.setToolkitNative(FALSE);
    font.setToolkitNative(FALSE);
    addOption(display);
    addOption(geometry);
    addOption(title);
    addOption(iconic);
    if ( withFont ) {
        addOption(font);
    }
}

WindowGeometry
WindowSystemOptions::makeDefaultGeometry(int width, int height) {
    if ( width <= 0 || height <= 0 ) {
        return WindowGeometry();
    }
    return WindowGeometry(width, height);
}

void
WindowSystemOptions::setPassedToToolkit(BOOLEAN passToToolkit) {
    display.setPassedToToolkit(passToToolkit);
    geometry.setPassedToToolkit(passToToolkit);
    title.setPassedToToolkit(passToToolkit);
    iconic.setPassedToToolkit(passToToolkit);
    font.setPassedToToolkit(passToToolkit);
}

BOOLEAN
WindowSystemOptions::isDisplayGiven() const {
    return display.isGiven();
}

const String &
WindowSystemOptions::getDisplayName() const {
    return display.getValue();
}

const WindowGeometry &
WindowSystemOptions::getGeometry() const {
    return geometry.getValue();
}

BOOLEAN
WindowSystemOptions::isGeometryGiven() const {
    return geometry.isGiven();
}

int
WindowSystemOptions::getWindowWidth() const {
    return geometry.getValue().resolveWidth(defaultWidth);
}

int
WindowSystemOptions::getWindowHeight() const {
    return geometry.getValue().resolveHeight(defaultHeight);
}

const String &
WindowSystemOptions::getTitle() const {
    return title.getValue();
}

BOOLEAN
WindowSystemOptions::isTitleGiven() const {
    return title.isGiven();
}

BOOLEAN
WindowSystemOptions::isIconic() const {
    return iconic.getValue();
}

BOOLEAN
WindowSystemOptions::hasFontOption() const {
    return withFont;
}

BOOLEAN
WindowSystemOptions::isFontGiven() const {
    return withFont && font.isGiven();
}

const String &
WindowSystemOptions::getFontName() const {
    return font.getValue();
}
