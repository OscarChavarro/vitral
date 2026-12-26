#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/tektronix4014/Tektronix4014StreamParser.h"

TEST(Tektronix4014StreamParserTest, given_handMadeStream_when_parsed_then_givesSegmentsAndTexts)
{
    // Arrange: a dotted line from (500, 200) to (503, 200), then a tiny text at (640, 332)
    const unsigned char stream[] = { 0x1B, '[', '?', '3', '8', 'h', 0x1B, 0x0C, 0x1B, 'a',
                                     0x1D, 0x21, 0x60, 0x72, 0x23, 0x5D, 0x63, 0x72, 0x5D,
                                     0x1B, ';', 0x1D, 0x22, 0x60, 0x73, 0x25, 0x40, 0x1F, 'H', 'i' };
    Tektronix4014StreamParser parser;

    // Action
    parser.parse(stream, sizeof(stream));

    // Assert
    EXPECT_TRUE(parser.isTekMode());
    EXPECT_EQ(parser.getNumberOfErases(), 1);
    ASSERT_EQ(parser.getSegments().size(), 1);
    EXPECT_EQ(parser.getSegments().get(0).getStartX(), 500);
    EXPECT_EQ(parser.getSegments().get(0).getStartY(), 200);
    EXPECT_EQ(parser.getSegments().get(0).getEndX(), 503);
    EXPECT_EQ(parser.getSegments().get(0).getEndY(), 200);
    EXPECT_EQ(parser.getSegments().get(0).getLineType(), Tektronix4014LineType::DOTTED);
    ASSERT_EQ(parser.getTexts().size(), 1);
    EXPECT_EQ(parser.getTexts().get(0).getX(), 640);
    EXPECT_EQ(parser.getTexts().get(0).getY(), 332);
    EXPECT_EQ(parser.getTexts().get(0).getSize(), Tektronix4014CharacterSize::TINY);
    EXPECT_TRUE(parser.getTexts().get(0).getText().equals("Hi"));
    EXPECT_EQ(parser.getNumberOfInvalidBytes(), 0);
}

TEST(Tektronix4014StreamParserTest, given_storedLines_when_thePageIsErased_then_nothingRemains)
{
    // Arrange
    const unsigned char stream[] = { 0x1D, 0x21, 0x60, 0x72, 0x23, 0x5D, 0x40, 0x1F, 'A' };
    const unsigned char erase[] = { 0x1B, 0x0C };
    Tektronix4014StreamParser parser;
    parser.parse(stream, sizeof(stream));
    ASSERT_EQ(parser.getSegments().size(), 1);

    // Action
    parser.parse(erase, sizeof(erase));

    // Assert
    EXPECT_TRUE(parser.getSegments().isEmpty());
    EXPECT_TRUE(parser.getTexts().isEmpty());
}

TEST(Tektronix4014StreamParserTest, given_unknownBytes_when_parsed_then_areCounted)
{
    // Arrange: a control, an escape sequence, a control sequence and a byte with 8 bits
    const unsigned char stream[] = { 0x01, 0x1B, 'Z', 0x1B, '[', 'x', 0xE9 };
    Tektronix4014StreamParser parser;

    // Action
    parser.parse(stream, sizeof(stream));

    // Assert
    EXPECT_EQ(parser.getNumberOfInvalidBytes(), 4);
}
