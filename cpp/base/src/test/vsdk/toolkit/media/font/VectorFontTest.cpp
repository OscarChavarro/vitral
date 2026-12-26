#include <cstring>

#include <gtest/gtest.h>

#include "java/lang/String.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/media/font/VectorFont.h"

namespace {

void
expectLine(const Calligraphic2DBuffer &lines, int index, double x0, double y0, double x1, double y1) {
    double line[4];
    ASSERT_TRUE(lines.get2DLine(index, line[0], line[1], line[2], line[3]));
    EXPECT_NEAR(line[0], x0, 1e-12);
    EXPECT_NEAR(line[1], y0, 1e-12);
    EXPECT_NEAR(line[2], x1, 1e-12);
    EXPECT_NEAR(line[3], y1, 1e-12);
}

}

TEST(VectorFontTest, given_everyCharacter_when_read_then_visibleOnesHavePolylinesInsideTheGrid) {
    for ( int c = -128; c < 128; c++ ) {
        // Action
        const char *polylines = VectorFont::getPolylines(static_cast<char>(c));

        // Assert
        EXPECT_EQ(c > ' ' && c <= '~', polylines[0] != '\0') << c;
        int digits = 0;
        for ( const char *p = polylines; ; p++ ) {
            if ( *p == ' ' || *p == '\0' ) {
                // At least a line, and complete vertices
                EXPECT_TRUE(polylines[0] == '\0' || (digits >= 4 && digits % 2 == 0)) << c;
                digits = 0;
                if ( *p == '\0' ) {
                    break;
                }
                continue;
            }
            EXPECT_GE(*p, '0') << c;
            EXPECT_LE(*p - '0', digits % 2 == 0 ? VectorFont::WIDTH : VectorFont::HEIGHT) << c;
            digits++;
        }
    }
}

TEST(VectorFontTest, given_smallLetters_when_read_then_theyAreTheCapitals) {
    for ( char c = 'a'; c <= 'z'; c++ ) {
        EXPECT_STREQ(VectorFont::getPolylines(static_cast<char>(c - 'a' + 'A')), VectorFont::getPolylines(c));
    }
}

TEST(VectorFontTest, given_text_when_added_then_linesArePlacedAfterThoseOfTheBuffer) {
    // 1. Arrange
    Calligraphic2DBuffer lines;
    lines.add2DLine(7.0, 7.0, 8.0, 8.0);

    // Action: "L" is 060040, and "-" is 0343
    VectorFont::addText("L -", 10.0, 20.0, 12.0, lines);

    // Assert
    ASSERT_EQ(4, lines.getNumLines());
    expectLine(lines, 0, 7.0, 7.0, 8.0, 8.0);
    expectLine(lines, 1, 10.0, 32.0, 10.0, 20.0);
    expectLine(lines, 2, 10.0, 20.0, 18.0, 20.0);
    expectLine(lines, 3, 29.2, 26.0, 37.2, 26.0);
    EXPECT_NEAR(27.2, VectorFont::getTextWidth("L -", 12.0), 1e-12);
}

TEST(VectorFontTest, given_emptyText_when_used_then_thereIsNothing) {
    Calligraphic2DBuffer lines;
    VectorFont::addText("", 0.0, 0.0, 1.0, lines);
    EXPECT_EQ(0, lines.getNumLines());
    EXPECT_EQ(0.0, VectorFont::getTextWidth("", 1.0));
}
