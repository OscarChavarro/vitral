#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>
#include <gtest/gtest.h>

#ifdef VITRAL_WITH_FREETYPE

#include "java/io/TemporaryFile.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/curve/ParametricCurve.h"
#include "vsdk/toolkit/io/geometry/Freetype2FontReader.h"

/*
Regression coverage for `Freetype2FontReader`, the C++ counterpart of Java's
`AwtFontReader`. The expected values are the exact bits Java produces with
AWT for the same font and character (cross-port glyph oracle of the boolean
pipeline port plan).
*/
namespace {

const char* const NOTO_SANS_LIGHT = VITRAL_REPOSITORY_ROOT "/etc/fonts/notoSansLight.ttf";

unsigned long long bitsOf(double value)
{
    unsigned long long bits;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

}

TEST(Freetype2FontReaderTest, GlyphAMatchesJavaAwtOutlineBits) {
    // 1. Arrange
    Freetype2FontReader reader;
    // Outer contour (corners), then the BREAK, then the inner contour, whose
    // first segments are quadratic (endpoint before control point)
    const unsigned long long outer[9][2] = {
        { 0x3fe1800000000000ULL, 0x0000000000000000ULL },
        { 0x3fdce66666666666ULL, 0x3fcf666666666666ULL },
        { 0x3fc4000000000000ULL, 0x3fcf666666666666ULL },
        { 0x3fae666666666666ULL, 0x0000000000000000ULL },
        { 0x0000000000000000ULL, 0x0000000000000000ULL },
        { 0x3fd2000000000000ULL, 0x3fe6f33333333333ULL },
        { 0x3fd5666666666666ULL, 0x3fe6f33333333333ULL },
        { 0x3fe3733333333333ULL, 0x0000000000000000ULL },
        { 0x3fe1800000000000ULL, 0x0000000000000000ULL }
    };

    // Action
    ParametricCurve* curve = reader.extractGlyph(NOTO_SANS_LIGHT, "A");

    // Assert
    ASSERT_NE((ParametricCurve*)0, curve);
    ASSERT_EQ(20, curve->getPointSize());
    for ( int i = 0; i < 9; i++ ) {
        EXPECT_EQ(ParametricCurve::CORNER, curve->getPointType(i));
        const java::ArrayList<Vector3Dd>& p = curve->getPointVector(i);
        ASSERT_EQ(1, p.size());
        EXPECT_EQ(outer[i][0], bitsOf(p.get(0).x())) << "point " << i;
        EXPECT_EQ(outer[i][1], bitsOf(p.get(0).y())) << "point " << i;
    }
    EXPECT_EQ(ParametricCurve::BREAK, curve->getPointType(9));
    EXPECT_EQ(ParametricCurve::QUAD, curve->getPointType(11));
    const java::ArrayList<Vector3Dd>& quad = curve->getPointVector(11);
    ASSERT_EQ(2, quad.size());
    EXPECT_EQ(0x3fd5000000000000ULL, bitsOf(quad.get(0).x()));
    EXPECT_EQ(0x3fe2a66666666666ULL, bitsOf(quad.get(0).y()));
    EXPECT_EQ(0x3fd5666666666666ULL, bitsOf(quad.get(1).x()));
    EXPECT_EQ(0x3fe219999999999aULL, bitsOf(quad.get(1).y()));
    delete curve;
}

TEST(Freetype2FontReaderTest, MissingFontFileGivesNull) {
    // 1. Arrange
    Freetype2FontReader reader;

    // Action
    ParametricCurve* glyph = reader.extractGlyph("/nonexistent/font.ttf", "A");

    // Assert
    EXPECT_EQ((ParametricCurve*)0, glyph);
}

namespace {

/// The cipher of the Type 1 fonts: `key` is 55665 for the private part and 4330 for the glyphs
std::string encryptType1(const std::string& text, unsigned short key)
{
    std::string encrypted;
    for ( char c : text ) {
        const unsigned char e = (unsigned char)((unsigned char)c ^ (key >> 8));
        key = (unsigned short)((e + key) * 52845 + 22719);
        encrypted.push_back((char)e);
    }
    return encrypted;
}

/// Numbers from -107 to 1131, as the glyphs of the Type 1 fonts encode them
std::string type1Numbers(std::initializer_list<int> values)
{
    std::string bytes;
    for ( int value : values ) {
        if ( value > 107 ) {
            bytes.push_back((char)(247 + (value - 108) / 256));
            bytes.push_back((char)((value - 108) % 256));
        }
        else if ( value < -107 ) {
            bytes.push_back((char)(251 + (-value - 108) / 256));
            bytes.push_back((char)((-value - 108) % 256));
        }
        else {
            bytes.push_back((char)(value + 139));
        }
    }
    return bytes;
}

/**
A Type 1 font, whose outlines are cubic, with one glyph, A: from (100, 0) a
curve of controls (100, 200) and (200, 300) to (400, 300), and a line to
(400, 0), in thousandths of the size of the font.
*/
std::string cubicFont()
{
    const std::string outline = type1Numbers({0, 600}) + "\x0d" +
        type1Numbers({100, 0}) + "\x15" +
        type1Numbers({0, 200, 100, 100, 200, 0}) + "\x08" +
        type1Numbers({0, -300}) + "\x05" + "\x09" + "\x0e";
    const std::string empty = type1Numbers({0, 600}) + "\x0d" + "\x0e";
    const std::string glyph = encryptType1("0000" + outline, 4330);
    const std::string notdef = encryptType1("0000" + empty, 4330);
    const std::string secret =
        "0000dup /Private 8 dict dup begin\n"
        "/RD {string currentfile exch readstring pop} executeonly def\n"
        "/ND {noaccess def} executeonly def\n"
        "/BlueValues [] def\n"
        "/lenIV 4 def\n"
        "2 index /CharStrings 2 dict dup begin\n"
        "/.notdef " + std::to_string(notdef.size()) + " RD " + notdef + " ND\n"
        "/A " + std::to_string(glyph.size()) + " RD " + glyph + " ND\n"
        "end\nend\nreadonly put\nnoaccess put\ndup/FontName get exch definefont pop\n"
        "mark currentfile closefile\n";
    return
        "%!PS-AdobeFont-1.0: VitralCubic 001.000\n"
        "11 dict begin\n"
        "/FontInfo 1 dict dup begin\n/FullName (VitralCubic) readonly def\nend readonly def\n"
        "/FontName /VitralCubic def\n"
        "/PaintType 0 def\n/FontType 1 def\n"
        "/FontMatrix [0.001 0 0 0.001 0 0] readonly def\n"
        "/Encoding StandardEncoding def\n"
        "/FontBBox {0 0 600 600} readonly def\n"
        "currentdict end\ncurrentfile eexec\n" + encryptType1(secret, 55665) +
        "\n" + std::string(64, '0') + "\ncleartomark\n";
}

int contoursOf(Freetype2FontReader& reader, const char* character)
{
    ParametricCurve* curve = reader.extractGlyph(NOTO_SANS_LIGHT, character);
    if ( curve == nullptr ) {
        return 0;
    }
    int contours = 1;
    for ( int i = 0; i < curve->getPointSize(); i++ ) {
        if ( curve->getPointType(i) == ParametricCurve::BREAK ) {
            contours++;
        }
    }
    delete curve;
    return contours;
}

void expectPoint(const Vector3Dd& actual, double x, double y)
{
    EXPECT_NEAR(x, actual.x(), 1e-9);
    EXPECT_NEAR(y, actual.y(), 1e-9);
}

}

TEST(Freetype2FontReaderTest, given_fontOfCubicOutlines_when_extractingAGlyph_then_givesBezierPointsWithBothControls)
{
    // 1. Arrange
    TemporaryFile file;
    const std::string font = cubicFont();
    file.write((const unsigned char*)font.data(), (int)font.size());
    Freetype2FontReader reader;

    // Action
    ParametricCurve* curve = reader.extractGlyph(file.name(), "A");

    // Assert: the control of the start goes with the point before the curve, and the one of the end with the curve
    ASSERT_NE((ParametricCurve*)0, curve);
    ASSERT_EQ(4, curve->getPointSize());
    const java::ArrayList<Vector3Dd> start = curve->getPointVector(0);
    ASSERT_EQ(3, start.size());
    expectPoint(start.get(0), 0.1, 0);
    expectPoint(start.get(2), 0.1, 0.2);
    EXPECT_EQ(ParametricCurve::BEZIER, curve->getPointType(1));
    const java::ArrayList<Vector3Dd> end = curve->getPointVector(1);
    ASSERT_EQ(2, end.size());
    expectPoint(end.get(0), 0.4, 0.3);
    expectPoint(end.get(1), 0.2, 0.3);
    EXPECT_EQ(ParametricCurve::CORNER, curve->getPointType(2));
    expectPoint(curve->getPointVector(2).get(0), 0.4, 0);
    EXPECT_EQ(ParametricCurve::CORNER, curve->getPointType(3));
    expectPoint(curve->getPointVector(3).get(0), 0.1, 0);
    delete curve;
}

TEST(Freetype2FontReaderTest, given_charactersOutOfAscii_when_extractingTheirGlyphs_then_decodesTheirUtf8Bytes)
{
    // 1. Arrange
    Freetype2FontReader reader;

    // Action / Assert: e, e with acute accent (2 bytes), i with diaeresis (2), the ellipsis of three dots (3 bytes)
    EXPECT_EQ(2, contoursOf(reader, "e"));
    EXPECT_EQ(3, contoursOf(reader, "\xc3\xa9"));
    EXPECT_EQ(3, contoursOf(reader, "\xc3\xaf"));
    EXPECT_EQ(3, contoursOf(reader, "\xe2\x80\xa6"));
    // An emoji (4 bytes), which the font has not: the box of the missing characters, as for U+FFFE
    EXPECT_EQ(contoursOf(reader, "\xef\xbf\xbe"), contoursOf(reader, "\xf0\x9f\x98\x80"));
    EXPECT_GT(contoursOf(reader, "\xf0\x9f\x98\x80"), 0);
}

TEST(Freetype2FontReaderTest, given_characterWithoutOutline_when_extractingItsGlyph_then_givesNull)
{
    // 1. Arrange
    Freetype2FontReader reader;

    // Action
    ParametricCurve* space = reader.extractGlyph(NOTO_SANS_LIGHT, " ");

    // Assert
    EXPECT_EQ((ParametricCurve*)0, space);
}

#endif
