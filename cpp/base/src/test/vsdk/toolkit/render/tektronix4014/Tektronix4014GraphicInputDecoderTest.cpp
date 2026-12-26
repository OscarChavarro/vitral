#include <gtest/gtest.h>

#include "vsdk/toolkit/render/tektronix4014/Tektronix4014GraphicInputDecoder.h"

namespace {

typedef Tektronix4014GraphicInputExpectation Expectation;

/// @return the number of reports completed by the bytes
int feedAll(Tektronix4014GraphicInputDecoder& decoder, const char* bytes, int length)
{
    int reports = 0;
    for ( int i = 0; i < length; i++ ) {
        if ( decoder.feed(static_cast<unsigned char>(bytes[i])) ) {
            reports++;
        }
    }
    return reports;
}

}

TEST(Tektronix4014GraphicInputDecoderTest, given_recordedButtons_when_decoded_then_giveButtonAndPosition)
{
    // Arrange
    Tektronix4014GraphicInputDecoder decoder;

    // Action and assert
    decoder.expect(Expectation::GRAPHIC_INPUT);
    ASSERT_EQ(feedAll(decoder, "\xec" "(2/6", 5), 1);
    EXPECT_EQ(decoder.getReport().getButton(), Tektronix4014PointerButton::LEFT);
    EXPECT_FALSE(decoder.getReport().hasKey());
    EXPECT_FALSE(decoder.getReport().isShiftDown());
    EXPECT_EQ(decoder.getReport().getX(), 1096);
    EXPECT_EQ(decoder.getReport().getY(), 2008);
    EXPECT_EQ(decoder.getExpectation(), Expectation::NOTHING);

    decoder.expect(Expectation::GRAPHIC_INPUT);
    ASSERT_EQ(feedAll(decoder, "\xf2,<4 ", 5), 1);
    EXPECT_EQ(decoder.getReport().getButton(), Tektronix4014PointerButton::RIGHT);
    EXPECT_EQ(decoder.getReport().getX(), 1648);
    EXPECT_EQ(decoder.getReport().getY(), 2560);

    decoder.expect(Expectation::GRAPHIC_INPUT);
    ASSERT_EQ(feedAll(decoder, "\xcd,<4 ", 5), 1);
    EXPECT_EQ(decoder.getReport().getButton(), Tektronix4014PointerButton::MIDDLE);
    EXPECT_TRUE(decoder.getReport().isShiftDown());
}

TEST(Tektronix4014GraphicInputDecoderTest, given_keys_when_decoded_then_giveTheirCode)
{
    // Arrange
    Tektronix4014GraphicInputDecoder decoder;
    const char keys[] = { 'd', '1', ' ', '\r', '\x1b', 'l' };

    for ( char key : keys ) {
        // Action
        decoder.expect(Expectation::GRAPHIC_INPUT);
        int reports = feedAll(decoder, &key, 1) + feedAll(decoder, "/5+8", 4);

        // Assert
        ASSERT_EQ(reports, 1);
        EXPECT_EQ(decoder.getReport().getKeyCode(), key);
        EXPECT_EQ(decoder.getReport().getButton(), Tektronix4014PointerButton::NONE);
        EXPECT_EQ(decoder.getReport().getX(), 2004);
        EXPECT_EQ(decoder.getReport().getY(), 1504);
    }
}

TEST(Tektronix4014GraphicInputDecoderTest, given_positionRequests_when_decoded_then_giveOnlyThePosition)
{
    // Arrange
    Tektronix4014GraphicInputDecoder decoder;

    // Action and assert: with the graphic input mode active
    decoder.expect(Expectation::CROSSHAIR_POSITION);
    ASSERT_EQ(feedAll(decoder, "1'++", 4), 1);
    EXPECT_FALSE(decoder.getReport().hasKey());
    EXPECT_EQ(decoder.getReport().getButton(), Tektronix4014PointerButton::NONE);
    EXPECT_EQ(decoder.getReport().getX(), 2204);
    EXPECT_EQ(decoder.getReport().getY(), 1452);

    // Out of it: the beam of a 4014 at (3500, 500)
    decoder.expect(Expectation::STATUS_AND_POSITION);
    ASSERT_EQ(feedAll(decoder, "4;+#=", 5), 1);
    EXPECT_FALSE(decoder.getReport().hasKey());
    EXPECT_EQ(decoder.getStatus(), '4');
    EXPECT_EQ(decoder.getReport().getX(), 3500);
    EXPECT_EQ(decoder.getReport().getY(), 500);
}

TEST(Tektronix4014GraphicInputDecoderTest, given_buttonBeforeTheRequestOfPosition_when_decoded_then_isNotLost)
{
    // Arrange
    Tektronix4014GraphicInputDecoder decoder;
    decoder.expect(Expectation::CROSSHAIR_POSITION);

    // Action: the report of the button, and then the answer out of the mode
    int reports = feedAll(decoder, "\xec" "(2/6" "4;+#=", 10);

    // Assert
    ASSERT_EQ(reports, 1);
    EXPECT_EQ(decoder.getReport().getButton(), Tektronix4014PointerButton::LEFT);
    EXPECT_EQ(decoder.getReport().getX(), 1096);
}

TEST(Tektronix4014GraphicInputDecoderTest, given_terminators_when_decoded_then_areIgnored)
{
    // Arrange
    Tektronix4014GraphicInputDecoder decoder;

    // Action and assert: before the next request, without configuration
    decoder.expect(Expectation::GRAPHIC_INPUT);
    EXPECT_EQ(feedAll(decoder, "a(2/6\r\x04", 7), 1);
    EXPECT_FALSE(decoder.hasPartialReport());

    // After the next request, with the length known
    decoder.setTerminatorLength(2);
    decoder.expect(Expectation::GRAPHIC_INPUT);
    EXPECT_EQ(feedAll(decoder, "a(2/6", 5), 1);
    decoder.expect(Expectation::GRAPHIC_INPUT);
    EXPECT_EQ(feedAll(decoder, "\r\x04", 2), 0);
    EXPECT_FALSE(decoder.hasPartialReport());
    EXPECT_EQ(feedAll(decoder, "1(2/6", 5), 1);
    EXPECT_EQ(decoder.getReport().getKeyCode(), '1');

    // A terminal that sends less than expected
    decoder.expect(Expectation::GRAPHIC_INPUT);
    EXPECT_EQ(feedAll(decoder, "\r2(2/6", 6), 1);
    EXPECT_EQ(decoder.getReport().getKeyCode(), '2');
}

TEST(Tektronix4014GraphicInputDecoderTest, given_garbage_when_decoded_then_resynchronizesWithTheNextReport)
{
    // Arrange
    Tektronix4014GraphicInputDecoder decoder;

    // Action and assert: nothing requested
    EXPECT_EQ(feedAll(decoder, "\xec" "(2/6", 5), 0);

    // An arrow key without position, and an incomplete report
    decoder.expect(Expectation::GRAPHIC_INPUT);
    EXPECT_EQ(feedAll(decoder, "\x1b[Dz(2e/5+8", 11), 1);
    EXPECT_EQ(decoder.getReport().getKeyCode(), 'e');
    EXPECT_EQ(decoder.getReport().getX(), 2004);

    // A key of two bytes in UTF-8, with the position between them
    decoder.expect(Expectation::GRAPHIC_INPUT);
    EXPECT_EQ(feedAll(decoder, "\xc3/5+8\xa9", 6), 1);
    EXPECT_FALSE(decoder.getReport().hasKey());
    EXPECT_EQ(decoder.getReport().getButton(), Tektronix4014PointerButton::NONE);

    // Values that are not bytes, as the end of a stream
    decoder.expect(Expectation::GRAPHIC_INPUT);
    EXPECT_FALSE(decoder.feed(-1));
    EXPECT_FALSE(decoder.feed(256));
    EXPECT_FALSE(decoder.hasPartialReport());

    // Status answers skip what can not be a status
    decoder.expect(Expectation::STATUS_AND_POSITION);
    EXPECT_EQ(feedAll(decoder, "ab\r4;+#=", 8), 1);
    EXPECT_EQ(decoder.getReport().getX(), 3500);
}

TEST(Tektronix4014GraphicInputDecoderTest, given_partialReport_when_expectingAgain_then_isDiscarded)
{
    // Arrange
    Tektronix4014GraphicInputDecoder decoder;
    decoder.expect(Expectation::GRAPHIC_INPUT);
    feedAll(decoder, "a(2", 3);
    ASSERT_TRUE(decoder.hasPartialReport());

    // Action
    decoder.expect(Expectation::GRAPHIC_INPUT);

    // Assert
    EXPECT_FALSE(decoder.hasPartialReport());
    EXPECT_EQ(feedAll(decoder, "b(2/6", 5), 1);
    EXPECT_EQ(decoder.getReport().getKeyCode(), 'b');
}
