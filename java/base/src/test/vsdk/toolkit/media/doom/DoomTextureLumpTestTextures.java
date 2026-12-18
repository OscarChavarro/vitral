package vsdk.toolkit.media.doom;

import java.util.ArrayList;

/**
The textures of the tests of DoomTextureLump and DoomTextureLumpPainter.
*/
public final class DoomTextureLumpTestTextures
{
    private DoomTextureLumpTestTextures()
    {
    }

    /**
    An opaque picture of a size, of color 0
    */
    public static DoomPicture pictureOf(int width, int height)
    {
        ArrayList<Integer> indexes = new ArrayList<Integer>();
        ArrayList<Integer> opaque = new ArrayList<Integer>();
        for ( int i = 0; i < width * height; i++ ) {
            indexes.add(0);
            opaque.add(1);
        }
        return new DoomPicture(width, height, 0, 0, indexes, opaque);
    }

    /**
    NUKAGE2, the second of the three flats of 4 x 4 of the animation NUKAGE
    */
    public static DoomTextureLump animatedFlat()
    {
        ArrayList<String> names = new ArrayList<String>();
        ArrayList<DoomPicture> frames = new ArrayList<DoomPicture>();
        for ( int i = 1; i <= 3; i++ ) {
            names.add("NUKAGE" + i);
            frames.add(pictureOf(4, 4));
        }
        return new DoomTextureLump("NUKAGE2", DoomTextureLump.FLAT, 4096, "NUKAGE", names, new ArrayList<String>(),
            frames, 1);
    }

    /**
    WALL57_3, the patch of 2 x 3 of SLADRIP2, the second of the three wall textures of the animation SLADRIP
    */
    public static DoomTextureLump animatedWallPatch()
    {
        ArrayList<String> names = new ArrayList<String>();
        ArrayList<String> textures = new ArrayList<String>();
        ArrayList<DoomPicture> frames = new ArrayList<DoomPicture>();
        for ( int i = 1; i <= 3; i++ ) {
            names.add("WALL57_" + (i + 1));
            textures.add("SLADRIP" + i);
            frames.add(pictureOf(2, 3));
        }
        return new DoomTextureLump("WALL57_3", DoomTextureLump.WALL_PATCH, 1000, "SLADRIP", names, textures, frames,
            1);
    }

    /**
    A patch of the walls of a size that takes part in no animation
    */
    public static DoomTextureLump stillWallPatch(int width, int height)
    {
        ArrayList<String> names = new ArrayList<String>();
        names.add("DOOR2_1");
        ArrayList<DoomPicture> frames = new ArrayList<DoomPicture>();
        frames.add(pictureOf(width, height));
        return new DoomTextureLump("DOOR2_1", DoomTextureLump.WALL_PATCH, 4360, "", names, new ArrayList<String>(),
            frames, 0);
    }
}
