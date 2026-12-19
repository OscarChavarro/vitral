#ifndef __VITRAL_XLIB_DISPLAYS__
#define __VITRAL_XLIB_DISPLAYS__

struct _XDisplay;
struct _XRRModeInfo;
struct _XRRScreenResources;
class DisplayMode;
class VideoDisplay;
class VideoWindow;

/**
The displays of the X11 driver of SDL 2.0.20 (video/x11/SDL_x11modes.c): the
monitors of XRandR 1.3, the primary one first, with their modes, or one display
per screen of X when the server has no XRandR (SDL then tries Xinerama and
XVidMode, which this copy does not use).
*/
class XlibDisplays {
private:
    static int errorHandler(_XDisplay *display, void *event);
    static int refreshRate(const _XRRModeInfo &info);
    static bool randrMode(_XDisplay *display, _XRRScreenResources *resources, unsigned long crtc, unsigned long modeId,
                          DisplayMode &mode);
    static void readRandrDisplays(_XDisplay *display, VideoWindow &video);
    static void readScreens(_XDisplay *display, VideoWindow &video);

public:
    static int screenVisualClass(_XDisplay *display, int screen);
    static void readDisplays(_XDisplay *display, VideoWindow &video);
    static void readModes(_XDisplay *display, VideoDisplay &videoDisplay);
    static bool setMode(_XDisplay *display, VideoDisplay &videoDisplay, const DisplayMode &mode);
};

#endif
