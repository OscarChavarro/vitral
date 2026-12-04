#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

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

VITRAL_TEST_MAIN()
