#ifndef __VSDK_DOOM_TEXDEF_PERSIST__
#define __VSDK_DOOM_TEXDEF_PERSIST__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/doom/DoomPatchNames.h"
#include "vsdk/toolkit/media/doom/DoomTextureDefinition.h"

class PersistenceElement;
class PersistenceLabel;

/**
Reads the names of the patches (PNAMES: a count and names of 8 characters)
and the definitions of the wall textures (TEXTURE1, TEXTURE2: a count, the
offset of each texture, and the textures). A texture has a name, a flag of
masked, a width and a height, in Doom, Heretic and Hexen an unused int, a
count of patches and the patches: the origin, the index in PNAMES and, but
in Strife, two unused shorts. The format of Strife is recognized by the
sizes of the records, the distances between the offsets. Each field is read
on its own, inside the labels of the textures and the patches, whose texts
tell the index of each patch with its name in PNAMES. A lump that does not
follow the format throws java::IOException.

C++ port of Java's `vsdk.toolkit.io.image.doom.DoomTextureDefinitionPersistence`.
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
    enum { COUNT_SIZE = 4 };
    enum { OFFSET_SIZE = 4 };
    enum { TEXTURE_NAME_SIZE = 8 };

    /// BORROW: string constant; never deleted.
    static const char *const PATCH_NAMES_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const NAMES_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const TEXTURES_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const TEXTURE_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const OFFSETS_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const PLACEMENTS_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const PLACEMENT_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const PATCH_INDEX_TYPE;

    DoomTextureDefinitionPersistence();

    /**
    Whether the textures follow each other with the given sizes of records
    @param ends the offset of each texture but the first one and, optionally, the end of the last one
    */
    static BOOLEAN hasSizes(const ArrayList<long> &ends, long firstOffset, long textureSize, long patchSize);

    /**
    Whether the records of the textures have the sizes of Strife; those of Doom are taken when both ones fit

    C++ port note: with an offset out of the lump it is FALSE, so that the
    distances between the offsets fit in a long of 32 bits; that lump is not
    read anyway
    */
    static BOOLEAN isStrife(const ArrayList<long> &offsets, long length);

    /**
    Writes the problem and gives FALSE
    */
    /// BORROW: `messageRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN fail(const char *messageRef, String *outProblemRef);

    /**
    C++ port note: FALSE, with the problem, for a read of the element that failed
    */
    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN check(int status, String *outProblemRef);

    /// BORROW: `outNamesRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importPatchNamesFields(PersistenceElement &in, long length, DoomPatchNames *outNamesRef,
                                          String *outProblemRef);

    /// BORROW: `outTexturesRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importTextureDefinitionsFields(PersistenceElement &in, long start, long length,
                                                  const DoomPatchNames &patchNames,
                                                  ArrayList<DoomTextureDefinition> *outTexturesRef, String *outProblemRef);

    /**
    @param start the position of the lump in the element
    @param offsets the position of each texture in the lump
    */
    /// BORROW: `outTexturesRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importTextures(PersistenceElement &in, long start, long length, const ArrayList<long> &offsets,
                                  const DoomPatchNames &patchNames, ArrayList<DoomTextureDefinition> *outTexturesRef,
                                  String *outProblemRef);

    /**
    @param room the bytes of the lump after the fields of the texture, where its patches are
    */
    /// BORROW: `outTextureRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importTexture(PersistenceElement &in, long room, BOOLEAN strife, const DoomPatchNames &patchNames,
                                 DoomTextureDefinition *outTextureRef, String *outProblemRef);

    /**
    The patches of a texture. Each one is read inside its label, whose text is its name and its place
    */
    /// BORROW: `outPatchesRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importPlacements(PersistenceElement &in, int patchCount, BOOLEAN strife,
                                    const DoomPatchNames &patchNames, ArrayList<DoomPatchPlacement> *outPatchesRef,
                                    String *outProblemRef);

    /**
    C++ port note: the fields of a patch, read in the loop of importPlacements in the cpp port
    */
    /// BORROW: `patchLabelRef`, `outPatchRef`, `outProblemRef`: valid during the call; never
    /// deleted here.
    static BOOLEAN importPlacement(PersistenceElement &in, PersistenceLabel *patchLabelRef, BOOLEAN strife,
                                   const DoomPatchNames &patchNames, DoomPatchPlacement *outPatchRef,
                                   String *outProblemRef);

  public:
    /**
    The table of PNAMES, field by field; FALSE for a lump that has not the names that it counts
    */
    /// BORROW: `outNamesRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importPatchNames(PersistenceElement &in, long length, DoomPatchNames *outNamesRef,
                                    String *outProblemRef);

    /**
    The textures of a lump, field by field
    @param patchNames the table of PNAMES, which gives the names of the patches
    */
    /// BORROW: `outTexturesRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importTextureDefinitions(PersistenceElement &in, long length, const DoomPatchNames &patchNames,
                                            ArrayList<DoomTextureDefinition> *outTexturesRef, String *outProblemRef);
};

#endif
