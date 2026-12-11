#ifndef __OPENCV_SYSTEM__
#define __OPENCV_SYSTEM__

class WindowSystemOptions;

/**
Adapter of the window system options (`WindowSystemOptions`, see
doc/commandLineOptions.md) to the windows of OpenCV's highgui module, as
`GlfwSystem` and `Gtk4System` are for theirs. A highgui window is known by
its name, which is also its title: the window takes the title of the
options as its name.

highgui cannot choose the X display, start a window minimized, nor tell the
size of the screen: `-display`, `-iconic` and the negative offsets of
`-geometry` (which count from the right or bottom edge of the screen) are
reported as not supported and ignored.
*/
class OpenCVSystem {
  private:
    OpenCVSystem();

  public:
    /**
    Creates the window `options.getTitle()`: of the size of `-geometry` when
    it gives one (the images are scaled to it), or of the size of the images
    shown otherwise, and placed where `-geometry` says.
    */
    static void createWindow(const WindowSystemOptions &options);
};

#endif
