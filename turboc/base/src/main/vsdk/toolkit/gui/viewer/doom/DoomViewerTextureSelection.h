#ifndef __DOOM_VIEWER_TEXTURE_SEL__
#define __DOOM_VIEWER_TEXTURE_SEL__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

/**
A wall texture of TEXTURE1 or TEXTURE2, and the patch of it the user points
to, as `DoomViewerElementPath` gives them. It is immutable.

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerTextureSelection`.
C++ port note: it is a value, copied where Java shares the reference.
*/
class DoomViewerTextureSelection {
private:
    String lump;
    long texture;
    long patch;

public:
    /**
    @param lump the name of the lump, such as `"TEXTURE1"`
    @param texture the index of the texture in the lump
    @param patch the index of the selected patch in the texture, or -1 for
    none
    */
    DoomViewerTextureSelection(const String& lump, long texture,
                               long patch);

    const String& getLump() const;
    long getTexture() const;

    /**
    @return the index of the selected patch, or -1 for none
    */
    long getPatch() const;
};

inline DoomViewerTextureSelection::DoomViewerTextureSelection(
    const String& inLump, long inTexture, long inPatch)
    : lump(inLump), texture(inTexture), patch(inPatch)
{
}

inline const String& DoomViewerTextureSelection::getLump() const
{
    return lump;
}

inline long DoomViewerTextureSelection::getTexture() const
{
    return texture;
}

inline long DoomViewerTextureSelection::getPatch() const
{
    return patch;
}

#endif
