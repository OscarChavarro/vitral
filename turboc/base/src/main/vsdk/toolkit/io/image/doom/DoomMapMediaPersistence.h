#ifndef __VSDK_DOOM_MAP_MEDIA_PERSIST__
#define __VSDK_DOOM_MAP_MEDIA_PERSIST__

#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"
#include "vsdk/toolkit/media/doom/DoomMapMedia.h"
#include "vsdk/toolkit/media/doom/DoomTextureDefinition.h"

class PersistenceElement;

/**
Reads, from the element that holds a whole WAD file, the images that a map
shows (DoomMapMedia): the palette (PLAYPAL), the wall textures its sides
name, composed from their patches (PNAMES, TEXTURE1, TEXTURE2), the flats
its sectors name (lumps between F_START and F_END, or FF_START and FF_END),
but the flat of the sky, that is not drawn, and the sky texture of the map.
The textures that the map may show later (the other texture of each of its
switches) are given apart.
As in the engine, the first definition of a texture counts, and a patch is
the last lump of its name. A lump that can not be read throws
java::IOException.

C++ port note: without exceptions (Turbo C++ 3.0), an operation that fails
returns FALSE (NULL for importMedia) and writes the message of the
IOException of the cpp port in `outProblem`.
*/
class DoomMapMediaPersistence
{
  private:
    static BOOLEAN seekLump(PersistenceElement &wad, const WadLump &lump, String *outProblem);

    /**
    Adds the name, once, when it names something
    */
    static void addName(ArrayList<String> &names, const String &name);

    /**
    The definitions of TEXTURE1 and then of TEXTURE2, when the WAD has them
    */
    static BOOLEAN importDefinitions(PersistenceElement &wad, const WadDirectory &directory,
                                     ArrayList<DoomTextureDefinition> *outDefinitions, String *outProblem);

    /**
    The texture of the name, composed from its patches; empty when it is not defined
    */
    static BOOLEAN importTexture(PersistenceElement &wad, const WadDirectory &directory,
                                 const ArrayList<DoomTextureDefinition> &definitions, const String &name,
                                 DoomPicture *outTexture, String *outProblem);

    /**
    The index of the last flat of the name, between the markers of the flats, or -1
    */
    static long findFlat(const WadDirectory &directory, const String &name);

  public:
    /**
    The media of the map, owned by the caller
    */
    static DoomMapMedia *importMedia(PersistenceElement &wad, const WadDirectory &directory, const DoomMap &map,
                                     String *outProblem);
    /**
    The same, with the textures of the sides and the other textures given
    */
    static DoomMapMedia *importMedia(PersistenceElement &wad, const WadDirectory &directory, const DoomMap &map,
                                     const ArrayList<String> &otherTextureNames, String *outProblem);
};

#endif
