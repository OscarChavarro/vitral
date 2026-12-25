#include <gtest/gtest.h>

#include "vsdk/toolkit/gui/framebuffer/FramebufferPainter.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferTheme.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferWindowFrame.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferTestSupport.h"

/**
The Motif primitives and the window frame, with the shaded theme and with the flat one of the monochrome surfaces.
*/
namespace {
const uint32_t BACKGROUND = 0x123456;

// The x of the underline of the mnemonic of a label drawn at (10, 10), or -1
int underlineOf(const char *text, char mnemonic) {
    const FramebufferTheme theme = FramebufferTheme::decwindows(2);
    MemoryFramebuffer surface(200, 40);
    FramebufferPainter(surface, theme).label(10, 10, text, mnemonic, true, false);
    for (int x = 0; x < 200; x++) {
        if (surface.nativePixel(x, 24) == theme.getText()) {
            // As wide as the character, without the gap to the next one
            EXPECT_EQ(7, surface.count(0, 24, 200, 1, theme.getText()));
            return x;
        }
    }
    return -1;
}
}

TEST(FramebufferPainterTest, given_aShadedTheme_when_drawingBevels_then_theLightComesFromTheTopLeft) {
    // 1. Arrange
    const FramebufferTheme theme = FramebufferTheme::decwindows(2);
    for (int active = 0; active < 2; active++) {
        const uint32_t light = active ? theme.getActiveLight() : theme.getLight();
        const uint32_t dark = active ? theme.getActiveShadow() : theme.getShadow();
        for (int raised = 0; raised < 2; raised++) {
            MemoryFramebuffer surface(40, 40);

            // Action
            FramebufferPainter(surface, theme).bevel(10, 10, 20, 12, raised == 1, active == 1);

            // Assert
            const uint32_t topLeft = raised ? light : dark;
            const uint32_t bottomRight = raised ? dark : light;
            EXPECT_EQ(topLeft, surface.nativePixel(10, 10));
            EXPECT_EQ(topLeft, surface.nativePixel(11, 11));
            EXPECT_EQ(topLeft, surface.nativePixel(20, 11));
            EXPECT_EQ(topLeft, surface.nativePixel(11, 15));
            EXPECT_EQ(bottomRight, surface.nativePixel(29, 21));
            EXPECT_EQ(bottomRight, surface.nativePixel(28, 20));
            EXPECT_EQ(bottomRight, surface.nativePixel(20, 20));
            EXPECT_EQ(bottomRight, surface.nativePixel(28, 15));
            // Two pixels thick: the inside is not touched, nor the outside
            EXPECT_EQ(16 * 8, surface.count(12, 12, 16, 8, BACKGROUND));
            // The two corners where light and shadow meet keep the face, in each line of the bevel
            EXPECT_EQ(40 * 40 - 20 * 12 + 16 * 8 + 4, surface.count(0, 0, 40, 40, BACKGROUND));
        }
    }
}

TEST(FramebufferPainterTest, given_aFlatTheme_when_drawingAPanel_then_isTheFaceInsideAnOutline) {
    // 1. Arrange
    const FramebufferTheme theme = FramebufferTheme::monochrome();
    MemoryFramebuffer surface(40, 40);

    // Action
    FramebufferPainter(surface, theme).panel(10, 10, 20, 12, false, false);

    // Assert
    EXPECT_EQ(2 * 20 + 2 * 10, surface.count(10, 10, 20, 12, theme.getOutline()));
    EXPECT_EQ(18 * 10, surface.count(11, 11, 18, 10, theme.getFace()));
}

TEST(FramebufferPainterTest, given_bothThemes_when_drawingASeparator_then_isEtchedOrALine) {
    // 1. Arrange
    const FramebufferTheme shaded = FramebufferTheme::decwindows(2);
    const FramebufferTheme flat = FramebufferTheme::monochrome();
    MemoryFramebuffer surface(40, 40);

    // Action
    FramebufferPainter(surface, shaded).separator(5, 10, 20);
    FramebufferPainter(surface, flat).separator(5, 20, 20);

    // Assert
    EXPECT_EQ(20, surface.count(5, 10, 20, 1, shaded.getShadow()));
    EXPECT_EQ(20, surface.count(5, 11, 20, 1, shaded.getLight()));
    EXPECT_EQ(20, surface.count(5, 20, 20, 1, flat.getOutline()));
    EXPECT_EQ(40 * 40 - 60, surface.count(0, 0, 40, 40, BACKGROUND));
}

TEST(FramebufferPainterTest, given_mnemonics_when_drawingTheirLabels_then_theFirstOccurrenceIsUnderlined) {
    // 1. Arrange / Action / Assert
    EXPECT_EQ(10, underlineOf("File", 'F'));
    // The exact character goes before the other case of the letter
    EXPECT_EQ(10 + 1 * 8, underlineOf("Save As", 'a'));
    EXPECT_EQ(10 + 5 * 8, underlineOf("Save As", 'A'));
    EXPECT_EQ(10 + 6 * 8, underlineOf("Save As", 's'));
    EXPECT_EQ(10 + 3 * 8, underlineOf("open", 'N'));
    // Characters of two bytes take one cell
    EXPECT_EQ(10 + 1 * 8, underlineOf("\xC3\xA1rbol", 'r'));
    EXPECT_EQ(-1, underlineOf("File", 'z'));
    EXPECT_EQ(-1, underlineOf("File", '\0'));
    EXPECT_EQ(-1, underlineOf("\xC3\xA1rbol", '\xC3'));
}

TEST(FramebufferPainterTest, given_disabledAndArmedLabels_when_drawingThem_then_theyAreEtchedOrInTheArmedColor) {
    // 1. Arrange
    const FramebufferTheme shaded = FramebufferTheme::decwindows(2);
    const FramebufferTheme flat = FramebufferTheme::monochrome();
    MemoryFramebuffer surface(200, 40);

    // Action
    FramebufferPainter(surface, shaded).label(10, 10, "Cut", 'C', false, false);
    FramebufferPainter(surface, flat).label(60, 10, "Copy", 'C', true, true);
    FramebufferPainter(surface, flat).label(120, 10, "Paste", 'P', false, false);

    // Assert
    ASSERT_EQ(4u, surface.getTexts().size());
    EXPECT_EQ(11, surface.getTexts()[0].x);
    EXPECT_EQ(11, surface.getTexts()[0].y);
    EXPECT_EQ(shaded.getLight(), surface.getTexts()[0].color);
    EXPECT_EQ(10, surface.getTexts()[1].x);
    EXPECT_EQ(shaded.getDisabledText(), surface.getTexts()[1].color);
    EXPECT_EQ(flat.getArmedText(), surface.getTexts()[2].color);
    EXPECT_EQ(flat.getDisabledText(), surface.getTexts()[3].color);
    // Only the enabled label shows its mnemonic
    EXPECT_EQ(7, surface.count(60, 24, 8, 1, flat.getArmedText()));
    EXPECT_EQ(200 - 7, surface.count(0, 24, 200, 1, BACKGROUND));
}

TEST(FramebufferPainterTest, given_bothThemes_when_drawingACascadeArrow_then_pointsToTheRight) {
    // 1. Arrange
    const FramebufferTheme shaded = FramebufferTheme::decwindows(2);
    const FramebufferTheme flat = FramebufferTheme::monochrome();
    MemoryFramebuffer surface(80, 40);

    // Action
    FramebufferPainter(surface, flat).cascadeArrow(10, 10, 9, true);
    FramebufferPainter(surface, flat).cascadeArrow(30, 10, 9, false);
    FramebufferPainter(surface, shaded).cascadeArrow(50, 10, 9, true);

    // Assert
    // The columns get shorter, 9, 7, 5, 3 and 1 pixels, around the middle row
    for (int column = 0; column < 5; column++) {
        EXPECT_EQ(9 - 2 * column, surface.count(10 + column, 10 + column, 1, 9 - 2 * column, flat.getArmedText()));
        EXPECT_EQ(9 - 2 * column, surface.count(30 + column, 10 + column, 1, 9 - 2 * column, flat.getText()));
        EXPECT_EQ(0, surface.count(50 + column, 10 + column, 1, 9 - 2 * column, BACKGROUND));
    }
    EXPECT_EQ(25, surface.count(0, 0, 80, 40, flat.getArmedText()));
    EXPECT_EQ(25, surface.count(0, 0, 80, 40, flat.getText()));
    // Light at the left, dark below
    EXPECT_EQ(9, surface.count(50, 10, 1, 9, shaded.getLight()));
    EXPECT_EQ(shaded.getOutline(), surface.nativePixel(54, 14));
    EXPECT_EQ(25 * 40, surface.count(55, 0, 25, 40, BACKGROUND));
}

TEST(FramebufferPainterTest, given_bothThemes_when_drawingToggles_then_theCheckedOnesAreFilled) {
    // 1. Arrange
    const FramebufferTheme shaded = FramebufferTheme::decwindows(2);
    const FramebufferTheme flat = FramebufferTheme::monochrome();
    MemoryFramebuffer surface(100, 40);

    // Action
    FramebufferPainter(surface, shaded).toggle(0, 0, 10, true);
    FramebufferPainter(surface, shaded).toggle(20, 0, 10, false);
    FramebufferPainter(surface, flat).toggle(40, 0, 10, true);
    FramebufferPainter(surface, flat).toggle(60, 0, 10, false);

    // Assert
    EXPECT_EQ(shaded.getShadow(), surface.nativePixel(5, 5));
    EXPECT_EQ(shaded.getShadow(), surface.nativePixel(0, 0));
    EXPECT_EQ(shaded.getLight(), surface.nativePixel(9, 9));
    EXPECT_EQ(shaded.getFace(), surface.nativePixel(25, 5));
    EXPECT_EQ(shaded.getLight(), surface.nativePixel(20, 0));
    EXPECT_EQ(36 + 36, surface.count(40, 0, 10, 10, flat.getText()));
    EXPECT_EQ(36, surface.count(60, 0, 10, 10, flat.getOutline()));
    EXPECT_EQ(64, surface.count(60, 0, 10, 10, BACKGROUND));
}

TEST(FramebufferWindowFrameTest, given_aFrame_when_drawingIt_then_theClientAreaIsNotTouched) {
    // 1. Arrange
    const FramebufferTheme themes[] = {FramebufferTheme::decwindows(2), FramebufferTheme::monochrome()};
    for (int i = 0; i < 2; i++) {
        const FramebufferTheme &theme = themes[i];
        const int border = 2 * theme.getShadowThickness() + 2;
        const int title = 16 + 2 * theme.getShadowThickness() + 4;
        MemoryFramebuffer surface(400, 300);
        FramebufferWindowFrame frame;

        // Action
        frame.layout(surface, theme, 20, 30, 300, 200);
        frame.draw(surface, theme, "Vitral", true);

        // Assert
        EXPECT_EQ(20 + border, frame.clientX());
        EXPECT_EQ(30 + border + title, frame.clientY());
        EXPECT_EQ(300 - 2 * border, frame.clientWidth());
        EXPECT_EQ(200 - 2 * border - title, frame.clientHeight());
        const int client = frame.clientWidth() * frame.clientHeight();
        EXPECT_EQ(client, surface.count(frame.clientX(), frame.clientY(), frame.clientWidth(), frame.clientHeight(),
                                        BACKGROUND));
        EXPECT_EQ(400 * 300 - 300 * 200 + client, surface.count(0, 0, 400, 300, BACKGROUND));
        // The title in the middle of its bar, which has two buttons at its right and one at its left
        const MemoryFramebuffer::DrawnText *text = surface.find("Vitral");
        ASSERT_NE(nullptr, text);
        const int barLeft = 20 + border + title;
        const int barRight = 20 + 300 - border - 2 * title;
        EXPECT_NEAR((barLeft + barRight) / 2.0, text->x + 6 * 8 / 2.0, 1.0);
        EXPECT_EQ(0, surface.getNesting());
    }
}

TEST(FramebufferWindowFrameTest, given_activeAndInactiveFrames_when_drawingThem_then_theirFacesAreDifferent) {
    // 1. Arrange
    const FramebufferTheme theme = FramebufferTheme::decwindows(2);
    MemoryFramebuffer surface(400, 300);
    FramebufferWindowFrame frame;
    frame.layout(surface, theme, 0, 0, 300, 200);

    // Action / Assert
    frame.draw(surface, theme, "A", true);
    EXPECT_EQ(theme.getActiveFace(), surface.nativePixel(100, 3));
    frame.draw(surface, theme, "A", false);
    EXPECT_EQ(theme.getFace(), surface.nativePixel(100, 3));
    EXPECT_EQ(0, surface.count(0, 0, 300, 30, theme.getActiveFace()));
}

TEST(FramebufferWindowFrameTest, given_narrowFrames_when_drawingThem_then_theTitleIsCutOrLeftOut) {
    // 1. Arrange
    const FramebufferTheme theme = FramebufferTheme::decwindows(2);
    const std::string title = "A title that is much longer than its window";
    MemoryFramebuffer surface(400, 300);
    FramebufferWindowFrame narrow;
    FramebufferWindowFrame narrower;

    // Action
    // The bar has room for the buttons (24 pixels each one) and 40 more, or for less than a character
    narrow.layout(surface, theme, 10, 10, 2 * 6 + 3 * 24 + 40, 100);
    narrow.draw(surface, theme, title.c_str(), true);
    const size_t drawn = surface.getTexts().size();
    narrower.layout(surface, theme, 200, 10, 2 * 6 + 3 * 24 + 7, 100);
    narrower.draw(surface, theme, "Hidden", true);

    // Assert
    ASSERT_EQ(1u, drawn);
    // From its beginning, inside the title bar
    EXPECT_EQ(10 + 6 + 24 + 3, surface.getTexts()[0].x);
    EXPECT_EQ(0, surface.count(10 + 6 + 24 + 40, 10, 48, 30, theme.getText()));
    EXPECT_EQ(1u, surface.getTexts().size());
    EXPECT_EQ(0, surface.getNesting());
}
