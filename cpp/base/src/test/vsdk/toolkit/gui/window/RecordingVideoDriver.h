#ifndef __RECORDING_VIDEO_DRIVER__
#define __RECORDING_VIDEO_DRIVER__

#include <deque>
#include <functional>
#include <string>
#include <vector>

#include "vsdk/toolkit/gui/window/VideoDisplay.h"
#include "vsdk/toolkit/gui/window/VideoDriver.h"
#include "vsdk/toolkit/gui/window/VideoWindow.h"

/**
What a RecordingVideoDriver can do, set by the test, and what the window asked it, which the test reads. It is out
of the driver since the window owns and deletes it
*/
struct VideoDriverRecord
{
    std::vector<VideoDisplay> displays;
    std::vector<DisplayMode> modes;
    bool works = true;
    bool createsWindows = true;
    bool canSetDisplayMode = true;
    bool setsDisplayMode = true;
    bool canMinimize = true;
    bool canWait = false;
    bool canWarp = true;
    bool hasRelativeMouse = true;

    // What each reading of the events of the system brings, and each wait for them
    std::deque<std::function<void(VideoWindow &)>> pumps;
    std::deque<std::function<int(VideoWindow &)>> waits;

    std::vector<std::string> calls;
    bool deleted = false;

    /**
    The calls since the last time
    */
    std::vector<std::string> take()
    {
        std::vector<std::string> taken;
        taken.swap(calls);
        return taken;
    }
};

/**
A video driver in memory, without a window system, that writes down what the window asks. The minimized window tells
it with its event, as the window managers do
*/
class RecordingVideoDriver : public VideoDriver
{
  private:
    VideoDriverRecord &record;

    void call(const std::string &text)
    {
        record.calls.push_back(text);
    }
    static std::string pair(int a, const char *separator, int b)
    {
        return std::to_string(a) + separator + std::to_string(b);
    }

  public:
    explicit RecordingVideoDriver(VideoDriverRecord &inRecord) : record(inRecord)
    {
    }
    ~RecordingVideoDriver() override
    {
        record.deleted = true;
    }

    bool init(VideoWindow &video) override
    {
        for (const VideoDisplay &display : record.displays)
        {
            video.addDisplay(display);
        }
        return record.works;
    }
    void readDisplayModes(VideoDisplay &display) override
    {
        call("read modes");
        for (const DisplayMode &mode : record.modes)
        {
            display.addMode(mode);
        }
    }
    bool canSetDisplayMode() const override
    {
        return record.canSetDisplayMode;
    }
    bool setDisplayMode(VideoDisplay &, const DisplayMode &mode) override
    {
        call("mode " + pair(mode.getWidth(), "x", mode.getHeight()));
        return record.setsDisplayMode;
    }
    bool createWindow(VideoWindow &) override
    {
        call("create");
        return record.createsWindows;
    }
    void destroyWindow(VideoWindow &) override
    {
        call("destroy");
    }
    void setWindowTitle(VideoWindow &, const char *title) override
    {
        call(std::string("title ") + title);
    }
    void setWindowIcon(VideoWindow &, const unsigned int *, int width, int height) override
    {
        call("icon " + pair(width, "x", height));
    }
    void setWindowMinimumSize(VideoWindow &video) override
    {
        call("minimum " + pair(video.getMinWidth(), "x", video.getMinHeight()));
    }
    void setWindowSize(VideoWindow &video) override
    {
        call("size " + pair(video.getWindowedWidth(), "x", video.getWindowedHeight()));
    }
    void showWindow(VideoWindow &) override
    {
        call("show");
    }
    void hideWindow(VideoWindow &) override
    {
        call("hide");
    }
    bool canMinimize() const override
    {
        return record.canMinimize;
    }
    void minimizeWindow(VideoWindow &video) override
    {
        call("minimize");
        video.sendWindowEvent(WindowEvent::WINDOW_MINIMIZED, 0, 0);
    }
    void setWindowFullscreen(VideoWindow &, const VideoDisplay &, bool fullscreen) override
    {
        call(fullscreen ? "fullscreen on" : "fullscreen off");
    }
    void setWindowGrab(VideoWindow &, bool mouseGrabbed) override
    {
        call(mouseGrabbed ? "grab on" : "grab off");
    }
    void pumpEvents(VideoWindow &video) override
    {
        if (!record.pumps.empty())
        {
            const std::function<void(VideoWindow &)> pump = record.pumps.front();
            record.pumps.pop_front();
            pump(video);
        }
    }
    bool canWait() const override
    {
        return record.canWait;
    }
    int waitEventTimeout(VideoWindow &video, int timeout) override
    {
        call("wait " + std::to_string(timeout));
        if (record.waits.empty())
        {
            return 0;
        }
        const std::function<int(VideoWindow &)> wait = record.waits.front();
        record.waits.pop_front();
        return wait(video);
    }
    void showCursor(VideoWindow &, bool visible) override
    {
        call(visible ? "cursor on" : "cursor off");
    }
    bool canWarp() const override
    {
        return record.canWarp;
    }
    void warpMouse(VideoWindow &, int x, int y) override
    {
        call("warp " + pair(x, ",", y));
    }
    bool setRelativeMouseMode(bool enabled) override
    {
        call(enabled ? "relative on" : "relative off");
        return record.hasRelativeMouse;
    }
    WindowSurface *createSurface(VideoWindow &) override
    {
        call("surface");
        return nullptr;
    }
};

#endif
