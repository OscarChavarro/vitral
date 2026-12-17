#ifndef __VSDK_DOOM_PATCH_PLACEMENT__
#define __VSDK_DOOM_PATCH_PLACEMENT__

#include "java/lang/String.h"

/**
A patch of a texture (a record of a texture of TEXTURE1 or TEXTURE2): the
name of the patch (from PNAMES) and the texel of the texture where its
top left corner goes, which may be outside the texture
*/
class DoomPatchPlacement
{
  private:
    String patchName;
    long originX;
    long originY;

  public:
    // Only used by ArrayList
    DoomPatchPlacement();
    DoomPatchPlacement(const String &inPatchName, long inOriginX, long inOriginY);

    const String &getPatchName() const;
    long getOriginX() const;
    long getOriginY() const;
};

inline DoomPatchPlacement::DoomPatchPlacement()
    : patchName(), originX(0), originY(0)
{
}

inline DoomPatchPlacement::DoomPatchPlacement(const String &inPatchName, long inOriginX, long inOriginY)
    : patchName(inPatchName), originX(inOriginX), originY(inOriginY)
{
}

inline const String &DoomPatchPlacement::getPatchName() const
{
    return patchName;
}

inline long DoomPatchPlacement::getOriginX() const
{
    return originX;
}

inline long DoomPatchPlacement::getOriginY() const
{
    return originY;
}

#endif
