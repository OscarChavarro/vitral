#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "java/util/TreeMap.txx"
#include "vsdk/toolkit/gui/dialog/components/DialogFileFilter.h"

/**
Turbo C++ port of `java/base/src/test/vsdk/toolkit/gui/dialog/components/DialogFileFilterTest.java`.
*/
TEST(DialogFileFilterTest, given_suffixInAnyCase_when_filteringPaths_then_acceptsTheFilesWithItAndTheDirectories)
{
    // 1. Arrange
    DialogFileFilter filter("OBJ", "obj Alias/Wavefront text mesh");

    // Action
    const BOOLEAN accepted1 = filter.accepts("/a/b/model.Obj", FALSE);
    const BOOLEAN accepted2 = filter.accepts("/a/b/folder", TRUE);
    const BOOLEAN accepted3 = filter.accepts("/a/b/model.ply", FALSE);
    const BOOLEAN accepted4 = filter.accepts("/a/b/obj", FALSE);
    // A name that only has the suffix or ends with the dot is not accepted
    const BOOLEAN accepted5 = filter.accepts(".obj", FALSE);
    const BOOLEAN accepted6 = filter.accepts("model.", FALSE);
    const String description = filter.description();

    // Assert
    EXPECT_TRUE(accepted1);
    EXPECT_TRUE(accepted2);
    EXPECT_FALSE(accepted3);
    EXPECT_FALSE(accepted4);
    EXPECT_FALSE(accepted5);
    EXPECT_FALSE(accepted6);
    EXPECT_STREQ(description.c_str(), "obj Alias/Wavefront text mesh (*.obj)");
}

VITRAL_TEST_MAIN()
