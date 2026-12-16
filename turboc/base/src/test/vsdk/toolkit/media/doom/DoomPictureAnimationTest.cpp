#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/doom/DoomPictureAnimation.h"

/*
C++ counterpart of Java's `DoomPictureAnimationTest`.
*/
static DoomPictureAnimation nukage()
{
    ArrayList<String> names;
    names.add("NUKAGE1");
    names.add("NUKAGE2");
    names.add("NUKAGE3");
    return DoomPictureAnimation(TRUE, names, 8);
}

TEST(DoomPictureAnimationTest, EachPlaceStartsWithItsPictureAndGoesRound)
{
    // Arrange
    const DoomPictureAnimation animation = nukage();

    // Action and assert
    EXPECT_STREQ("NUKAGE3", animation.getNameAt("nukage3", 0).c_str());
    EXPECT_STREQ("NUKAGE3", animation.getNameAt("NUKAGE3", 7).c_str());
    EXPECT_STREQ("NUKAGE1", animation.getNameAt("NUKAGE3", 8).c_str());
    EXPECT_STREQ("NUKAGE2", animation.getNameAt("NUKAGE3", 16).c_str());
    EXPECT_STREQ("NUKAGE3", animation.getNameAt("NUKAGE3", 24).c_str());
}

TEST(DoomPictureAnimationTest, APictureThatIsNotAFrameDoesNotChange)
{
    // Action and assert
    EXPECT_STREQ("FLOOR4_8", nukage().getNameAt("FLOOR4_8", 100).c_str());
    EXPECT_EQ(-1, nukage().indexOf("FLOOR4_8"));
}

VITRAL_TEST_MAIN()
