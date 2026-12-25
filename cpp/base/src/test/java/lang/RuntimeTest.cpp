#include <gtest/gtest.h>

#include "java/lang/Runtime.h"

TEST(RuntimeTest, ThereIsAProcessorAndOneRuntime)
{
    EXPECT_GE(java::Runtime::getRuntime().availableProcessors(), 1);
    EXPECT_EQ(&java::Runtime::getRuntime(), &java::Runtime::getRuntime());
}
