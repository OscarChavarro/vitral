#include <gtest/gtest.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <cstring>
#include <memory>
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/window/NativeVideoDriver.h"
#include "vsdk/toolkit/gui/window/VideoWindow.h"
#include "vsdk/toolkit/gui/window/WindowSurface.h"
#include "vsdk/toolkit/gui/window/xlib/XlibVideoDriver.h"

TEST(XlibVideoDriverTest, given_aWindow_when_drawingAFrame_then_theServerHasItsPixels)
{
    EXPECT_STREQ("x11", NativeVideoDriver::getName());
    XlibVideoDriver* driver = static_cast<XlibVideoDriver*>(NativeVideoDriver::create());
    if (!driver) GTEST_SKIP() << "An X display is required (use xvfb-run)";
    VideoWindow video(driver);
    ASSERT_TRUE(video.isReady());
    ASSERT_TRUE(video.createWindow("Vitral window tests", 0, 0, 64, 48, 0));
    EXPECT_EQ(static_cast<unsigned int>('a'), video.getKeyCharacter(KeyEvent::KEY_a));

    const std::unique_ptr<WindowSurface> surface(video.createSurface());
    ASSERT_TRUE(surface != nullptr);
    ASSERT_FALSE(surface->getFormat().isEmpty());
    const int bytes = surface->getFormat().getBytesPerPixel();
    const unsigned int color = surface->getFormat().mapColor(0xFF8000U);
    for (int frame = 0; frame < 3; ++frame) {
        unsigned char* pixels = surface->beginFrame(64, 48);
        ASSERT_TRUE(pixels != nullptr);
        for (int y = 0; y < 48; ++y) {
            for (int x = 0; x < 64; ++x) {
                std::memcpy(pixels + y * surface->getPitch() + x * bytes, &color, bytes);
            }
        }
        surface->endFrame();
    }
    // It waits until the server has read the image that was sent last but one
    ASSERT_TRUE(surface->beginFrame(64, 48) != nullptr);

    XWindowAttributes attributes;
    ASSERT_NE(0, XGetWindowAttributes(driver->getDisplay(), driver->getWindow(), &attributes));
    EXPECT_EQ(64, attributes.width);
    EXPECT_EQ(48, attributes.height);
    XImage* image = XGetImage(driver->getDisplay(), driver->getWindow(), 32, 24, 1, 1, AllPlanes, ZPixmap);
    ASSERT_TRUE(image != nullptr);
    EXPECT_EQ(color & 0xFFFFFFU, XGetPixel(image, 0, 0) & 0xFFFFFFU);
    XDestroyImage(image);
}
