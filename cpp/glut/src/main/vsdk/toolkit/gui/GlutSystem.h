#ifndef __GLUT_SYSTEM__
#define __GLUT_SYSTEM__

#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
class WindowSystemOptions;

class GlutSystem {
public:
    /**
    Initializes GLUT with the window system options of the program, in
    place of `glutInit`: GLUT reads `-display` and `-iconic`, and the
    size and place of the next window come from `-geometry` (or the default
    size of the options).
    @param programName name of the program, as `argv[0]`
    @param options the parsed options
    */
    static void initialize(const char *programName, const WindowSystemOptions &options);

    /**
    Creates the window, titled by `-title` (or the default title of the
    options), in place of `glutCreateWindow`
    @return the GLUT identifier of the window
    */
    static int createWindow(const WindowSystemOptions &options);

    static KeyEvent glut2vsdkKeyEvent(unsigned char glutKey, int modifiers);
    static KeyEvent glut2vsdkSpecialKeyEvent(int glutSpecialKey, int modifiers);
    static MouseEvent glut2vsdkMouseEvent(int button, int state, int x, int y);
    static MouseEvent glut2vsdkMotionEvent(int x, int y);
    static MouseEvent glut2vsdkWheelEvent(int wheel, int direction, int x, int y);

private:
    GlutSystem();
    ~GlutSystem();
};

#endif
