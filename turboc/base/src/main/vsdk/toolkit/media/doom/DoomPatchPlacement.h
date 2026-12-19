#ifndef __VSDK_DOOM_PATCH_PLACEMENT__
#define __VSDK_DOOM_PATCH_PLACEMENT__

#include "java/lang/String.h"

/**
A patch of a texture (a record of a texture of TEXTURE1 or TEXTURE2): the
name of the patch, its index in PNAMES, which gives the name, and the texel
of the texture where its top left corner goes, which may be outside the
texture
*/
class DoomPatchPlacement
{
  private:
    String patchName;
    long originX;
    long originY;
    long patchIndex;

  public:
    // Only used by ArrayList
    DoomPatchPlacement();
    /**
    A placement whose patch is known only by its name
    */
    DoomPatchPlacement(const String &inPatchName, long inOriginX, long inOriginY);
    /**
    @param inPatchIndex the index of the patch in PNAMES, or -1 when it is not known
    */
    DoomPatchPlacement(const String &inPatchName, long inOriginX, long inOriginY, long inPatchIndex);

    const String &getPatchName() const;
    long getOriginX() const;
    long getOriginY() const;
    /** @return the index of the patch in PNAMES, or -1 when it is not known */
    long getPatchIndex() const;
};

inline DoomPatchPlacement::DoomPatchPlacement()
    : patchName(), originX(0), originY(0), patchIndex(-1)
{
}

inline DoomPatchPlacement::DoomPatchPlacement(const String &inPatchName, long inOriginX, long inOriginY)
    : patchName(inPatchName), originX(inOriginX), originY(inOriginY), patchIndex(-1)
{
}

inline DoomPatchPlacement::DoomPatchPlacement(const String &inPatchName, long inOriginX, long inOriginY,
                                              long inPatchIndex)
    : patchName(inPatchName), originX(inOriginX), originY(inOriginY), patchIndex(inPatchIndex)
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

inline long DoomPatchPlacement::getPatchIndex() const
{
    return patchIndex;
}

#endif
