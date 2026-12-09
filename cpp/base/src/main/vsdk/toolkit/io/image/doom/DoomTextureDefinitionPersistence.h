#ifndef __VSDK_DOOM_TEXTURE_DEFINITION_PERSISTENCE__
#define __VSDK_DOOM_TEXTURE_DEFINITION_PERSISTENCE__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/doom/DoomTextureDefinition.h"

class DoomLumpBytes;
class PersistenceElement;

/**
Reads the names of the patches (PNAMES: a count and names of 8 characters)
and the definitions of the wall textures (TEXTURE1, TEXTURE2: a count, the
offset of each texture, and the textures). A texture has a name, a flag of
masked, a width and a height, in Doom, Heretic and Hexen an unused int, a
count of patches and the patches: the origin, the index in PNAMES and, but
in Strife, two unused shorts. The format of Strife is recognized by the
sizes of the records. A lump that does not follow it throws
java::IOException.
*/
class DoomTextureDefinitionPersistence
{
  private:
    // Sizes of the records: a texture without its patches, and a patch
    static constexpr int DOOM_TEXTURE_SIZE = 22;
    static constexpr int DOOM_PATCH_SIZE = 10;
    static constexpr int STRIFE_TEXTURE_SIZE = 18;
    static constexpr int STRIFE_PATCH_SIZE = 6;

    /**
    Whether the textures follow each other with the given sizes of records
    */
    static bool hasSizes(const DoomLumpBytes &lump, int count, int textureSize, int patchSize, int countOffset);

  public:
    static java::ArrayList<java::String> importPatchNames(PersistenceElement &in, int length);
    static java::ArrayList<DoomTextureDefinition> importTextureDefinitions(
        PersistenceElement &in, int length, const java::ArrayList<java::String> &patchNames);
};

#endif
