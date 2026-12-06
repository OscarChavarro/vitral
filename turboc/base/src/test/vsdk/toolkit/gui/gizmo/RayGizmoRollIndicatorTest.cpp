#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "vsdk/toolkit/gui/gizmo/RayGizmo.h"

/*
C++ counterpart of Java's `RayGizmoRollIndicatorTest`.
*/
TEST(RayGizmoRollIndicatorTest, rollIndicator_isDisabledByDefault)
{
    // Action / Assert
    RayGizmo gizmo(NULL, 0);
    EXPECT_FALSE(gizmo.isRollIndicatorEnabled());
}

VITRAL_TEST_MAIN()
