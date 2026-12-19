#include <cmath>
#include <cstdlib>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/Xrandr.h>

#include "vsdk/toolkit/gui/window/DisplayMode.h"
#include "vsdk/toolkit/gui/window/VideoDisplay.h"
#include "vsdk/toolkit/gui/window/VideoWindow.h"
#include "vsdk/toolkit/gui/window/xlib/XlibDisplays.h"

/**
Reads the displays (X11_InitModes): the ones of XRandR when the server has the version 1.3, else the screens.
*/
void
XlibDisplays::readDisplays(_XDisplay *display, VideoWindow &video) {
    int major = 1;
    int minor = 3;
    int eventBase, errorBase;

    if (XRRQueryExtension(display, &eventBase, &errorBase) && XRRQueryVersion(display, &major, &minor) &&
        (major >= 2 || (major == 1 && minor >= 3))) {
        readRandrDisplays(display, video);
        if (video.getDisplayCount() > 0) {
            return;
        }
    }
    readScreens(display, video);
}

/**
The class of the visual of the windows of the screen (get_visualinfo): DirectColor
in the default depth, unless SDL_VIDEO_X11_NODIRECTCOLOR is set, else TrueColor;
-1 for the screens with a palette, which SDL does not support.
*/
int
XlibDisplays::screenVisualClass(_XDisplay *display, int screen) {
    const int depth = DefaultDepth(display, screen);
    XVisualInfo info;

    if (getenv("SDL_VIDEO_X11_NODIRECTCOLOR") == nullptr &&
        XMatchVisualInfo(display, screen, depth, DirectColor, &info)) {
        return DirectColor;
    }
    if (XMatchVisualInfo(display, screen, depth, TrueColor, &info)) {
        return TrueColor;
    }
    return -1;
}

/**
The refresh rate of the mode of XRandR, rounded (CalculateXRandRRefreshRate).
*/
int
XlibDisplays::refreshRate(const _XRRModeInfo &info) {
    if (info.hTotal == 0 || info.vTotal == 0) {
        return 0;
    }
    return static_cast<int>(std::round(static_cast<double>(info.dotClock) /
                                       (static_cast<double>(info.hTotal) * static_cast<double>(info.vTotal))));
}

/**
The mode of XRandR with the size seen through the rotation of the crtc (SetXRandRModeInfo); false when it is not
there.
*/
bool
XlibDisplays::randrMode(_XDisplay *display, _XRRScreenResources *resources, unsigned long crtc, unsigned long modeId,
                        DisplayMode &mode) {
    for (int i = 0; i < resources->nmode; ++i) {
        const XRRModeInfo &info = resources->modes[i];
        if (info.id == modeId) {
            Rotation rotation = 0;
            XRRCrtcInfo *crtcInfo = XRRGetCrtcInfo(display, resources, crtc);
            if (crtcInfo != nullptr) {
                rotation = crtcInfo->rotation;
                XRRFreeCrtcInfo(crtcInfo);
            }
            if ((rotation & (RR_Rotate_90 | RR_Rotate_270)) != 0) {
                mode =
                    DisplayMode(static_cast<int>(info.height), static_cast<int>(info.width), refreshRate(info), modeId);
            } else {
                mode =
                    DisplayMode(static_cast<int>(info.width), static_cast<int>(info.height), refreshRate(info), modeId);
            }
            return true;
        }
    }
    return false;
}

/**
The connected outputs with a crtc of each screen, the primary output of the
default screen first (X11_InitModes_XRandR).
*/
void
XlibDisplays::readRandrDisplays(_XDisplay *display, VideoWindow &video) {
    const int screenCount = ScreenCount(display);
    const int defaultScreen = DefaultScreen(display);
    const RROutput primary = XRRGetOutputPrimary(display, RootWindow(display, defaultScreen));

    for (int lookingForPrimary = 1; lookingForPrimary >= 0; lookingForPrimary--) {
        for (int screen = 0; screen < screenCount; screen++) {
            if ((lookingForPrimary != 0 && screen != defaultScreen) || screenVisualClass(display, screen) < 0) {
                continue;
            }

            XRRScreenResources *resources = XRRGetScreenResourcesCurrent(display, RootWindow(display, screen));
            if (resources == nullptr || resources->noutput == 0) {
                if (resources != nullptr) {
                    XRRFreeScreenResources(resources);
                }
                resources = XRRGetScreenResources(display, RootWindow(display, screen));
                if (resources == nullptr) {
                    continue;
                }
            }

            for (int output = 0; output < resources->noutput; output++) {
                if ((lookingForPrimary != 0 && resources->outputs[output] != primary) ||
                    (lookingForPrimary == 0 && screen == defaultScreen && resources->outputs[output] == primary)) {
                    continue;
                }

                XRROutputInfo *outputInfo = XRRGetOutputInfo(display, resources, resources->outputs[output]);
                if (outputInfo == nullptr || outputInfo->crtc == 0 || outputInfo->connection == RR_Disconnected) {
                    if (outputInfo != nullptr) {
                        XRRFreeOutputInfo(outputInfo);
                    }
                    continue;
                }
                const RRCrtc outputCrtc = outputInfo->crtc;
                XRRFreeOutputInfo(outputInfo);

                XRRCrtcInfo *crtc = XRRGetCrtcInfo(display, resources, outputCrtc);
                if (crtc == nullptr) {
                    continue;
                }
                const RRMode modeId = crtc->mode;
                DisplayMode mode(static_cast<int>(crtc->width), static_cast<int>(crtc->height), 0, modeId);
                const int displayX = crtc->x;
                const int displayY = crtc->y;
                XRRFreeCrtcInfo(crtc);

                randrMode(display, resources, outputCrtc, modeId, mode);
                video.addDisplay(VideoDisplay(displayX, displayY, mode, screen, resources->outputs[output]));
            }
            XRRFreeScreenResources(resources);
        }
    }
}

/**
One display per screen of X, of its size (X11_InitModes without XRandR, Xinerama nor XVidMode).
*/
void
XlibDisplays::readScreens(_XDisplay *display, VideoWindow &video) {
    const int screenCount = ScreenCount(display);

    for (int number = 0; number < screenCount; ++number) {
        int screen = number;
        if (number == 0) {
            screen = DefaultScreen(display);
        } else if (number == DefaultScreen(display)) {
            screen = 0;
        }

        if (screenVisualClass(display, screen) < 0) {
            continue;
        }
        const DisplayMode mode(DisplayWidth(display, screen), DisplayHeight(display, screen), 0, 0);
        video.addDisplay(VideoDisplay(0, 0, mode, screen, None));
    }
}

/**
The modes of the output of XRandR, or the desktop one (X11_GetDisplayModes).
*/
void
XlibDisplays::readModes(_XDisplay *display, VideoDisplay &videoDisplay) {
    if (videoDisplay.getOutput() == None) {
        videoDisplay.addMode(videoDisplay.getDesktopMode());
        return;
    }

    XRRScreenResources *resources = XRRGetScreenResources(display, RootWindow(display, videoDisplay.getScreen()));
    if (resources == nullptr) {
        return;
    }
    XRROutputInfo *outputInfo = XRRGetOutputInfo(display, resources, videoDisplay.getOutput());
    if (outputInfo != nullptr && outputInfo->connection != RR_Disconnected) {
        for (int i = 0; i < outputInfo->nmode; ++i) {
            DisplayMode mode;
            if (randrMode(display, resources, outputInfo->crtc, outputInfo->modes[i], mode)) {
                videoDisplay.addMode(mode);
            }
        }
    }
    if (outputInfo != nullptr) {
        XRRFreeOutputInfo(outputInfo);
    }
    XRRFreeScreenResources(resources);
}

/**
Ignores the errors of XRRSetScreenSize, as SDL does with BadMatch (issue 4561 of SDL).
*/
int
XlibDisplays::errorHandler(_XDisplay *display, void *event) {
    return 0;
}

/**
Sets the mode of the crtc of the output (X11_SetDisplayMode): with the server
grabbed, disables the crtc, resizes the screen and enables the crtc with the
mode.  Without XRandR there is nothing to do.
*/
bool
XlibDisplays::setMode(_XDisplay *display, VideoDisplay &videoDisplay, const DisplayMode &mode) {
    if (videoDisplay.getOutput() == None) {
        return true;
    }

    XRRScreenResources *resources = XRRGetScreenResources(display, RootWindow(display, videoDisplay.getScreen()));
    if (resources == nullptr) {
        return false;
    }
    XRROutputInfo *outputInfo = XRRGetOutputInfo(display, resources, videoDisplay.getOutput());
    if (outputInfo == nullptr || outputInfo->connection == RR_Disconnected) {
        if (outputInfo != nullptr) {
            XRRFreeOutputInfo(outputInfo);
        }
        XRRFreeScreenResources(resources);
        return false;
    }
    XRRCrtcInfo *crtc = XRRGetCrtcInfo(display, resources, outputInfo->crtc);
    if (crtc == nullptr) {
        XRRFreeOutputInfo(outputInfo);
        XRRFreeScreenResources(resources);
        return false;
    }

    Status status = Success;
    if (crtc->mode != mode.getDriverMode()) {
        const int screen = videoDisplay.getScreen();
        XGrabServer(display);
        status =
            XRRSetCrtcConfig(display, resources, outputInfo->crtc, CurrentTime, 0, 0, None, crtc->rotation, nullptr, 0);
        if (status == Success) {
            const int mmWidth = mode.getWidth() * DisplayWidthMM(display, screen) / DisplayWidth(display, screen);
            const int mmHeight = mode.getHeight() * DisplayHeightMM(display, screen) / DisplayHeight(display, screen);

            XSync(display, False);
            XErrorHandler previous = XSetErrorHandler(reinterpret_cast<XErrorHandler>(errorHandler));
            XRRSetScreenSize(display, RootWindow(display, screen), mode.getWidth(), mode.getHeight(), mmWidth,
                             mmHeight);
            XSync(display, False);
            XSetErrorHandler(previous);

            RROutput output = videoDisplay.getOutput();
            status = XRRSetCrtcConfig(display, resources, outputInfo->crtc, CurrentTime, crtc->x, crtc->y,
                                      mode.getDriverMode(), crtc->rotation, &output, 1);
        }
        XUngrabServer(display);
    }
    XRRFreeCrtcInfo(crtc);
    XRRFreeOutputInfo(outputInfo);
    XRRFreeScreenResources(resources);
    return status == Success;
}
