#ifndef __VSDK_DOOM_TEXDEF_PERSIST__
#define __VSDK_DOOM_TEXDEF_PERSIST__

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

C++ port note: without exceptions (Turbo C++ 3.0), a reader returns FALSE
and writes the message of the IOException of the cpp port in `outProblem`.
*/
class DoomTextureDefinitionPersistence
{
  private:
    // Sizes of the records: a texture without its patches, and a patch
    enum { DOOM_TEXTURE_SIZE = 22 };
    enum { DOOM_PATCH_SIZE = 10 };
    enum { STRIFE_TEXTURE_SIZE = 18 };
    enum { STRIFE_PATCH_SIZE = 6 };

    /**
    Whether the textures follow each other with the given sizes of records
    */
    static BOOLEAN hasSizes(const DoomLumpBytes &lump, long count, long textureSize, long patchSize, long countOffset);

  public:
    static BOOLEAN importPatchNames(PersistenceElement &in, long length, ArrayList<String> *outNames,
                                    String *outProblem);
    static BOOLEAN importTextureDefinitions(PersistenceElement &in, long length, const ArrayList<String> &patchNames,
                                            ArrayList<DoomTextureDefinition> *outTextures, String *outProblem);
};

#endif
