#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/doom/DoomTextureLumpTestTextures.h"

#include "java/util/ArrayList.txx"

DoomPicture DoomTextureLumpTestTextures::pictureOf(long width, long height)
{
    return pictureOf(width, height, 0, 0);
}

DoomPicture DoomTextureLumpTestTextures::pictureOf(long width, long height, long leftOffset, long topOffset)
{
    ArrayList<unsigned char> indexes;
    ArrayList<unsigned char> opaque;
    long i;

    for ( i = 0; i < width * height; i++ ) {
        indexes.add(0);
        opaque.add(1);
    }
    return DoomPicture(width, height, leftOffset, topOffset, indexes, opaque);
}

DoomTextureLump DoomTextureLumpTestTextures::animatedFlat()
{
    ArrayList<String> names;
    ArrayList<DoomPicture> frames;
    long i;

    for ( i = 1; i <= 3; i++ ) {
        String name("NUKAGE");
        name += String::valueOf(i);
        names.add(name);
        frames.add(pictureOf(4, 4));
    }
    return DoomTextureLump(String("NUKAGE2"), DoomTextureLump::FLAT, 4096, String("NUKAGE"), names,
                           ArrayList<String>(), frames, 1);
}

DoomTextureLump DoomTextureLumpTestTextures::animatedWallPatch()
{
    ArrayList<String> names;
    ArrayList<String> textures;
    ArrayList<DoomPicture> frames;
    long i;

    for ( i = 1; i <= 3; i++ ) {
        String name("WALL57_");
        String texture("SLADRIP");
        name += String::valueOf(i + 1);
        texture += String::valueOf(i);
        names.add(name);
        textures.add(texture);
        frames.add(pictureOf(2, 3));
    }
    return DoomTextureLump(String("WALL57_3"), DoomTextureLump::WALL_PATCH, 1000, String("SLADRIP"), names, textures,
                           frames, 1);
}

DoomTextureLump DoomTextureLumpTestTextures::stillWallPatch(long width, long height)
{
    ArrayList<String> names;
    ArrayList<DoomPicture> frames;

    names.add(String("DOOR2_1"));
    frames.add(pictureOf(width, height));
    return DoomTextureLump(String("DOOR2_1"), DoomTextureLump::WALL_PATCH, 4360, String(""), names,
                           ArrayList<String>(), frames, 0);
}

DoomTextureLump DoomTextureLumpTestTextures::animatedSprite()
{
    ArrayList<String> names;
    ArrayList<DoomPicture> frames;
    ArrayList<BOOLEAN> mirrored;

    names.add(String("SARGA2A8"));
    names.add(String("SARGE8"));
    frames.add(pictureOf(4, 6, 1, 5));
    frames.add(pictureOf(2, 3, 1, 3));
    mirrored.add(TRUE);
    mirrored.add(FALSE);
    return DoomTextureLump(String("SARGE8"), DoomTextureLump::SPRITE, 500, String("SARG"), names,
                           ArrayList<String>(), frames, 1, 8, mirrored);
}
