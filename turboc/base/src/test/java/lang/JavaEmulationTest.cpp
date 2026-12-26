#include <stdlib.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Math.h"
#include "java/lang/StringBuilder.h"
#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "java/util/concurrent/ConcurrentLinkedQueue.h"

// C++ port note: the cases of cpp/base/src/test/java/lang/JavaEmulationTest.cpp
// about the readers are in java/io/BufferedReaderTest.cpp; the ones about
// strings, writers, patterns and threads are not in this port.

TEST(JavaEmulationTest, MembersReturnTheValuesOfJava)
{
    // 1. Arrange
    ArrayList<int> list;
    ArrayList<int> other;
    ConcurrentLinkedQueue<int> queue;
    StringBuilder sb;

    // Action
    const BOOLEAN emptyAdded = list.addAll(other);
    other.add(1);
    const BOOLEAN otherAdded = list.addAll(other);
    const BOOLEAN itselfAdded = list.addAll(list);
    const BOOLEAN elementQueued = queue.add(1);
    const String firstPrevious = System::setProperty("vitral.test.previous", "a");
    const String secondPrevious = System::setProperty("vitral.test.previous", "b");
    const String current = System::getProperty("vitral.test.previous");
    const String appended = sb.append("abcdef", 2, 2).toString();

    // Assert
    EXPECT_FALSE(emptyAdded);
    EXPECT_TRUE(otherAdded);
    EXPECT_TRUE(itselfAdded);
    EXPECT_EQ(2, list.size());
    EXPECT_TRUE(elementQueued);
    EXPECT_STREQ("", firstPrevious.c_str());
    EXPECT_STREQ("a", secondPrevious.c_str());
    EXPECT_STREQ("b", current.c_str());
    EXPECT_STREQ("cd", appended.c_str());
}

TEST(JavaEmulationTest, Atan2GivesTheAngleInTheFourQuadrants)
{
    // Action
    const double up = Math::atan2(1.0, 0.0);
    const double left = Math::atan2(0.0, -1.0);
    const double down = Math::atan2(-1.0, 0.0);
    const double origin = Math::atan2(0.0, 0.0);

    // Assert
    EXPECT_DOUBLE_EQ(Math::PI / 2, up);
    EXPECT_DOUBLE_EQ(Math::PI, left);
    EXPECT_DOUBLE_EQ(-Math::PI / 2, down);
    EXPECT_EQ(0.0, origin);
}

TEST(JavaEmulationTest, SystemGetenvReturnsTheValueOfTheVariable)
{
    // 1. Arrange
    static char definition[] = "VITRAL_TEST_GETENV=blue";
    putenv(definition);

    // Action
    const String value = System::getenv("VITRAL_TEST_GETENV");
    const String missing = System::getenv("VITRAL_TEST_GETENV_MISSING");

    // Assert
    EXPECT_STREQ("blue", value.c_str());
    EXPECT_STREQ("", missing.c_str());
}

VITRAL_TEST_MAIN()
