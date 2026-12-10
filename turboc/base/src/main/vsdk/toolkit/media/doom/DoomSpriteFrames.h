#ifndef __VSDK_DOOM_SPRITE_FRAMES__
#define __VSDK_DOOM_SPRITE_FRAMES__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"

/**
Pictures of the frames of sprites of a WAD, each one with the name of its lump (the sprite, the frame as a letter
and the rotation: PISGA0), and with its offsets, which place it on the screen or on its thing
*/
class DoomSpriteFrames
{
  private:
    ArrayList<String> names;
    ArrayList<DoomPicture> pictures;

  public:
    DoomSpriteFrames(const ArrayList<String> &inNames, const ArrayList<DoomPicture> &inPictures);

    long getCount() const;
    const String &getName(long frame) const;
    const DoomPicture &getPicture(long frame) const;
    /**
    The frame of a lump name, without case, or -1
    */
    long find(const String &name) const;
};

inline DoomSpriteFrames::DoomSpriteFrames(const ArrayList<String> &inNames,
                                          const ArrayList<DoomPicture> &inPictures)
    : names(inNames), pictures(inPictures)
{
}

inline long DoomSpriteFrames::getCount() const
{
    return ((long)(names.size()));
}

inline const String &DoomSpriteFrames::getName(long frame) const
{
    return names.get(frame);
}

inline const DoomPicture &DoomSpriteFrames::getPicture(long frame) const
{
    return pictures.get(frame);
}

#endif
