#include <gtest/gtest.h>

#include "java/io/ByteArrayOutputStream.h"
#include "java/util/ArrayList.txx"
#include "java/util/Random.h"
#include "vsdk/toolkit/render/tektronix4014/Tektronix4014Encoder.h"
#include "vsdk/toolkit/render/tektronix4014/Tektronix4014ScopeMapping.h"
#include "vsdk/toolkit/render/tektronix4014/Tektronix4014StreamParser.h"

namespace {

/// Checks the bytes of the stream, and removes them
void expectBytes(java::ByteArrayOutputStream& stream, const unsigned char* expected, int length)
{
    ASSERT_EQ(stream.size(), length);
    for ( int i = 0; i < length; i++ ) {
        EXPECT_EQ(static_cast<int>(stream.toByteArray()[i]), static_cast<int>(expected[i])) << "byte " << i;
    }
    stream.reset();
}

void drain(java::ByteArrayOutputStream& stream, Tektronix4014StreamParser& parser)
{
    parser.parse(stream.toByteArray(), stream.size());
    stream.reset();
}

void expectSegment(const Tektronix4014Segment& segment, int x0, int y0, int x1, int y1)
{
    EXPECT_EQ(segment.getStartX(), x0);
    EXPECT_EQ(segment.getStartY(), y0);
    EXPECT_EQ(segment.getEndX(), x1);
    EXPECT_EQ(segment.getEndY(), y1);
}

/// Random lines, texts and erases must come back as they were
void checkRoundTrip(bool use12Bits, long seed)
{
    java::ByteArrayOutputStream stream;
    Tektronix4014Encoder encoder(&stream, use12Bits);
    Tektronix4014StreamParser parser;
    java::Random random(seed);
    const int step = use12Bits ? 1 : 4;

    for ( int polyline = 0; polyline < 5000; polyline++ ) {
        int points[2 * 12];
        int n = 2 + random.nextInt(11);
        // Small ranges repeat address bytes, large ones change them all
        int range = 1 << (2 + random.nextInt(10));
        int x = random.nextInt(Tektronix4014ScopeMapping::PAGE_WIDTH / step);
        int y = random.nextInt(Tektronix4014ScopeMapping::PAGE_HEIGHT / step);
        for ( int i = 0; i < n; i++ ) {
            points[2 * i] = x * step;
            points[2 * i + 1] = y * step;
            int nextX = x + random.nextInt(2 * range) - range;
            int nextY = y + random.nextInt(2 * range) - range;
            if ( nextX >= 0 && nextX < Tektronix4014ScopeMapping::PAGE_WIDTH / step && random.nextInt(4) != 0 ) {
                x = nextX;
            }
            if ( nextY >= 0 && nextY < Tektronix4014ScopeMapping::PAGE_HEIGHT / step && random.nextInt(4) != 0 ) {
                y = nextY;
            }
        }

        // What happens between polylines must not break the omission of bytes
        Tektronix4014LineType type = static_cast<Tektronix4014LineType>(random.nextInt(5));
        encoder.setLineType(type);
        switch ( random.nextInt(8) ) {
          case 0: encoder.erasePage(); break;
          case 1: encoder.drawText(points[0], points[1], "Text"); break;
          case 2: encoder.requestGraphicInput(); break;
          case 3: encoder.requestPosition(); break;
          default: break;
        }
        drain(stream, parser);

        long before = parser.getSegments().size();
        encoder.drawPolyline(points, n);
        drain(stream, parser);

        const java::ArrayList<Tektronix4014Segment>& segments = parser.getSegments();
        long index = before;
        for ( int i = 0; i + 1 < n; i++ ) {
            const int* p = points + 2 * i;
            if ( p[0] == p[2] && p[1] == p[3] ) {
                // A point: only drawn if the beam was not there
                if ( index < segments.size() && segments.get(index).getStartX() == segments.get(index).getEndX() &&
                     segments.get(index).getStartY() == segments.get(index).getEndY() ) {
                    index++;
                }
                continue;
            }
            ASSERT_LT(index, segments.size());
            expectSegment(segments.get(index), p[0], p[1], p[2], p[3]);
            EXPECT_EQ(segments.get(index).getLineType(), type);
            index++;
        }
        ASSERT_EQ(index, segments.size());
        ASSERT_FALSE(::testing::Test::HasFailure()) << "polyline " << polyline;
    }
    EXPECT_EQ(parser.getNumberOfInvalidBytes(), 0);
}

}

TEST(Tektronix4014EncoderTest, given_newEncoder_when_drawingChain_then_onlyChangedAddressBytesAreSent)
{
    // Arrange
    java::ByteArrayOutputStream stream;
    Tektronix4014Encoder encoder(&stream);

    // Action and assert: first line, with the line type and all the bytes
    encoder.drawLine(500, 200, 503, 200);
    const unsigned char first[] = { 0x1B, 0x60, 0x1D, 0x21, 0x60, 0x72, 0x23, 0x5D,
                                    // Extra bits changed: low Y repeated
                                    0x63, 0x72, 0x5D };
    expectBytes(stream, first, sizeof(first));

    // Low Y changed
    encoder.drawLine(503, 200, 503, 204);
    const unsigned char second[] = { 0x73, 0x5D };
    expectBytes(stream, second, sizeof(second));

    // Extra bits and high X changed
    encoder.drawLine(503, 204, 640, 204);
    const unsigned char third[] = { 0x60, 0x73, 0x25, 0x40 };
    expectBytes(stream, third, sizeof(third));

    // Only high Y changed
    encoder.drawLine(640, 204, 640, 332);
    const unsigned char fourth[] = { 0x22, 0x40 };
    expectBytes(stream, fourth, sizeof(fourth));

    // Only high X changed: low Y repeated
    encoder.drawLine(640, 332, 768, 332);
    const unsigned char fifth[] = { 0x73, 0x26, 0x40 };
    expectBytes(stream, fifth, sizeof(fifth));

    // Another start: GS and the bytes that changed
    encoder.drawLine(772, 332, 768, 332);
    const unsigned char sixth[] = { 0x1D, 0x41, 0x40 };
    expectBytes(stream, sixth, sizeof(sixth));
}

TEST(Tektronix4014EncoderTest, given_10BitAddresses_when_drawing_then_roundsAndSendsNoExtraBits)
{
    // Arrange
    java::ByteArrayOutputStream stream;
    Tektronix4014Encoder encoder(&stream, false);

    // Action
    encoder.drawLine(499, 201, 4095, 3119);

    // Assert: (500, 200) and (4092, 3116)
    const unsigned char expected[] = { 0x1B, 0x60, 0x1D, 0x21, 0x72, 0x23, 0x5D, 0x38, 0x6B, 0x3F, 0x5F };
    expectBytes(stream, expected, sizeof(expected));
}

TEST(Tektronix4014EncoderTest, given_controlOperations_when_called_then_writeTheirSequences)
{
    // Arrange
    java::ByteArrayOutputStream stream;
    Tektronix4014Encoder encoder(&stream);

    // Action
    encoder.enterTekMode();
    encoder.erasePage();
    encoder.requestGraphicInput();
    encoder.requestPosition();
    encoder.leaveTekMode();
    encoder.flush();

    // Assert
    const unsigned char expected[] = { 0x1B, '[', '?', '3', '8', 'h', 0x1B, 0x0C, 0x1B, 0x1A, 0x1B, 0x05, 0x1B, 0x03 };
    expectBytes(stream, expected, sizeof(expected));
}

TEST(Tektronix4014EncoderTest, given_pendingGraphicInput_when_leaving_then_endsItFirst)
{
    // Arrange
    java::ByteArrayOutputStream stream;
    Tektronix4014Encoder encoder(&stream);
    encoder.requestGraphicInput();
    stream.reset();

    // Action
    encoder.leaveTekMode();

    // Assert
    const unsigned char expected[] = { 0x1F, 0x1B, 0x03 };
    expectBytes(stream, expected, sizeof(expected));
}

TEST(Tektronix4014EncoderTest, given_pendingGraphicInput_when_somethingIsDrawn_then_hasToBeRequestedAgain)
{
    // Arrange
    java::ByteArrayOutputStream stream;
    Tektronix4014Encoder encoder(&stream);

    // Action and assert
    EXPECT_FALSE(encoder.isGraphicInputRequested());
    encoder.requestGraphicInput();
    EXPECT_TRUE(encoder.isGraphicInputRequested());
    encoder.drawLine(-10, -10, -5, -5);
    EXPECT_TRUE(encoder.isGraphicInputRequested());
    encoder.drawLine(0, 0, 10, 10);
    EXPECT_FALSE(encoder.isGraphicInputRequested());
    encoder.requestGraphicInput();
    encoder.graphicInputReceived();
    EXPECT_FALSE(encoder.isGraphicInputRequested());
}

TEST(Tektronix4014EncoderTest, given_lineTypes_when_drawing_then_areSentOnceAndBeginAnotherChain)
{
    // Arrange
    java::ByteArrayOutputStream stream;
    Tektronix4014Encoder encoder(&stream);
    encoder.setLineType(Tektronix4014LineType::LONG_DASH);
    encoder.drawLine(0, 0, 4, 0);
    stream.reset();

    // Action
    encoder.drawLine(4, 0, 8, 0);
    encoder.setLineType(Tektronix4014LineType::DOTTED);
    encoder.drawLine(8, 0, 12, 0);

    // Assert
    const unsigned char expected[] = { 0x42, 0x1B, 'a', 0x1D, 0x42, 0x43 };
    expectBytes(stream, expected, sizeof(expected));
}

TEST(Tektronix4014EncoderTest, given_text_when_written_then_isInAlphaModeWithItsSize)
{
    // Arrange
    java::ByteArrayOutputStream stream;
    Tektronix4014Encoder encoder(&stream);
    encoder.setCharacterSize(Tektronix4014CharacterSize::TINY);

    // Action
    encoder.drawText(500, 200, "A\tb");

    // Assert
    const unsigned char expected[] = { 0x1B, ';', 0x1D, 0x21, 0x60, 0x72, 0x23, 0x5D, 0x1F, 'A', ' ', 'b' };
    expectBytes(stream, expected, sizeof(expected));

    // After the text the terminal has other address bytes
    encoder.drawText(500, 200, "C");
    const unsigned char next[] = { 0x1D, 0x21, 0x60, 0x72, 0x23, 0x5D, 0x1F, 'C' };
    expectBytes(stream, next, sizeof(next));
}

TEST(Tektronix4014EncoderTest, given_textBeyondTheRightSide_when_written_then_isCut)
{
    // Arrange
    java::ByteArrayOutputStream stream;
    Tektronix4014Encoder encoder(&stream);
    Tektronix4014StreamParser parser;

    // Action: room for two characters of 56 units
    encoder.drawText(4096 - 2 * 56, 100, "ABCDEF");
    encoder.drawText(4090, 100, "X");
    encoder.drawText(100, 3120, "X");
    encoder.drawText(100, 100, "");
    drain(stream, parser);

    // Assert
    ASSERT_EQ(parser.getTexts().size(), 1);
    EXPECT_TRUE(parser.getTexts().get(0).getText().equals("AB"));
}

TEST(Tektronix4014EncoderTest, given_linesAcrossTheBorder_when_drawn_then_areClippedToThePage)
{
    // Arrange
    java::ByteArrayOutputStream stream;
    Tektronix4014Encoder encoder(&stream);
    Tektronix4014StreamParser parser;

    // Action
    encoder.drawLine(-100, 50, 5000, 50);
    encoder.drawLine(50, 4000, 50, -4000);
    encoder.drawLine(-100, -100, 100, 100);
    encoder.drawLine(-10, 0, -10, 3000);
    encoder.drawLine(0, 3120, 4095, 3120);
    drain(stream, parser);

    // Assert
    ASSERT_EQ(parser.getSegments().size(), 3);
    expectSegment(parser.getSegments().get(0), 0, 50, 4095, 50);
    expectSegment(parser.getSegments().get(1), 50, 3119, 50, 0);
    expectSegment(parser.getSegments().get(2), 0, 0, 100, 100);
}

TEST(Tektronix4014EncoderTest, given_points_when_drawn_then_eachOneIsLitOnce)
{
    // Arrange
    java::ByteArrayOutputStream stream;
    Tektronix4014Encoder encoder(&stream);
    Tektronix4014StreamParser parser;
    const int point[] = { 70, 80 };

    // Action
    encoder.drawPolyline(point, 0);
    encoder.drawPolyline(point, 1);
    encoder.drawPolyline(point, 1);
    drain(stream, parser);

    // Assert
    ASSERT_EQ(parser.getSegments().size(), 1);
    expectSegment(parser.getSegments().get(0), 70, 80, 70, 80);
}

TEST(Tektronix4014EncoderTest, given_randomPolylines_when_encodedWith12Bits_then_areDecodedEqual)
{
    checkRoundTrip(true, 4014);
}

TEST(Tektronix4014EncoderTest, given_randomPolylines_when_encodedWith10Bits_then_areDecodedEqual)
{
    checkRoundTrip(false, 4010);
}
