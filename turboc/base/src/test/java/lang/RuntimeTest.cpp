#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Runtime.h"

TEST(RuntimeTest, ThereIsAProcessorAndOneRuntime)
{
    EXPECT_GE(Runtime::getRuntime().availableProcessors(), 1);
    EXPECT_TRUE(&Runtime::getRuntime() == &Runtime::getRuntime());
}

VITRAL_TEST_MAIN()
