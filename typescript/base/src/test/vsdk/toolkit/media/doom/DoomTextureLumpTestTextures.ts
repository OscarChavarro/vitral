// Port of java/base/src/test/vsdk/toolkit/media/doom/DoomTextureLumpTestTextures.java
import { ArrayList } from "java/util/ArrayList.js";
import { DoomPicture } from "vsdk/toolkit/media/doom/DoomPicture.js";
import { DoomTextureLump } from "vsdk/toolkit/media/doom/DoomTextureLump.js";

/**
The textures of the tests of DoomTextureLump and DoomTextureLumpPainter.
*/
export class DoomTextureLumpTestTextures {
    /**
    An opaque picture of a size, of color 0
    */
    public static pictureOf(width: number, height: number): DoomPicture {
        const indexes = new ArrayList<number>();
        const opaque = new ArrayList<number>();
        for (let i = 0; i < width * height; i++) {
            indexes.add(0);
            opaque.add(1);
        }
        return new DoomPicture(width, height, 0, 0, indexes, opaque);
    }

    /**
    NUKAGE2, the second of the three flats of 4 x 4 of the animation NUKAGE
    */
    public static animatedFlat(): DoomTextureLump {
        const names = new ArrayList<string>();
        const frames = new ArrayList<DoomPicture>();
        for (let i = 1; i <= 3; i++) {
            names.add("NUKAGE" + i);
            frames.add(DoomTextureLumpTestTextures.pictureOf(4, 4));
        }
        return new DoomTextureLump(
            "NUKAGE2",
            DoomTextureLump.FLAT,
            4096,
            "NUKAGE",
            names,
            new ArrayList<string>(),
            frames,
            1,
        );
    }

    /**
    WALL57_3, the patch of 2 x 3 of SLADRIP2, the second of the three wall textures of the animation SLADRIP
    */
    public static animatedWallPatch(): DoomTextureLump {
        const names = new ArrayList<string>();
        const textures = new ArrayList<string>();
        const frames = new ArrayList<DoomPicture>();
        for (let i = 1; i <= 3; i++) {
            names.add("WALL57_" + (i + 1));
            textures.add("SLADRIP" + i);
            frames.add(DoomTextureLumpTestTextures.pictureOf(2, 3));
        }
        return new DoomTextureLump("WALL57_3", DoomTextureLump.WALL_PATCH, 1000, "SLADRIP", names, textures, frames, 1);
    }

    /**
    A patch of the walls of a size that takes part in no animation
    */
    public static stillWallPatch(width: number, height: number): DoomTextureLump {
        const names = new ArrayList<string>();
        names.add("DOOR2_1");
        const frames = new ArrayList<DoomPicture>();
        frames.add(DoomTextureLumpTestTextures.pictureOf(width, height));
        return new DoomTextureLump(
            "DOOR2_1",
            DoomTextureLump.WALL_PATCH,
            4360,
            "",
            names,
            new ArrayList<string>(),
            frames,
            0,
        );
    }
}
