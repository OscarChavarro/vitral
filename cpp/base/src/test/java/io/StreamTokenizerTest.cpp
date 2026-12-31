#include <cstring>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "java/io/ByteArrayInputStream.h"
#include "java/io/InputStreamReader.h"
#include "java/io/StreamTokenizer.h"
#include "java/lang/String.h"

// The expected tokens are those of `java.io.StreamTokenizer`.

namespace {

class Tokens {
  private:
    std::string bytes;
    java::ByteArrayInputStream input;
    java::InputStreamReader reader;

  public:
    java::StreamTokenizer tokenizer;

    explicit Tokens(const char *text) :
        bytes(text), input(reinterpret_cast<unsigned char *>(&bytes[0]), static_cast<int>(bytes.size())),
        reader(input), tokenizer(reader) {}

    /// @return all the tokens: words, numbers between <> and characters between ''
    std::string all()
    {
        std::string result;
        while ( tokenizer.nextToken() != java::StreamTokenizer::TT_EOF ) {
            if ( tokenizer.ttype == java::StreamTokenizer::TT_WORD ) {
                result += tokenizer.sval.c_str();
            }
            else if ( tokenizer.ttype == java::StreamTokenizer::TT_NUMBER ) {
                result += "<" + std::to_string(tokenizer.nval) + ">";
            }
            else if ( tokenizer.ttype == java::StreamTokenizer::TT_EOL ) {
                result += "EOL";
            }
            else {
                result += std::string("'") + static_cast<char>(tokenizer.ttype) + "'";
            }
            result += " ";
        }
        return result;
    }
};

}

TEST(StreamTokenizerTest, numbers)
{
    // Action / Assert
    EXPECT_EQ("<12.000000> <-3.000000> <0.250000> <-0.500000> ", Tokens("12 -3 0.25 -.5").all());
    EXPECT_EQ("<1.125000> a <7.000000> '-' b '-' <-2.000000> ", Tokens("1.125a 7 -b --2").all());
    EXPECT_EQ("<1.200000> <0.300000> ", Tokens("1.2.3").all());
}

/// Each one of the three kinds of line terminator is one token
TEST(StreamTokenizerTest, endsOfLine)
{
    // 1. Arrange
    Tokens significant("a\nb\r\nc\rd\r");
    Tokens ignored("a\nb\r\nc\rd\r");
    significant.tokenizer.eolIsSignificant(true);

    // Action
    const std::string withLines = significant.all();
    const std::string withoutLines = ignored.all();

    // Assert
    EXPECT_EQ("a EOL b EOL c EOL d EOL ", withLines);
    EXPECT_EQ("a b c d ", withoutLines);
}

TEST(StreamTokenizerTest, longWord)
{
    // 1. Arrange
    const std::string word(5000, 'w');

    // Action
    const std::string tokens = Tokens((word + " end").c_str()).all();

    // Assert
    EXPECT_EQ(word + " end ", tokens);
}

TEST(StreamTokenizerTest, comments)
{
    // 1. Arrange
    Tokens shell("a # b c\nd # e");
    shell.tokenizer.commentChar('#');

    // Action
    const std::string tokens = shell.all();

    // Assert
    EXPECT_EQ("a d ", tokens);
}

/// The end comes just after a character that was read in advance
TEST(StreamTokenizerTest, given_aSignAtTheEnd_when_askingForMore_then_itIsTheEnd)
{
    Tokens tokens("-");

    EXPECT_EQ('-', tokens.tokenizer.nextToken());
    EXPECT_EQ(static_cast<int>(java::StreamTokenizer::TT_EOF), tokens.tokenizer.nextToken());
    EXPECT_EQ(static_cast<int>(java::StreamTokenizer::TT_EOF), tokens.tokenizer.nextToken());
}

/// The "/" is a comment of a line by default, and an ordinary character without its type
TEST(StreamTokenizerTest, given_slashes_when_reading_then_asInJava)
{
    // Arrange
    Tokens byDefault("a // c\nb /* x\n y */ d / e");
    Tokens plain("a+b / (3)");
    plain.tokenizer.resetSyntax();
    plain.tokenizer.wordChars('a', 'z');
    plain.tokenizer.whitespaceChars(-5, ' ');
    plain.tokenizer.parseNumbers();
    plain.tokenizer.slashSlashComments(false);
    plain.tokenizer.slashStarComments(false);

    // Action
    const std::string tokensByDefault = byDefault.all();
    const std::string plainTokens = plain.all();

    // Assert
    EXPECT_EQ("a b y '*' ", tokensByDefault);
    EXPECT_EQ("a '+' b '/' '(' <3.000000> ')' ", plainTokens);
}
