#include <string>

#include <gtest/gtest.h>

#include "vsdk/toolkit/gui/window/WindowEvent.h"

/**
The text of an event has 31 bytes at most, as the one of SDL, and never a part of a character
*/
TEST(WindowEventTest, given_longTexts_when_makingAnEvent_then_areCutAtAWholeCharacter)
{
    // Arrange: a character of 2 bytes, of 3 and of 4
    const std::string accent = "\xC3\xA9";
    const std::string euro = "\xE2\x82\xAC";
    const std::string clef = "\xF0\x9D\x84\x9E";
    const std::string texts[][2] = {{"", ""},
                                    {accent, accent},
                                    {std::string(40, 'a'), std::string(31, 'a')},
                                    {std::string(30, 'a') + accent, std::string(30, 'a')},
                                    {std::string(29, 'a') + accent + "b", std::string(29, 'a') + accent},
                                    {std::string(29, 'a') + euro, std::string(29, 'a')},
                                    {std::string(28, 'a') + euro + "b", std::string(28, 'a') + euro},
                                    {std::string(28, 'a') + clef, std::string(28, 'a')},
                                    {std::string(27, 'a') + clef + "b", std::string(27, 'a') + clef}};
    for (const auto &c : texts)
    {
        // Action
        const WindowEvent event = WindowEvent::textInput(c[0].c_str());

        // Assert
        EXPECT_EQ(WindowEvent::TEXT_INPUT + 0, event.getType());
        EXPECT_EQ(c[1], event.getText());
    }
}

TEST(WindowEventTest, given_theEventsOfAJoystick_when_readingThem_then_haveTheirValues)
{
    // Action
    const WindowEvent axis = WindowEvent::joystick(WindowEvent::JOY_AXIS_MOTION, 2, 1, -32768);
    const WindowEvent ball = WindowEvent::joystickBall(3, 1, 5, -6);

    // Assert
    EXPECT_EQ(WindowEvent::JOY_AXIS_MOTION + 0, axis.getType());
    EXPECT_EQ(2, axis.getWhich());
    EXPECT_EQ(1, axis.getIndex());
    EXPECT_EQ(-32768, axis.getValue());
    EXPECT_EQ(WindowEvent::JOY_BALL_MOTION + 0, ball.getType());
    EXPECT_EQ(3, ball.getWhich());
    EXPECT_EQ(1, ball.getIndex());
    EXPECT_EQ(5, ball.getXrel());
    EXPECT_EQ(-6, ball.getYrel());
}
