#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/image/VgaFontPersistence.h"
#include "vsdk/toolkit/media/font/VgaFont.h"

/*
C++ counterpart of Java's `VgaFontPersistenceTest`: the fonts of the VGA in
the raw format of its BIOS.
*/

/// A font of 256 glyphs of height rows, all empty but the row y of 'A', with its left and right pixels
static ArrayList<unsigned char> fontOf(long height, long y)
{
    ArrayList<unsigned char> rows;
    long i;

    for ( i = 0; i < VgaFont::GLYPHS * height; i++ ) {
        rows.add(0);
    }
    rows.get('A' * height + y) = 0x81;
    return rows;
}

/// The font of the bytes, or NULL (C++ port note: the IOException of Java)
static VgaFont* read(const ArrayList<unsigned char>& bytes)
{
    static const unsigned char none = 0;
    const unsigned char* data = bytes.size() > 0 ? &bytes.get(0) : &none;
    FilePersistenceElement* in = FilePersistenceElement::ofBytes(data, (int)bytes.size());
    String problem;
    VgaFont* font = VgaFontPersistence::importFont(*in, (long)bytes.size(), &problem);
    delete in;
    if ( font == NULL ) {
        EXPECT_FALSE(problem.isEmpty());
    }
    return font;
}

TEST(VgaFontPersistenceTest, given_fontOf16Rows_when_read_then_itsGlyphs)
{
    // Arrange
    const ArrayList<unsigned char> rows = fontOf(16, 5);

    // Action
    VgaFont* font = read(rows);

    // Assert
    ASSERT_TRUE(font != NULL);
    EXPECT_EQ(font->getGlyphHeight(), 16);
    EXPECT_EQ(font->getRow('A', 5), 0x81);
    EXPECT_TRUE(font->isSet('A', 0, 5));
    EXPECT_TRUE(font->isSet('A', 7, 5));
    EXPECT_FALSE(font->isSet('A', 1, 5));
    EXPECT_FALSE(font->isSet('A', 0, 4));
    EXPECT_FALSE(font->isSet('B', 0, 5));
    delete font;
}

TEST(VgaFontPersistenceTest, given_lengthThatIsNotAFont_when_read_then_fails)
{
    // Arrange
    ArrayList<unsigned char> rows = fontOf(16, 0);
    const ArrayList<unsigned char> empty;
    rows.add(0);

    // Action and assert
    EXPECT_TRUE(read(rows) == NULL);
    EXPECT_TRUE(read(empty) == NULL);
}

VITRAL_TEST_MAIN()
