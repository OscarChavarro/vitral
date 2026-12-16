// Translation of java/base/src/test/vsdk/toolkit/media/doom/DoomPictureAnimationTest.java
import { describe, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { DoomPictureAnimation } from "vsdk/toolkit/media/doom/DoomPictureAnimation.js";
import { expectEq } from "../../GTestAssertions.js";

describe("DoomPictureAnimationTest", () => {
    const nukage = (): DoomPictureAnimation => {
        const names = new ArrayList<string>();
        names.add("NUKAGE1");
        names.add("NUKAGE2");
        names.add("NUKAGE3");
        return new DoomPictureAnimation(true, names, 8);
    };

    it("EachPlaceStartsWithItsPictureAndGoesRound", () => {
        // Arrange
        const animation = nukage();

        // Action and assert
        expectEq("NUKAGE3", animation.getNameAt("nukage3", 0));
        expectEq("NUKAGE3", animation.getNameAt("NUKAGE3", 7));
        expectEq("NUKAGE1", animation.getNameAt("NUKAGE3", 8));
        expectEq("NUKAGE2", animation.getNameAt("NUKAGE3", 16));
        expectEq("NUKAGE3", animation.getNameAt("NUKAGE3", 24));
    });

    it("APictureThatIsNotAFrameDoesNotChange", () => {
        // Action and assert
        expectEq("FLOOR4_8", nukage().getNameAt("FLOOR4_8", 100));
        expectEq(-1, nukage().indexOf("FLOOR4_8"));
    });
});
