#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/StringBuilder.h"

TEST(StringBuilderTest, SetLengthTruncatesAndEmpties)
{
    // 1. Arrange
    StringBuilder builder;
    builder.append("hello");

    // Action
    builder.setLength(2);

    // Assert
    EXPECT_EQ(2, builder.length());
    EXPECT_STREQ("he", builder.toString().c_str());

    // Action
    builder.setLength(0);

    // Assert
    EXPECT_EQ(0, builder.length());

    // Action
    builder.append("x");

    // Assert
    EXPECT_STREQ("x", builder.toString().c_str());

    // Action
    builder.setLength(3);

    // Assert
    EXPECT_EQ(3, builder.length());

    // Action / Assert
    EXPECT_THROW(builder.setLength(-1), IndexOutOfBoundsException);
}

// The null characters added by `setLength` are part of the text: what follows
// them is kept when the builder grows or is copied

TEST(StringBuilderTest, GrowingKeepsTheTextAfterNullCharacters)
{
    // 1. Arrange
    int i;
    StringBuilder builder;
    builder.append("ab");
    builder.setLength(4);
    builder.append("cd");

    // Action
    for ( i = 0; i < 100; i++ ) {
        builder.append('x');
    }

    // Assert
    ASSERT_EQ(106, builder.length());
    EXPECT_EQ('a', builder.charAt(0));
    EXPECT_EQ('b', builder.charAt(1));
    EXPECT_EQ('\0', builder.charAt(2));
    EXPECT_EQ('\0', builder.charAt(3));
    EXPECT_EQ('c', builder.charAt(4));
    EXPECT_EQ('d', builder.charAt(5));
    for ( i = 6; i < 106; i++ ) {
        ASSERT_EQ('x', builder.charAt(i));
    }
}

TEST(StringBuilderTest, CopiesKeepTheTextAfterNullCharacters)
{
    // 1. Arrange
    StringBuilder builder;
    builder.append("ab");
    builder.setLength(3);
    builder.append("cd");

    // Action
    StringBuilder copy(builder);
    StringBuilder assigned;
    assigned.append("a longer text than the one assigned");
    assigned = builder;

    // Assert
    ASSERT_EQ(5, copy.length());
    EXPECT_EQ('\0', copy.charAt(2));
    EXPECT_EQ('d', copy.charAt(4));

    ASSERT_EQ(5, assigned.length());
    EXPECT_EQ('b', assigned.charAt(1));
    EXPECT_EQ('c', assigned.charAt(3));

    // Action
    assigned.append('e');

    // Assert
    EXPECT_EQ('e', assigned.charAt(5));
    EXPECT_EQ(5, builder.length());
}

VITRAL_TEST_MAIN()
