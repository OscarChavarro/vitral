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
    java::String patchName;
    int originX;
    int originY;

  public:
    // Only used by ArrayList
    DoomPatchPlacement();
    DoomPatchPlacement(const java::String &inPatchName, int inOriginX, int inOriginY);

    const java::String &getPatchName() const;
    int getOriginX() const;
    int getOriginY() const;
};

inline DoomPatchPlacement::DoomPatchPlacement()
    : patchName(), originX(0), originY(0)
{
}

inline DoomPatchPlacement::DoomPatchPlacement(const java::String &inPatchName, int inOriginX, int inOriginY)
    : patchName(inPatchName), originX(inOriginX), originY(inOriginY)
{
}

inline const java::String &DoomPatchPlacement::getPatchName() const
{
    return patchName;
}

inline int DoomPatchPlacement::getOriginX() const
{
    return originX;
}

inline int DoomPatchPlacement::getOriginY() const
{
    return originY;
}

#endif
