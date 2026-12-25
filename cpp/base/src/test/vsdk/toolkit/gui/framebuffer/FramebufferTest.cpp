#include <gtest/gtest.h>

#include "vsdk/toolkit/gui/framebuffer/Framebuffer.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferSnapshot.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferText.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferTheme.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferTestSupport.h"

/**
The operations that `Framebuffer` gives to every backend, and the small classes over them: the snapshot of an area,
the positions in UTF-8 texts and the themes. The framebuffer GUI has no Java counterpart.
*/
namespace {
const uint32_t BACKGROUND = 0x123456;
const uint32_t INK = 0xFF8800;
}

TEST(FramebufferTest, given_aSquare_when_fillingThePolygon_then_itsInsideAndItsEdgesArePainted) {
    // 1. Arrange
    MemoryFramebuffer surface(12, 12);
    const int square[] = {2, 2, 6, 2, 6, 6, 2, 6};

    // Action
    surface.fillPolygon(square, 4, INK);

    // Assert
    EXPECT_EQ(25, surface.count(2, 2, 5, 5, INK));
    EXPECT_EQ(25, surface.count(0, 0, 12, 12, INK));
}

TEST(FramebufferTest, given_aConcavePolygon_when_fillingIt_then_itsNotchStaysEmpty) {
    // 1. Arrange
    MemoryFramebuffer surface(12, 12);
    // A U: its notch goes from x = 2 to x = 6 down to y = 6
    const int u[] = {0, 0, 2, 0, 2, 6, 6, 6, 6, 0, 8, 0, 8, 8, 0, 8};

    // Action
    surface.fillPolygon(u, 8, INK);

    // Assert
    EXPECT_EQ(18, surface.count(3, 0, 3, 6, BACKGROUND));
    EXPECT_EQ(9 * 9 - 18, surface.count(0, 0, 12, 12, INK));
}

TEST(FramebufferTest, given_lessThanThreeVertices_when_fillingThePolygon_then_onlyALineOrNothingIsPainted) {
    // 1. Arrange
    MemoryFramebuffer surface(12, 12);
    const int segment[] = {1, 3, 8, 3};

    // Action / Assert
    surface.fillPolygon(nullptr, 4, INK);
    surface.fillPolygon(segment, 1, INK);
    EXPECT_EQ(0, surface.count(0, 0, 12, 12, INK));
    surface.fillPolygon(segment, 2, INK);
    EXPECT_EQ(8, surface.count(1, 3, 8, 1, INK));
    EXPECT_EQ(8, surface.count(0, 0, 12, 12, INK));
}

TEST(FramebufferTest, given_anImage_when_puttingIt_then_itsRowsGoFromTheTopInsideTheClip) {
    // 1. Arrange
    MemoryFramebuffer surface(8, 8);
    const uint32_t image[] = {1, 2, 3, 4, 5, 6};
    uint32_t read[6];

    // Action
    surface.setClip(0, 0, 5, 8);
    surface.putImage(3, 4, 3, 2, image);
    surface.putImage(0, 0, 3, 2, nullptr);
    surface.resetClip();

    // Assert
    EXPECT_EQ(1u, surface.nativePixel(3, 4));
    EXPECT_EQ(2u, surface.nativePixel(4, 4));
    EXPECT_EQ(BACKGROUND, surface.nativePixel(5, 4));
    EXPECT_EQ(4u, surface.nativePixel(3, 5));
    EXPECT_EQ(5u, surface.nativePixel(4, 5));
    EXPECT_EQ(BACKGROUND, surface.nativePixel(0, 0));
    // A backend that does not say how to read its colors cannot read them
    EXPECT_FALSE(surface.readImage(3, 4, 3, 2, read));
}

TEST(FramebufferTest, given_anInputWithoutOptionalDevices_when_askingForThem_then_itHasNone) {
    // 1. Arrange
    ScriptedInput input;
    FramebufferEvent event;
    EXPECT_FALSE(event.isKey());
    EXPECT_FALSE(event.isMouse());
    input.add(keyPress(KeyEvent::KEY_UP));
    input.add(wheel(1, 2, -1));

    // Action / Assert
    // Without a timed wait, it waits for the next event
    EXPECT_TRUE(input.waitEventWithTimeout(event, 10));
    EXPECT_TRUE(event.isKey());
    EXPECT_FALSE(event.isMouse());
    EXPECT_TRUE(input.waitEventWithTimeout(event, 10));
    EXPECT_TRUE(event.isMouse());
    EXPECT_FALSE(event.isKey());
    EXPECT_FALSE(input.waitEventWithTimeout(event, 10));
    EXPECT_FALSE(input.hasPendingEvent());
    EXPECT_FALSE(input.warpPointer(3, 3));
    const char *message = nullptr;
    EXPECT_FALSE(input.executeMenuCommand("IDC_ANY", message));
    EXPECT_EQ(nullptr, message);
}

TEST(FramebufferSnapshotTest, given_anAreaPartlyOutside_when_restoringIt_then_theVisiblePartComesBackOnce) {
    // 1. Arrange
    MemoryFramebuffer surface(10, 8);
    for (int i = 0; i < 80; i++) {
        surface.putNativePixel(i % 10, i / 10, (uint32_t)i);
    }
    const std::vector<uint32_t> before = surface.getPixels();
    FramebufferSnapshot corner;
    FramebufferSnapshot opposite;

    // Action
    const bool captured1 = corner.capture(surface, -3, -2, 6, 5);
    const bool captured2 = opposite.capture(surface, 7, 6, 50, 50);
    surface.fillRectangle(0, 0, 3, 3, INK);
    surface.fillRectangle(7, 6, 3, 2, INK);
    corner.restore();
    opposite.restore();
    const std::vector<uint32_t> restored = surface.getPixels();
    surface.fillRectangle(0, 0, 10, 8, INK);
    corner.restore();

    // Assert
    EXPECT_TRUE(captured1);
    EXPECT_TRUE(captured2);
    EXPECT_EQ(before, restored);
    // The snapshot was spent by the first restore
    EXPECT_EQ(80, surface.count(0, 0, 10, 8, INK));
}

TEST(FramebufferSnapshotTest, given_anAreaWithoutPixels_when_capturingIt_then_nothingIsSavedNorRestored) {
    // 1. Arrange
    MemoryFramebuffer surface(10, 8);
    FramebufferSnapshot snapshot;

    // Action / Assert
    EXPECT_FALSE(snapshot.capture(surface, 1, 1, 0, 4));
    EXPECT_FALSE(snapshot.capture(surface, 1, 1, 4, -1));
    EXPECT_FALSE(snapshot.capture(surface, 10, 0, 4, 4));
    EXPECT_FALSE(snapshot.capture(surface, 0, 8, 4, 4));
    EXPECT_FALSE(snapshot.capture(surface, -4, 0, 4, 4));
    EXPECT_FALSE(snapshot.capture(surface, 0, -4, 4, 4));
    // A failed capture forgets the previous one
    EXPECT_TRUE(snapshot.capture(surface, 0, 0, 10, 8));
    EXPECT_FALSE(snapshot.capture(surface, 1, 1, 0, 0));
    surface.fillRectangle(0, 0, 10, 8, INK);
    snapshot.restore();
    EXPECT_EQ(80, surface.count(0, 0, 10, 8, INK));
}

TEST(FramebufferTextTest, given_utf8Text_when_movingByCharacters_then_theOffsetsFallOnTheirFirstBytes) {
    // 1. Arrange
    // a, n with tilde (2 bytes), euro sign (3 bytes), z
    const java::String text("a\xC3\xB1\xE2\x82\xACz");
    const int offsets[] = {0, 1, 3, 6, 7};

    // Action / Assert
    for (int i = 0; i < 4; i++) {
        EXPECT_EQ(offsets[i + 1], FramebufferText::next(text, offsets[i]));
        EXPECT_EQ(offsets[i], FramebufferText::previous(text, offsets[i + 1]));
        EXPECT_EQ(offsets[i], FramebufferText::offsetOf(text, i));
        EXPECT_EQ(i, FramebufferText::characters(text, offsets[i]));
    }
    // The ends of the text
    EXPECT_EQ(7, FramebufferText::next(text, 7));
    EXPECT_EQ(0, FramebufferText::previous(text, 0));
    EXPECT_EQ(7, FramebufferText::offsetOf(text, 20));
    EXPECT_EQ(4, FramebufferText::characters(text, 100));
}

TEST(FramebufferTextTest, given_theCharacterOfAKey_when_encodingIt_then_isUtf8AndControlsAreEmpty) {
    // 1. Arrange / Action / Assert
    EXPECT_STREQ("A", FramebufferText::fromKey('A').c_str());
    EXPECT_STREQ("~", FramebufferText::fromKey('~').c_str());
    EXPECT_STREQ("\xC3\xB1", FramebufferText::fromKey((char)0xF1).c_str());
    EXPECT_STREQ("\xC2\xA0", FramebufferText::fromKey((char)0xA0).c_str());
    EXPECT_TRUE(FramebufferText::fromKey('\n').isEmpty());
    EXPECT_TRUE(FramebufferText::fromKey(0).isEmpty());
    EXPECT_TRUE(FramebufferText::fromKey(0x7F).isEmpty());
    EXPECT_TRUE(FramebufferText::fromKey((char)0x85).isEmpty());
}

TEST(FramebufferThemeTest, given_surfaces_when_choosingTheirTheme_then_followsTheirDepthAndSize) {
    // 1. Arrange
    MemoryFramebuffer monochrome(640, 480, 0, 1);
    MemoryFramebuffer small(320, 200, 0, 8);
    MemoryFramebuffer large(640, 480, 0, 4);

    // Action
    const FramebufferTheme flat = FramebufferTheme::forSurface(monochrome);
    const FramebufferTheme thin = FramebufferTheme::forSurface(small);
    const FramebufferTheme thick = FramebufferTheme::forSurface(large);

    // Assert
    EXPECT_FALSE(flat.isShaded());
    EXPECT_EQ(1, flat.getShadowThickness());
    // The armed entry is in inverse video
    EXPECT_EQ(flat.getText(), flat.getArmedFace());
    EXPECT_EQ(flat.getFace(), flat.getArmedText());
    EXPECT_TRUE(thin.isShaded());
    EXPECT_EQ(1, thin.getShadowThickness());
    EXPECT_TRUE(thick.isShaded());
    EXPECT_EQ(2, thick.getShadowThickness());
}

TEST(FramebufferThemeTest, given_aTheme_when_listingItsColors_then_eachOneComesOnceAndOnlyThoseThatFit) {
    // 1. Arrange
    const FramebufferTheme flat = FramebufferTheme::monochrome();
    const FramebufferTheme shaded = FramebufferTheme::decwindows(2);
    uint32_t colors[12];

    // Action / Assert
    ASSERT_EQ(2, flat.colors(colors, 12));
    EXPECT_NE(colors[0], colors[1]);
    // armedText, activeLight, disabledText and armedFace repeat other colors
    const int count = shaded.colors(colors, 12);
    ASSERT_EQ(8, count);
    for (int i = 0; i < count; i++) {
        for (int j = 0; j < i; j++) {
            EXPECT_NE(colors[i], colors[j]);
        }
    }
    EXPECT_EQ(3, shaded.colors(colors, 3));
}
