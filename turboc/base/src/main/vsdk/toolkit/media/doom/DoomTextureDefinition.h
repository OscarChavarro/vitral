#ifndef __VSDK_DOOM_TEXTURE_DEF__
#define __VSDK_DOOM_TEXTURE_DEF__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/doom/DoomPatchPlacement.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"

/**
A wall texture of the Doom engine, as TEXTURE1 and TEXTURE2 define it: a
name, a size and the patches that make it, in the order they are drawn
*/
class DoomTextureDefinition
{
  private:
    String name;
    long width;
    long height;
    ArrayList<DoomPatchPlacement> patches;

  public:
    DoomTextureDefinition();
    DoomTextureDefinition(const String &inName, long inWidth, long inHeight,
                          const ArrayList<DoomPatchPlacement> &inPatches);

    const String &getName() const;
    long getWidth() const;
    long getHeight() const;
    const ArrayList<DoomPatchPlacement> &getPatches() const;

    /**
    The texture: the pictures of its patches (in the order of getPatches();
    an empty picture for a patch that is missing) drawn over a transparent
    texture, each one at its origin and cut to the texture
    */
    DoomPicture compose(const ArrayList<DoomPicture> &pictures) const;
};

inline const String &DoomTextureDefinition::getName() const
{
    return name;
}

inline long DoomTextureDefinition::getWidth() const
{
    return width;
}

inline long DoomTextureDefinition::getHeight() const
{
    return height;
}

inline const ArrayList<DoomPatchPlacement> &DoomTextureDefinition::getPatches() const
{
    return patches;
}

#endif
