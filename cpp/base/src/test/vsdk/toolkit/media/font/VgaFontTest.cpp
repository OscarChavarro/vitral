#include <gtest/gtest.h>

#include "java/lang/IllegalArgumentException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/font/VgaFont.h"

namespace {

/// The row `y` of the glyph `c` is the byte `c + y`
java::ArrayList<unsigned char>
numberedRows(int count, int glyphHeight) {
    java::ArrayList<unsigned char> rows;
    for ( int i = 0; i < count; i++ ) {
        rows.add(static_cast<unsigned char>(i / glyphHeight + i % glyphHeight));
    }
    return rows;
}

}

TEST(VgaFontTest, given_rows_when_read_then_theLeftPixelIsTheHighestBit) {
    // 1. Arrange
    const VgaFont font(numberedRows(256 * 8, 8), 8);

    // Action / Assert
    EXPECT_EQ(font.getGlyphHeight(), 8);
    EXPECT_EQ(font.getRow(0, 0), 0);
    EXPECT_EQ(font.getRow(65, 7), 72);
    EXPECT_EQ(font.getRow(255, 0), 255);
    // 129 = 10000001b
    EXPECT_TRUE(font.isSet(129, 0, 0));
    EXPECT_FALSE(font.isSet(129, 1, 0));
    EXPECT_FALSE(font.isSet(129, 6, 0));
    EXPECT_TRUE(font.isSet(129, 7, 0));
}

TEST(VgaFontTest, given_wrongNumberOfRows_when_created_then_itIsRejected) {
    // Action / Assert
    EXPECT_THROW(VgaFont(numberedRows(256 * 8 - 1, 8), 8), java::IllegalArgumentException);
    EXPECT_THROW(VgaFont(numberedRows(256 * 8, 8), 16), java::IllegalArgumentException);
    EXPECT_THROW(VgaFont(numberedRows(0, 8), 0), java::IllegalArgumentException);
}
