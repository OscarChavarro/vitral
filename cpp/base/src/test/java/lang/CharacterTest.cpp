#include <gtest/gtest.h>

#include "java/lang/Character.h"

using java::Character;

TEST(CharacterTest, DigitsAreTheDecimalOnesOfAnyScript) {
    EXPECT_TRUE(Character::isDigit('0'));
    EXPECT_TRUE(Character::isDigit('9'));
    EXPECT_FALSE(Character::isDigit('/'));
    EXPECT_FALSE(Character::isDigit(':'));
    EXPECT_FALSE(Character::isDigit(0xb2)); // Superscript two
    EXPECT_TRUE(Character::isDigit(0x0660)); // Arabic-indic zero
    EXPECT_TRUE(Character::isDigit(0x1fbf9));
    EXPECT_FALSE(Character::isDigit(0x1fbfa));
    EXPECT_FALSE(Character::isDigit(-1));
}

TEST(CharacterTest, SpaceHasNoVerticalTab) {
    EXPECT_TRUE(Character::isSpace(' '));
    EXPECT_TRUE(Character::isSpace('\t'));
    EXPECT_TRUE(Character::isSpace('\n'));
    EXPECT_TRUE(Character::isSpace('\f'));
    EXPECT_TRUE(Character::isSpace('\r'));
    EXPECT_FALSE(Character::isSpace('\v'));
    EXPECT_FALSE(Character::isSpace('a'));
    EXPECT_FALSE(Character::isSpace(0xa0));
}

TEST(CharacterTest, LettersAreTheOnesOfUnicode) {
    EXPECT_TRUE(Character::isLetter('A'));
    EXPECT_TRUE(Character::isLetter('Z'));
    EXPECT_TRUE(Character::isLetter('a'));
    EXPECT_TRUE(Character::isLetter('z'));
    EXPECT_FALSE(Character::isLetter('@'));
    EXPECT_FALSE(Character::isLetter('['));
    EXPECT_FALSE(Character::isLetter('_'));
    EXPECT_TRUE(Character::isLetter(0xe9)); // e with acute accent
    EXPECT_TRUE(Character::isLetter(0xf1)); // n with tilde
    EXPECT_FALSE(Character::isLetter(0xd7)); // Multiplication sign
    EXPECT_TRUE(Character::isLetter(0x4e2d)); // CJK ideograph
    EXPECT_FALSE(Character::isLetter(0x2160)); // Roman numeral one
    EXPECT_TRUE(Character::isLetter(0x3134a));
    EXPECT_FALSE(Character::isLetter(0x3134b));
    EXPECT_FALSE(Character::isLetter(-1));
}
