#ifndef __VSDK_DOOM_TEXTURE_LUMP_PERSISTENCE__
#define __VSDK_DOOM_TEXTURE_LUMP_PERSISTENCE__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"
#include "vsdk/toolkit/media/doom/DoomPictureAnimationRange.h"
#include "vsdk/toolkit/media/doom/DoomTextureDefinition.h"

class DoomTextureLump;
class PersistenceElement;

/**
Reads, from the element that holds a whole WAD file, a texture seen as its lump (DoomTextureLump): a flat or a patch of
the walls, as DoomLumpKinds tells them by their markers, with the frames of the animation of the engine it takes part
in (DoomPictureAnimationRange). The frames of an animation of the flats are the lumps from its first to its last flat
in the order of the directory, as DoomMapMediaPersistence takes them; those of an animation of the walls are the wall
textures from its first to its last in the order of TEXTURE1 and TEXTURE2, and a patch takes part in it when one of
them has it: its frames are then the patches at the same place of each of those textures, the last lump of each name,
as the engine finds a patch. A lump that is not a flat or a patch of the walls, or that can not be read, throws
java::IOException.

C++ port of Java's `vsdk.toolkit.io.image.doom.DoomTextureLumpPersistence`.
C++ port note: the texture is a new object owned by the caller.
*/
class DoomTextureLumpPersistence
{
  private:
    DoomTextureLumpPersistence();

    static int seekLump(PersistenceElement &wad, const WadDirectory &directory, int lump);

    /**
    The picture of a lump of a kind; an empty one for a lump that is not there
    */
    static DoomPicture importPicture(PersistenceElement &wad, const WadDirectory &directory, int lump, bool flat);

    static DoomTextureLump *importFlat(PersistenceElement &wad, const WadDirectory &directory,
                                       const java::ArrayList<int> &kinds, int lump);

    static DoomTextureLump *importWallPatch(PersistenceElement &wad, const WadDirectory &directory, int lump);

    /**
    A patch of the walls with the patches at its place in each wall texture of an animation
    @param own the frame of the texture that has the patch
    @param place the place of the patch among the patches of that texture
    */
    static DoomTextureLump *importWallAnimation(PersistenceElement &wad, const WadDirectory &directory, int lump,
                                                DoomPictureAnimationRange range,
                                                const java::ArrayList<DoomTextureDefinition> &definitions,
                                                int first, int last, int own, int place);

  public:
    /**
    @param wad the element that holds the whole WAD file
    @param directory its directory
    @param lump the index of the lump in the directory
    @return the texture, owned by the caller
    */
    static DoomTextureLump *importTextureLump(PersistenceElement &wad, const WadDirectory &directory, int lump);
};

#endif
