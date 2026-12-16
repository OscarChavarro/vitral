package vsdk.toolkit.media.doom;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;

/**
The tests of DoomPictureAnimation.
*/
class DoomPictureAnimationTest
{
    private static DoomPictureAnimation nukage()
    {
        ArrayList<String> names = new ArrayList<String>();
        names.add("NUKAGE1");
        names.add("NUKAGE2");
        names.add("NUKAGE3");
        return new DoomPictureAnimation(true, names, 8);
    }

    @Test
    void eachPlaceStartsWithItsPictureAndGoesRound()
    {
        // Arrange
        final DoomPictureAnimation animation = nukage();

        // Action and assert
        expectEq("NUKAGE3", animation.getNameAt("nukage3", 0));
        expectEq("NUKAGE3", animation.getNameAt("NUKAGE3", 7));
        expectEq("NUKAGE1", animation.getNameAt("NUKAGE3", 8));
        expectEq("NUKAGE2", animation.getNameAt("NUKAGE3", 16));
        expectEq("NUKAGE3", animation.getNameAt("NUKAGE3", 24));
    }

    @Test
    void aPictureThatIsNotAFrameDoesNotChange()
    {
        // Action and assert
        expectEq("FLOOR4_8", nukage().getNameAt("FLOOR4_8", 100));
        expectEq(-1, nukage().indexOf("FLOOR4_8"));
    }
}
