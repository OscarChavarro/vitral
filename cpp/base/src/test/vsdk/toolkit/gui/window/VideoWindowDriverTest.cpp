#include <memory>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/window/DummyVideoDriver.h"
#include "vsdk/toolkit/gui/window/RecordingVideoDriver.h"
#include "vsdk/toolkit/gui/window/WindowEventSource.h"

/**
What VideoWindow and WindowMouse ask to their driver, and the events that they give, as SDL 2.0.20 does
*/
namespace
{
typedef std::vector<std::string> Calls;

/**
A source of events that gives one in each of its readings from the given one
*/
class CountingSource : public WindowEventSource
{
  public:
    VideoWindow *video = nullptr;
    int pumps = 0;
    int first = 1;
    bool polling = false;
    bool periodic = false;

    void setVideo(VideoWindow *inVideo) override
    {
        video = inVideo;
    }
    void pump(VideoWindow &window) override
    {
        pumps++;
        if (pumps >= first)
        {
            window.pushEvent(WindowEvent::joystick(WindowEvent::JOY_BUTTON_DOWN, 0, pumps, 1));
        }
    }
    bool needsPolling() const override
    {
        return polling;
    }
    bool needsPeriodicPoll() const override
    {
        return periodic;
    }
};

/**
Two displays side by side, of 1024x768 and 800x600, with modes of 1024x768, 800x600 and 640x480
*/
class VideoWindowDriverTest : public ::testing::Test
{
  protected:
    VideoDriverRecord record;
    std::unique_ptr<VideoWindow> video;

    void SetUp() override
    {
        record.displays.push_back(VideoDisplay(0, 0, DisplayMode(1024, 768, 60, 0), 0, 0));
        record.displays.push_back(VideoDisplay(1024, 0, DisplayMode(800, 600, 60, 0), 0, 0));
        record.modes.push_back(DisplayMode(1024, 768, 60, 1));
        record.modes.push_back(DisplayMode(800, 600, 60, 2));
        record.modes.push_back(DisplayMode(640, 480, 60, 3));
    }

    // A window at (100, 50) without the calls and the events of its creation
    void open(int width, int height, int flags = 0)
    {
        video.reset(new VideoWindow(new RecordingVideoDriver(record)));
        ASSERT_TRUE(video->createWindow("window", 100, 50, width, height, flags));
        record.take();
        events();
    }

    // Every pending event: the poll that finds none ends a cycle, and what came after the last one is in the next
    std::vector<WindowEvent> events()
    {
        std::vector<WindowEvent> found;
        for (int cycle = 0; cycle < 2; cycle++)
        {
            WindowEvent event;
            while (video->pollEvent(&event))
            {
                found.push_back(event);
            }
        }
        return found;
    }

    // The kinds of the pending events of the window, and the types of the other ones
    std::vector<int> kinds()
    {
        std::vector<int> found;
        for (const WindowEvent &event : events())
        {
            found.push_back(event.getType() == WindowEvent::WINDOW ? event.getWindowEvent() : event.getType());
        }
        return found;
    }

    bool has(int flags) const
    {
        return (video->getWindowFlags() & flags) == flags;
    }

    void expectSize(int width, int height) const
    {
        int foundWidth, foundHeight;
        video->getWindowSize(foundWidth, foundHeight);
        EXPECT_EQ(width, foundWidth);
        EXPECT_EQ(height, foundHeight);
    }

    void expectMode(int display, int width, int height) const
    {
        int foundWidth, foundHeight;
        ASSERT_TRUE(video->getCurrentDisplayMode(display, foundWidth, foundHeight));
        EXPECT_EQ(width, foundWidth);
        EXPECT_EQ(height, foundHeight);
    }
};
}

//= The window ===========================================================

TEST_F(VideoWindowDriverTest, given_aDriverThatDoesNotWork_when_creating_then_itIsDeletedAndTheWindowIsNotReady)
{
    // Action
    record.works = false;
    const VideoWindow broken(new RecordingVideoDriver(record));
    const bool brokenDeleted = record.deleted;
    record.works = true;
    record.deleted = false;
    record.displays.clear();
    const VideoWindow withoutDisplays(new RecordingVideoDriver(record));

    // Assert
    EXPECT_FALSE(broken.isReady());
    EXPECT_TRUE(brokenDeleted);
    EXPECT_FALSE(withoutDisplays.isReady());
    EXPECT_TRUE(record.deleted);
    EXPECT_EQ('a', static_cast<char>(withoutDisplays.getKeyCharacter(KeyEvent::KEY_a)));
}

TEST_F(VideoWindowDriverTest, given_aPositionToChoose_when_creating_then_isTheCenterOfTheDisplayAsked)
{
    // Arrange: the display goes in the low bits, and the first one replaces the one that does not exist
    const int centered = VideoWindow::POSITION_CENTERED;
    const int cases[][5] = {{centered | 1, centered | 1, 1024 + 240, 200, 1},
                            {VideoWindow::POSITION_UNDEFINED, VideoWindow::POSITION_UNDEFINED, 352, 284, 0},
                            {centered | 7, 5, 352, 5, 0},
                            {10, centered | 1, 10, 200, 0}};
    for (const auto &c : cases)
    {
        // Action
        VideoWindow window(new RecordingVideoDriver(record));
        ASSERT_TRUE(window.createWindow("window", c[0], c[1], 320, 200, 0));

        // Assert
        EXPECT_EQ(c[2], window.getX());
        EXPECT_EQ(c[3], window.getY());
        EXPECT_EQ(c[4], window.getWindowDisplayIndex());
    }
}

TEST_F(VideoWindowDriverTest, given_sizesOutOfRange_when_creating_then_theSmallOnesGrowAndTheLargeOnesFail)
{
    // Arrange
    video.reset(new VideoWindow(new RecordingVideoDriver(record)));

    // Action / Assert
    EXPECT_FALSE(video->createWindow("window", 0, 0, 16385, 10, 0));
    EXPECT_FALSE(video->isCreated());
    EXPECT_TRUE(video->createWindow("window", 0, 0, 0, -5, 0));
    expectSize(1, 1);
    // There is one window at most
    EXPECT_FALSE(video->createWindow("window", 0, 0, 10, 10, 0));
    expectSize(1, 1);
}

TEST_F(VideoWindowDriverTest, given_aDriverWithoutWindows_when_creatingOne_then_nothingIsLeft)
{
    // Arrange
    record.createsWindows = false;
    video.reset(new VideoWindow(new RecordingVideoDriver(record)));

    // Action / Assert
    EXPECT_FALSE(video->createWindow("window", 0, 0, 10, 10, 0));
    EXPECT_FALSE(video->isCreated());
    EXPECT_EQ((Calls{"create", "destroy"}), record.take());
    EXPECT_TRUE(events().empty());
}

TEST_F(VideoWindowDriverTest, given_aWindow_when_changingIt_then_theDriverIsAsked)
{
    // Arrange
    open(320, 200, VideoWindow::WINDOW_RESIZABLE);
    const unsigned int icon[4] = {0, 0, 0, 0};

    // Action / Assert
    video->setWindowTitle("other");
    video->setWindowTitle(nullptr);
    video->setWindowIcon(icon, 2, 2);
    video->setWindowIcon(nullptr, 2, 2);
    EXPECT_EQ((Calls{"title other", "title ", "icon 2x2"}), record.take());
    EXPECT_EQ(nullptr, video->createSurface());
    EXPECT_EQ((Calls{"surface"}), record.take());

    // The size does not go under the least one
    video->setWindowMinimumSize(300, 250);
    EXPECT_EQ((Calls{"minimum 300x250", "size 320x250"}), record.take());
    video->setWindowSize(10, 10);
    expectSize(300, 250);
    video->setWindowSize(0, 500);
    video->setWindowMinimumSize(0, 0);
    expectSize(300, 250);
    EXPECT_EQ(300, video->getMinWidth());
    EXPECT_EQ(250, video->getMinHeight());
}

TEST_F(VideoWindowDriverTest, given_noWindow_when_changingIt_then_nothingHappens)
{
    // Arrange
    open(320, 200);
    const unsigned int icon[1] = {0};

    // Action
    video->destroyWindow();
    const Calls destroying = record.take();
    events();
    video->destroyWindow();
    video->setWindowTitle("other");
    video->setWindowIcon(icon, 1, 1);
    video->setWindowSize(10, 10);
    video->setWindowMinimumSize(10, 10);
    video->warpMouseInWindow(5, 5);
    video->sendWindowEvent(WindowEvent::WINDOW_EXPOSED, 0, 0);

    // Assert
    EXPECT_EQ((Calls{"hide", "destroy"}), destroying);
    EXPECT_FALSE(video->isCreated());
    EXPECT_FALSE(video->setWindowFullscreen(VideoWindow::WINDOW_FULLSCREEN));
    EXPECT_EQ(nullptr, video->createSurface());
    EXPECT_TRUE(record.take().empty());
    EXPECT_TRUE(events().empty());
}

//= Full screen ==========================================================

TEST_F(VideoWindowDriverTest, given_aModeOfItsSize_when_goingFullScreen_then_theDisplayTakesItAndGivesItBack)
{
    // Arrange
    open(640, 480);

    // Action / Assert
    EXPECT_TRUE(video->setWindowFullscreen(VideoWindow::WINDOW_FULLSCREEN));
    EXPECT_EQ((Calls{"read modes", "mode 640x480", "fullscreen on"}), record.take());
    EXPECT_TRUE(has(VideoWindow::WINDOW_FULLSCREEN));
    expectMode(0, 640, 480);
    EXPECT_TRUE(video->setWindowFullscreen(VideoWindow::WINDOW_FULLSCREEN));
    EXPECT_TRUE(record.take().empty());
    EXPECT_EQ(0, video->getWindowDisplayIndex());
    EXPECT_TRUE(video->setWindowFullscreen(0));
    EXPECT_EQ((Calls{"mode 1024x768", "fullscreen off"}), record.take());
    EXPECT_FALSE(has(VideoWindow::WINDOW_FULLSCREEN));
    expectMode(0, 1024, 768);
}

TEST_F(VideoWindowDriverTest, given_noModeOfItsSize_when_goingFullScreen_then_theWindowGrowsToTheClosestOne)
{
    // Arrange
    open(700, 500);

    // Action
    EXPECT_TRUE(video->setWindowFullscreen(VideoWindow::WINDOW_FULLSCREEN));

    // Assert: the size without full screen is kept
    EXPECT_EQ((Calls{"read modes", "mode 800x600", "fullscreen on"}), record.take());
    expectSize(800, 600);
    EXPECT_EQ(700, video->getWindowedWidth());
    EXPECT_EQ(500, video->getWindowedHeight());
    EXPECT_EQ((std::vector<int>{WindowEvent::WINDOW_SIZE_CHANGED, WindowEvent::WINDOW_RESIZED}), kinds());

    // Another size is another mode
    video->setWindowSize(640, 480);
    EXPECT_EQ((Calls{"mode 640x480", "fullscreen on"}), record.take());
    expectSize(640, 480);
    video->setWindowMinimumSize(700, 500);
    EXPECT_TRUE(record.take().empty());
}

TEST_F(VideoWindowDriverTest, given_theModeOfTheDesktop_when_goingFullScreen_then_onlyTheWindowChanges)
{
    // Arrange
    open(640, 480);

    // Action / Assert
    EXPECT_TRUE(video->setWindowFullscreen(VideoWindow::WINDOW_FULLSCREEN_DESKTOP));
    EXPECT_EQ((Calls{"fullscreen on"}), record.take());
    EXPECT_TRUE(has(VideoWindow::WINDOW_FULLSCREEN_DESKTOP));
    expectSize(1024, 768);
    // Its size is for later
    video->setWindowSize(320, 200);
    EXPECT_TRUE(record.take().empty());
    expectSize(1024, 768);
    EXPECT_EQ(320, video->getWindowedWidth());
}

TEST_F(VideoWindowDriverTest, given_aDisplayThatKeepsItsMode_when_goingFullScreen_then_theWindowStaysAsItWas)
{
    // Arrange
    open(640, 480);

    // Action / Assert: without a way to change it, and with one that fails
    record.canSetDisplayMode = false;
    EXPECT_FALSE(video->setWindowFullscreen(VideoWindow::WINDOW_FULLSCREEN));
    EXPECT_EQ((Calls{"read modes"}), record.take());
    record.canSetDisplayMode = true;
    record.setsDisplayMode = false;
    EXPECT_FALSE(video->setWindowFullscreen(VideoWindow::WINDOW_FULLSCREEN));
    EXPECT_EQ((Calls{"mode 640x480"}), record.take());
    EXPECT_FALSE(has(VideoWindow::WINDOW_FULLSCREEN));
    expectMode(0, 1024, 768);
}

TEST_F(VideoWindowDriverTest, given_aFullScreenWindow_when_creatingAndDestroyingIt_then_theModeIsTheOneOfTheWindow)
{
    // Arrange: in the second display
    video.reset(new VideoWindow(new RecordingVideoDriver(record)));

    // Action
    ASSERT_TRUE(video->createWindow("window", VideoWindow::POSITION_CENTERED | 1, VideoWindow::POSITION_CENTERED | 1,
                                    600, 400, VideoWindow::WINDOW_FULLSCREEN));

    // Assert
    expectSize(640, 480);
    expectMode(1, 640, 480);
    expectMode(0, 1024, 768);
    EXPECT_EQ(1, video->getWindowDisplayIndex());
    EXPECT_EQ("fullscreen on", record.take().back());
    video->destroyWindow();
    EXPECT_EQ((Calls{"mode 800x600", "fullscreen off", "hide", "destroy"}), record.take());
    expectMode(1, 800, 600);
}

TEST_F(VideoWindowDriverTest, given_aFullScreenWindow_when_losingTheKeyboard_then_isMinimizedUntilItIsRestored)
{
    // Arrange
    open(640, 480);
    video->setKeyboardFocus(true);
    video->setWindowFullscreen(VideoWindow::WINDOW_FULLSCREEN);
    record.take();
    events();

    // Action / Assert: the desktop has its mode meanwhile
    video->setKeyboardFocus(false);
    EXPECT_EQ((Calls{"grab off", "mode 1024x768", "fullscreen off", "minimize"}), record.take());
    EXPECT_TRUE(has(VideoWindow::WINDOW_MINIMIZED));
    expectMode(0, 1024, 768);
    video->sendWindowEvent(WindowEvent::WINDOW_RESTORED, 0, 0);
    EXPECT_EQ((Calls{"mode 640x480", "fullscreen on"}), record.take());
    EXPECT_FALSE(has(VideoWindow::WINDOW_MINIMIZED));

    // Not when the driver cannot do it, nor with the mode of the desktop
    video->setKeyboardFocus(true);
    record.take();
    record.canMinimize = false;
    video->setKeyboardFocus(false);
    EXPECT_EQ((Calls{"grab off"}), record.take());
    record.canMinimize = true;
    video->setWindowFullscreen(VideoWindow::WINDOW_FULLSCREEN_DESKTOP);
    video->setKeyboardFocus(true);
    record.take();
    video->setKeyboardFocus(false);
    EXPECT_EQ((Calls{"grab off"}), record.take());
}

TEST_F(VideoWindowDriverTest, given_theMouseInTheWindow_when_goingFullScreen_then_itGoesBackToItsPlace)
{
    // Arrange
    open(640, 480);
    video->sendMouseMotion(false, 30, 40);
    record.take();

    // Action
    video->setWindowFullscreen(VideoWindow::WINDOW_FULLSCREEN_DESKTOP);

    // Assert
    EXPECT_EQ((Calls{"fullscreen on", "warp 30,40"}), record.take());
}

//= The events of the window =============================================

TEST_F(VideoWindowDriverTest, given_aWindow_when_itMoves_then_onlyTheLastPlaceIsPendingWithItsDisplay)
{
    // Arrange
    open(320, 200);

    // Action
    video->sendWindowEvent(WindowEvent::WINDOW_MOVED, 100, 50);
    video->sendWindowEvent(WindowEvent::WINDOW_MOVED, VideoWindow::POSITION_UNDEFINED, 50);
    const size_t withoutChanges = events().size();
    video->sendWindowEvent(WindowEvent::WINDOW_MOVED, 200, 60);
    video->sendWindowEvent(WindowEvent::WINDOW_MOVED, 1100, 70);
    const std::vector<WindowEvent> moves = events();

    // Assert
    EXPECT_EQ(0U, withoutChanges);
    EXPECT_EQ(1100, video->getX());
    EXPECT_EQ(70, video->getY());
    ASSERT_EQ(2U, moves.size());
    EXPECT_EQ(WindowEvent::WINDOW_DISPLAY_CHANGED + 0, moves[0].getWindowEvent());
    EXPECT_EQ(1, moves[0].getData1());
    EXPECT_EQ(WindowEvent::WINDOW_MOVED + 0, moves[1].getWindowEvent());
    EXPECT_EQ(1100, moves[1].getData1());
    EXPECT_EQ(70, moves[1].getData2());
}

TEST_F(VideoWindowDriverTest, given_aWindow_when_itIsResized_then_onlyTheLastSizeIsPending)
{
    // Arrange
    open(320, 200);

    // Action: the last size takes its middle to the other display
    video->sendWindowEvent(WindowEvent::WINDOW_RESIZED, 320, 200);
    const size_t withoutChanges = events().size();
    video->sendWindowEvent(WindowEvent::WINDOW_RESIZED, 400, 300);
    video->sendWindowEvent(WindowEvent::WINDOW_RESIZED, 1900, 310);

    // Assert
    EXPECT_EQ(0U, withoutChanges);
    expectSize(1900, 310);
    EXPECT_EQ(1900, video->getWindowedWidth());
    EXPECT_EQ((std::vector<int>{WindowEvent::WINDOW_SIZE_CHANGED, WindowEvent::WINDOW_DISPLAY_CHANGED,
                                WindowEvent::WINDOW_RESIZED}),
              kinds());
}

TEST_F(VideoWindowDriverTest, given_aState_when_itIsRepeated_then_itsEventComesOnce)
{
    // Arrange: each event comes twice
    open(320, 200);
    const std::vector<int> sent = {WindowEvent::WINDOW_MAXIMIZED,    WindowEvent::WINDOW_MINIMIZED,
                                   WindowEvent::WINDOW_RESTORED,     WindowEvent::WINDOW_ENTER,
                                   WindowEvent::WINDOW_LEAVE,        WindowEvent::WINDOW_FOCUS_GAINED,
                                   WindowEvent::WINDOW_FOCUS_LOST,   WindowEvent::WINDOW_HIDDEN,
                                   WindowEvent::WINDOW_SHOWN,        WindowEvent::WINDOW_EXPOSED};
    const int flags[] = {VideoWindow::WINDOW_MAXIMIZED,
                         VideoWindow::WINDOW_MINIMIZED,
                         0,
                         VideoWindow::WINDOW_MOUSE_FOCUS,
                         0,
                         VideoWindow::WINDOW_INPUT_FOCUS,
                         0,
                         VideoWindow::WINDOW_HIDDEN,
                         0,
                         0};
    for (size_t i = 0; i < sent.size(); i++)
    {
        // Action
        video->sendWindowEvent(sent[i], 0, 0);
        video->sendWindowEvent(sent[i], 0, 0);

        // Assert: only the exposure has no state, and it is not pending twice
        const int shown = flags[i] == VideoWindow::WINDOW_HIDDEN ? 0 : +VideoWindow::WINDOW_SHOWN;
        EXPECT_EQ(flags[i] | shown, video->getWindowFlags()) << sent[i];
        EXPECT_EQ(std::vector<int>{sent[i]}, kinds()) << sent[i];
    }
}

TEST_F(VideoWindowDriverTest, given_theLastWindow_when_itIsClosed_then_theProgramIsAskedToQuit)
{
    // Arrange
    open(320, 200);

    // Action
    video->sendWindowEvent(WindowEvent::WINDOW_CLOSE, 0, 0);

    // Assert
    EXPECT_EQ((std::vector<int>{WindowEvent::WINDOW_CLOSE, WindowEvent::QUIT}), kinds());
}

//= The keyboard =========================================================

TEST_F(VideoWindowDriverTest, given_aKeyDown_when_theWindowLosesTheKeyboard_then_theKeyGoesUp)
{
    // Arrange
    open(320, 200);
    video->setKeyboardFocus(true);
    video->sendKeyboardKey(true, KeyEvent::KEY_LCTRL);
    events();

    // Action
    video->setKeyboardFocus(false);

    // Assert
    EXPECT_EQ((std::vector<int>{WindowEvent::KEY_UP, WindowEvent::WINDOW_FOCUS_LOST}), kinds());
    EXPECT_EQ(0, video->getModifierMask());
    EXPECT_FALSE(video->hasKeyboardFocus());
    // Keys that do not exist or are already up
    video->sendKeyboardKey(false, KeyEvent::KEY_LCTRL);
    video->sendKeyboardKey(true, KeyEvent::KEY_NONE);
    video->sendKeyboardKey(true, VideoWindow::KEYS);
    EXPECT_TRUE(events().empty());
}

TEST_F(VideoWindowDriverTest, given_text_when_typingIt_then_onlyThePrintableOneComesWhileItIsActive)
{
    // Arrange
    open(320, 200);

    // Action / Assert
    EXPECT_TRUE(video->isTextInputActive());
    video->sendKeyboardText("\n");
    video->sendKeyboardText("\x7F");
    video->sendKeyboardText("\xC3\xA9");
    const std::vector<WindowEvent> typed = events();
    ASSERT_EQ(1U, typed.size());
    EXPECT_STREQ("\xC3\xA9", typed[0].getText());
    // What is pending is lost when it stops
    video->sendKeyboardText("a");
    video->stopTextInput();
    video->sendKeyboardText("b");
    EXPECT_FALSE(video->isTextInputActive());
    EXPECT_TRUE(events().empty());
    video->startTextInput();
    video->sendKeyboardText("c");
    EXPECT_EQ(std::vector<int>{WindowEvent::TEXT_INPUT}, kinds());
}

//= The mouse ============================================================

TEST_F(VideoWindowDriverTest, given_theMouse_when_itLeavesAndComesBack_then_theWindowKnowsIt)
{
    // Arrange
    open(320, 200);
    video->sendMouseMotion(false, 300, 100);
    events();
    int x, y;

    // Action / Assert: the last position stays in the window
    EXPECT_FALSE(video->sendMouseMotion(false, 350, -10));
    const std::vector<WindowEvent> leaving = events();
    ASSERT_EQ(2U, leaving.size());
    EXPECT_EQ(WindowEvent::MOUSE_MOTION + 0, leaving[0].getType());
    EXPECT_EQ(319, leaving[0].getX());
    EXPECT_EQ(0, leaving[0].getY());
    EXPECT_EQ(WindowEvent::WINDOW_LEAVE + 0, leaving[1].getWindowEvent());
    EXPECT_FALSE(video->hasMouseFocus());
    EXPECT_FALSE(video->sendMouseMotion(false, 400, 250));
    EXPECT_TRUE(events().empty());
    video->sendMouseMotion(false, 10, 20);
    EXPECT_EQ((std::vector<int>{WindowEvent::WINDOW_ENTER, WindowEvent::MOUSE_MOTION}), kinds());
    EXPECT_FALSE(video->sendMouseMotion(false, 10, 20));
    EXPECT_FALSE(video->sendMouseMotion(false, -5, 300));
    video->getMouseState(x, y);
    EXPECT_EQ(0, x);
    EXPECT_EQ(199, y);
}

TEST_F(VideoWindowDriverTest, given_theButtons_when_pressingThem_then_theirStateHasABitOfEach)
{
    // Arrange
    open(320, 200);
    video->sendMouseMotion(false, 10, 20);
    events();
    int x, y;

    // Action: a button twice, and two that do not exist
    video->sendMouseButton(true, WindowEvent::BUTTON_LEFT);
    video->sendMouseButton(true, WindowEvent::BUTTON_LEFT);
    video->sendMouseButton(true, WindowEvent::BUTTON_RIGHT);
    video->sendMouseButton(true, 0);
    video->sendMouseButton(true, 33);
    const unsigned int pressed = video->getMouseState(x, y);
    video->sendMouseButton(false, WindowEvent::BUTTON_LEFT);

    // Assert
    EXPECT_EQ(5U, pressed);
    EXPECT_EQ(4U, video->getMouseState(x, y));
    EXPECT_EQ(10, x);
    EXPECT_EQ(20, y);
    EXPECT_EQ((std::vector<int>{WindowEvent::MOUSE_BUTTON_DOWN, WindowEvent::MOUSE_BUTTON_DOWN,
                                WindowEvent::MOUSE_BUTTON_UP}),
              kinds());
}

TEST_F(VideoWindowDriverTest, given_partsOfSteps_when_theWheelTurnsBack_then_theyAreForgotten)
{
    // Arrange: the turns, and the whole steps of each event
    open(320, 200);
    video->setMouseFocus(true);
    events();
    const float turns[][2] = {{0.75f, 0.75f}, {-0.5f, -0.5f}, {-0.5f, -0.5f}, {0.25f, 0.5f}, {2.0f, 1.5f}};
    const int steps[][2] = {{0, 0}, {0, 0}, {-1, -1}, {0, 0}, {2, 2}};

    // Action
    for (const auto &turn : turns)
    {
        video->sendMouseWheel(turn[0], turn[1]);
    }
    video->sendMouseWheel(0.0f, 0.0f);
    const std::vector<WindowEvent> wheels = events();

    // Assert
    ASSERT_EQ(5U, wheels.size());
    for (int i = 0; i < 5; i++)
    {
        EXPECT_EQ(steps[i][0], wheels[i].getWheelX()) << i;
        EXPECT_EQ(steps[i][1], wheels[i].getWheelY()) << i;
    }
}

TEST_F(VideoWindowDriverTest, given_aRelativeMouse_when_itMoves_then_onlyItsMotionMatters)
{
    // Arrange
    open(320, 200);
    video->setKeyboardFocus(true);
    video->sendMouseMotion(false, 100, 50);
    record.take();
    events();
    int x, y;
    video->getRelativeMouseState(x, y);

    // Action / Assert
    EXPECT_TRUE(video->setRelativeMouseMode(true));
    EXPECT_EQ((Calls{"relative on", "cursor off", "grab on"}), record.take());
    EXPECT_TRUE(video->isRelativeMode());
    EXPECT_FALSE(video->isRelativeModeWarp());
    EXPECT_TRUE(video->setRelativeMouseMode(true));
    EXPECT_TRUE(record.take().empty());
    EXPECT_TRUE(video->sendMouseMotion(true, 5, -3));
    EXPECT_FALSE(video->sendMouseMotion(true, 0, 0));
    EXPECT_TRUE(video->sendMouseMotion(true, 500, 0));
    const std::vector<WindowEvent> motions = events();
    ASSERT_EQ(2U, motions.size());
    EXPECT_EQ(5, motions[0].getXrel());
    EXPECT_EQ(-3, motions[0].getYrel());
    EXPECT_EQ(105, motions[0].getX());
    EXPECT_EQ(319, motions[1].getX());
    video->getRelativeMouseState(x, y);
    EXPECT_EQ(505, x);
    EXPECT_EQ(-3, y);
    video->getRelativeMouseState(x, y);
    EXPECT_EQ(0, x);
    EXPECT_EQ(0, y);

    // The mouse goes back to its place, and the pending motion is lost
    video->sendMouseMotion(true, -19, 3);
    EXPECT_TRUE(video->setRelativeMouseMode(false));
    EXPECT_EQ((Calls{"relative off", "grab off", "warp 300,50", "cursor on"}), record.take());
    EXPECT_TRUE(events().empty());
}

TEST_F(VideoWindowDriverTest, given_noRelativeMouse_when_askingForIt_then_theMouseIsHeldInTheCenter)
{
    // Arrange
    open(320, 200);
    record.hasRelativeMouse = false;
    video->setKeyboardFocus(true);
    record.take();
    events();

    // Action
    EXPECT_TRUE(video->setRelativeMouseMode(true));
    const Calls enabling = record.take();
    video->sendMouseMotion(false, 160, 100);
    events();
    const bool first = video->sendMouseMotion(false, 163, 98);
    const Calls moving = record.take();
    const bool center = video->sendMouseMotion(false, 160, 100);
    const bool second = video->sendMouseMotion(false, 158, 101);
    const std::vector<WindowEvent> motions = events();

    // Assert: the way back to the center is not a motion
    EXPECT_TRUE(video->isRelativeModeWarp());
    EXPECT_EQ("warp 160,100", enabling[enabling.size() - 2]);
    EXPECT_EQ("grab on", enabling.back());
    EXPECT_TRUE(first);
    EXPECT_EQ(Calls{"warp 160,100"}, moving);
    EXPECT_FALSE(center);
    EXPECT_TRUE(second);
    ASSERT_EQ(2U, motions.size());
    EXPECT_EQ(-2, motions[1].getXrel());
    EXPECT_EQ(1, motions[1].getYrel());

    // It is held again when the keyboard comes back
    video->setKeyboardFocus(false);
    record.take();
    video->setKeyboardFocus(true);
    EXPECT_EQ((Calls{"warp 160,100", "grab on"}), record.take());
    EXPECT_TRUE(video->setRelativeMouseMode(false));
    EXPECT_FALSE(video->isRelativeModeWarp());
    EXPECT_EQ("cursor on", record.take().back());

    // There is no way without the warps
    record.canWarp = false;
    EXPECT_FALSE(video->setRelativeMouseMode(true));
    EXPECT_FALSE(video->isRelativeMode());
}

TEST_F(VideoWindowDriverTest, given_aDriverWithoutWarps_when_movingTheMouse_then_onlyTheWindowMovesIt)
{
    // Arrange
    open(320, 200);
    record.canWarp = false;
    video->setLastMousePosition(5, 5);
    int x, y;

    // Action
    video->warpMouseInWindow(20, 30);
    video->getMouseState(x, y);

    // Assert
    EXPECT_EQ(20, x);
    EXPECT_EQ(30, y);
    EXPECT_EQ(std::vector<int>{WindowEvent::MOUSE_MOTION}, kinds());
    EXPECT_TRUE(record.take().empty());
    // Not in a window that is not seen
    video->sendWindowEvent(WindowEvent::WINDOW_MINIMIZED, 0, 0);
    events();
    video->warpMouseInWindow(50, 60);
    EXPECT_TRUE(events().empty());
}

//= The reading of the events ============================================

TEST_F(VideoWindowDriverTest, given_sourcesOfEvents_when_changingThem_then_eachOneKnowsItsWindow)
{
    // Arrange
    CountingSource first;
    CountingSource second;
    open(320, 200);

    // Action / Assert
    video->setEventSource(&first);
    EXPECT_EQ(video.get(), first.video);
    video->setEventSource(&second);
    EXPECT_EQ(nullptr, first.video);
    EXPECT_EQ(video.get(), second.video);
    video->pumpEvents();
    EXPECT_EQ(0, first.pumps);
    EXPECT_EQ(1, second.pumps);
    WindowEvent event;
    EXPECT_TRUE(video->peekEvent(event));
    EXPECT_EQ(1, event.getIndex());
    video.reset();
    EXPECT_EQ(nullptr, second.video);
}

TEST_F(VideoWindowDriverTest, given_theEventsOfTheSystem_when_polling_then_areReadOncePerCycle)
{
    // Arrange
    open(320, 200);
    const auto quit = [](VideoWindow &window) { window.pushEvent(WindowEvent::quit()); };
    record.pumps.push_back(quit);
    record.pumps.push_back(quit);
    WindowEvent event;

    // Action / Assert
    EXPECT_TRUE(video->pollEvent(&event));
    EXPECT_EQ(WindowEvent::QUIT + 0, event.getType());
    EXPECT_FALSE(video->pollEvent(&event));
    EXPECT_EQ(1U, record.pumps.size());
    EXPECT_TRUE(video->pollEvent(&event));
    EXPECT_FALSE(video->pollEvent(&event));
    // Without an event, it tells whether there is one
    EXPECT_FALSE(video->pollEvent(nullptr));
    record.pumps.push_back(quit);
    EXPECT_FALSE(video->pollEvent(&event));
    EXPECT_TRUE(video->pollEvent(nullptr));
}

TEST_F(VideoWindowDriverTest, given_aDriverThatWaits_when_waiting_then_itSleepsUntilAnEvent)
{
    // Arrange: the first event of the system gives nothing to the window
    open(320, 200);
    CountingSource source;
    source.first = 1000;
    record.canWait = true;
    record.waits.push_back([](VideoWindow &) { return 1; });
    record.waits.push_back([](VideoWindow &window) {
        window.pushEvent(WindowEvent::quit());
        return 1;
    });
    WindowEvent event;

    // Action / Assert
    EXPECT_TRUE(video->waitEvent());
    EXPECT_EQ((Calls{"wait -1", "wait -1"}), record.take());
    // It is still there
    EXPECT_TRUE(video->waitEvent());
    EXPECT_TRUE(record.take().empty());
    EXPECT_TRUE(video->peekEvent(event));
    EXPECT_EQ(WindowEvent::QUIT + 0, event.getType());
    events();

    // Now and then with the joysticks, and the end of the time is no event
    source.periodic = true;
    video->setEventSource(&source);
    EXPECT_FALSE(video->waitEvent());
    EXPECT_EQ((Calls{"wait 3000"}), record.take());
    // The source goes away before the window
    video->setEventSource(nullptr);
}

TEST_F(VideoWindowDriverTest, given_noWayToSleep_when_waiting_then_theEventsArePolled)
{
    // Arrange: with a driver that cannot, one that fails, and a source that has to be read
    for (int i = 0; i < 3; i++)
    {
        CountingSource source;
        source.first = 4;
        source.polling = i == 2;
        record.canWait = i > 0;
        open(320, 200);
        source.pumps = 0;
        record.waits.clear();
        record.waits.push_back([](VideoWindow &) { return -1; });
        video->setEventSource(&source);

        // Action
        const bool found = video->waitEvent();

        // Assert
        EXPECT_TRUE(found) << i;
        EXPECT_EQ(4, source.pumps) << i;
        EXPECT_EQ(i == 1 ? Calls{"wait -1"} : Calls(), record.take()) << i;
        video->setEventSource(nullptr);
    }
}

//= DummyVideoDriver =====================================================

TEST(DummyVideoDriverTest, given_theDummyDriver_when_usingTheWindow_then_onlyItsStateChanges)
{
    // Arrange
    const unsigned int icon[1] = {0};
    int x, y;
    VideoWindow video(new DummyVideoDriver());
    ASSERT_TRUE(video.createWindow("window", 0, 0, 640, 480, 0));

    // Action / Assert: there are no modes to change, only the one of the desktop
    EXPECT_TRUE(video.setWindowFullscreen(VideoWindow::WINDOW_FULLSCREEN_DESKTOP));
    video.getWindowSize(x, y);
    EXPECT_EQ(1024, x);
    EXPECT_EQ(768, y);
    EXPECT_TRUE(video.setWindowFullscreen(0));
    video.setWindowIcon(icon, 1, 1);
    video.setWindowTitle("other");
    EXPECT_EQ(nullptr, video.createSurface());

    // The mouse only moves in the window, and it cannot be relative
    video.setMouseFocus(true);
    video.warpMouseInWindow(20, 30);
    video.getMouseState(x, y);
    EXPECT_EQ(20, x);
    EXPECT_EQ(30, y);
    EXPECT_FALSE(video.setRelativeMouseMode(true));
    video.setKeyboardFocus(true);
    video.setKeyboardFocus(false);
    EXPECT_EQ(0, video.getWindowFlags() & VideoWindow::WINDOW_MINIMIZED);

    // An event that is already there does not need to wait for the system
    EXPECT_TRUE(video.waitEvent());
    video.destroyWindow();
    EXPECT_FALSE(video.isCreated());
}
