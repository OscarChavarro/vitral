#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/media/crt/CrtDisplay.h"
#include "vsdk/toolkit/media/crt/CrtFrame.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/render/vulkan14/crt/VulkanCrtRenderer.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanSession.h"

/** Draws some strokes without a window, and reads the pixels of the frame */
class VulkanCrtRendererTest : public ::testing::Test {
  protected:
    static const int WIDTH = 640;
    static const int HEIGHT = 480;

    VulkanSession session;
    VulkanCrtRenderer renderer;
    CrtDisplay display;
    CrtFrame frame;
    /// OWN: deleted in `TearDown` and before each new one.
    RGBImageUncompressed *image;

    VulkanCrtRendererTest() : image(nullptr) {}

    void
    SetUp() override
    {
        if (!session.init(false)) {
            GTEST_SKIP() << "No Vulkan 1.4 device";
        }
        renderer.init(session.getDevice(), session.getPhysicalDevice(),
            session.getQueue(), session.getQueueFamilyIndex());
        renderer.getSpirvReader().addSearchPath("build/etc/spir-v");
        ASSERT_TRUE(renderer.attachOffscreen(WIDTH, HEIGHT));
        display.getSettings().setSquareFace(true);
        display.setWindowSize(WIDTH, HEIGHT);
    }

    void
    TearDown() override
    {
        delete image;
        renderer.destroy();
    }

    void
    run(int frames)
    {
        for (int i = 0; i < frames; i++) {
            display.advance(1.0 / 60.0, frame);
            renderer.drawFrame(frame);
        }
        delete image;
        image = renderer.readShownFrame();
        ASSERT_TRUE(image != nullptr);
        ASSERT_EQ(image->getXSize(), int(WIDTH));
        ASSERT_EQ(image->getYSize(), int(HEIGHT));
    }

    /** Largest channel of a pixel */
    int
    getLevel(int x, int y) const
    {
        RGBPixel p;
        image->getPixelRgb(x, y, &p);
        const int r = static_cast<unsigned char>(p.getR());
        const int g = static_cast<unsigned char>(p.getG());
        const int b = static_cast<unsigned char>(p.getB());
        return r > g ? (r > b ? r : b) : (g > b ? g : b);
    }

    /** The level where the viewer sees a point of the calligraphic coordinates */
    int
    getLevelAt(double x, double y) const
    {
        double windowX;
        double windowY;
        display.getFace().calligraphicToWindow(x, y, windowX, windowY);
        return getLevel(static_cast<int>(windowX), static_cast<int>(windowY));
    }

    static java::ArrayList<BeamLine>
    makeSquare()
    {
        java::ArrayList<BeamLine> lines;
        lines.add(BeamLine(-0.8, 0.8, 0.8, 0.8, 1.0f));
        lines.add(BeamLine(0.8, 0.8, 0.8, -0.8, 1.0f));
        lines.add(BeamLine(0.8, -0.8, -0.8, -0.8, 1.0f));
        lines.add(BeamLine(-0.8, -0.8, -0.8, 0.8, 1.0f));
        return lines;
    }

    static java::ArrayList<BeamLine>
    makeCross()
    {
        java::ArrayList<BeamLine> lines;
        lines.add(BeamLine(-0.1, 0.0, 0.1, 0.0, 1.0f));
        lines.add(BeamLine(0.0, -0.1, 0.0, 0.1, 1.0f));
        return lines;
    }

    void
    expectSquare() const
    {
        for (int i = -7; i <= 7; i++) {
            const double t = i / 10.0;
            EXPECT_GT(getLevelAt(t, 0.8), 100) << t;
            EXPECT_GT(getLevelAt(t, -0.8), 100) << t;
            EXPECT_GT(getLevelAt(0.8, t), 100) << t;
            EXPECT_GT(getLevelAt(-0.8, t), 100) << t;
            EXPECT_LT(getLevelAt(t, 0.4), 50) << t;
        }
        // Out of the square face
        EXPECT_EQ(getLevel(40, HEIGHT / 2), 0);
        EXPECT_EQ(getLevel(WIDTH - 40, HEIGHT / 2), 0);
    }
};

TEST_F(VulkanCrtRendererTest, given_strokes_when_refreshed_then_theyAreLitWhereTheFaceMapsThem) {
    ASSERT_TRUE(display.setPhosphor("P7"));
    display.submit(makeSquare());
    display.submitMovingPart(makeCross());

    run(20);

    expectSquare();
    EXPECT_GT(getLevelAt(0.05, 0.0), 100);
    EXPECT_GT(getLevelAt(0.0, -0.05), 100);
}

TEST_F(VulkanCrtRendererTest, given_plainMode_when_refreshed_then_theFaceIsFlatAndDark) {
    display.getSettings().setPlain(true);
    display.submit(makeSquare());

    run(20);

    expectSquare();
    EXPECT_EQ(getLevelAt(0.0, 0.0), 0);
    EXPECT_EQ(getLevelAt(-0.99, 0.99), 0);
    // Flat: y = 0.8 is at 0.1 of the height
    EXPECT_GT(getLevel(WIDTH / 2, HEIGHT / 10), 100);
}

TEST_F(VulkanCrtRendererTest, given_storageTube_when_theCrossGoes_then_onlyThePictureStays) {
    display.setDisplayModel(DisplayModel::STORAGE);
    display.submit(makeSquare());
    display.submitMovingPart(makeCross());
    run(60);
    expectSquare();
    EXPECT_GT(getLevelAt(0.05, 0.0), 100);

    display.submitMovingPart(java::ArrayList<BeamLine>());
    java::ArrayList<BeamLine> more;
    more.add(BeamLine(-0.5, -0.5, 0.5, -0.5, 1.0f));
    ASSERT_TRUE(display.append(more));
    run(60);

    expectSquare();
    EXPECT_LT(getLevelAt(0.05, 0.0), 50);
    EXPECT_GT(getLevelAt(0.25, -0.5), 100);
}

TEST_F(VulkanCrtRendererTest, given_newSize_when_drawnAgain_then_theImageHasIt) {
    display.submit(makeSquare());
    run(5);

    renderer.takeResizedFlag();
    renderer.resize(300, 400);
    EXPECT_TRUE(renderer.takeResizedFlag());
    EXPECT_TRUE(renderer.readShownFrame() == nullptr);
    display.setWindowSize(300, 400);
    EXPECT_TRUE(display.needsPicture());
    display.submit(makeSquare());
    display.advance(1.0 / 60.0, frame);
    renderer.drawFrame(frame);

    RGBImageUncompressed *other = renderer.readShownFrame();
    ASSERT_TRUE(other != nullptr);
    EXPECT_EQ(other->getXSize(), 300);
    EXPECT_EQ(other->getYSize(), 400);
    delete other;
}

TEST_F(VulkanCrtRendererTest, given_surround_when_drawn_then_isOnlyOutOfTheSquareFace)
{
    // Arrange: a red image as large as the frame
    RGBImageUncompressed surround;
    ASSERT_TRUE(surround.init(WIDTH, HEIGHT));
    RGBPixel red;
    red.setR(static_cast<char>(200));
    red.setG(0);
    red.setB(0);
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            surround.putPixelRgb(x, y, &red);
        }
    }
    display.submit(makeSquare());

    // Action
    renderer.setSurround(&surround);
    run(20);

    // Assert
    EXPECT_NEAR(getLevel(20, HEIGHT / 2), 200, 3);
    EXPECT_NEAR(getLevel(WIDTH - 20, HEIGHT / 2), 200, 3);
    EXPECT_LT(getLevelAt(0.3, 0.3), 50);
    EXPECT_GT(getLevelAt(0.0, 0.8), 100);

    // Action: without it the margins are black again
    renderer.setSurround(nullptr);
    run(3);

    // Assert
    EXPECT_EQ(getLevel(20, HEIGHT / 2), 0);
}
