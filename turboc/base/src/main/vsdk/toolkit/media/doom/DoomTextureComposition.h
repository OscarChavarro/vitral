#ifndef __VSDK_DOOM_TEXTURE_COMP__
#define __VSDK_DOOM_TEXTURE_COMP__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/doom/DoomPatchPlacement.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"
#include "vsdk/toolkit/media/doom/DoomTextureDefinition.h"

/**
A wall texture of the Doom engine seen as what makes it: its definition in
TEXTURE1 or TEXTURE2, the picture of each of its patches, in the order they
are drawn (an empty one for a patch that the WAD has not), and the texture
that they compose

C++ port of Java's `vsdk.toolkit.media.doom.DoomTextureComposition`.
C++ port note: a patch that is used more than once has a copy of its picture
for each time, where Java shares it.
*/
class DoomTextureComposition
{
  private:
    String lump;
    long index;
    DoomTextureDefinition definition;
    ArrayList<DoomPicture> pictures;
    DoomPicture texture;

  public:
    /**
    @param inLump the name of the lump of the definition, such as "TEXTURE1"
    @param inIndex the place of the texture in that lump
    @param inPictures the picture of each patch of the definition
    */
    DoomTextureComposition(const String &inLump, long inIndex, const DoomTextureDefinition &inDefinition,
                           const ArrayList<DoomPicture> &inPictures);

    const String &getLump() const;
    long getIndex() const;
    const DoomTextureDefinition &getDefinition() const;
    /** @return the texture, with its patches drawn */
    const DoomPicture &getTexture() const;
    long getPatchCount() const;
    const DoomPatchPlacement &getPlacement(long patch) const;
    /** @return the picture of a patch, empty when the WAD has not its lump */
    const DoomPicture &getPatchPicture(long patch) const;
};

inline DoomTextureComposition::DoomTextureComposition(const String &inLump, long inIndex,
                                                      const DoomTextureDefinition &inDefinition,
                                                      const ArrayList<DoomPicture> &inPictures)
    : lump(inLump), index(inIndex), definition(inDefinition), pictures(inPictures),
      texture(inDefinition.compose(inPictures))
{
}

inline const String &DoomTextureComposition::getLump() const
{
    return lump;
}

inline long DoomTextureComposition::getIndex() const
{
    return index;
}

inline const DoomTextureDefinition &DoomTextureComposition::getDefinition() const
{
    return definition;
}

inline const DoomPicture &DoomTextureComposition::getTexture() const
{
    return texture;
}

inline long DoomTextureComposition::getPatchCount() const
{
    return pictures.size();
}

inline const DoomPatchPlacement &DoomTextureComposition::getPlacement(long patch) const
{
    return definition.getPatches().get(patch);
}

inline const DoomPicture &DoomTextureComposition::getPatchPicture(long patch) const
{
    return pictures.get(patch);
}

#endif
