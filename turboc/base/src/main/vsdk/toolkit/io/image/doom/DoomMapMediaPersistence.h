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
When the map shows a frame of an animation of the engine
(DoomPictureAnimationRange), all the frames of the animation are read.
As in the engine, the first definition of a texture counts, and a patch is
the last lump of its name. A lump that can not be read throws
java::IOException.

C++ port note: without exceptions (Turbo C++ 3.0), an operation that fails
returns FALSE (NULL for importMedia) and writes the message of the
IOException of the cpp port in `outProblem`. Java's `indexFlats` (a map of
the names of the flats) is findFlat, which looks for one name; findFlat,
findDefinition and importDefinitions are public, for
DoomTextureLumpPersistence.
*/
class DoomMapMediaPersistence
{
  private:
    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN seekLump(PersistenceElement &wad, const WadLump &lump, String *outProblemRef);

    /**
    Adds the name, once, when it names something
    */
    static void addName(ArrayList<String> &names, const String &name);

    /**
    The texture of the name, composed from its patches; empty when it is not defined
    */
    /// BORROW: `outTextureRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importTexture(PersistenceElement &wad, const WadDirectory &directory,
                                 const ArrayList<DoomTextureDefinition> &definitions, const String &name,
                                 DoomPicture *outTextureRef, String *outProblemRef);

    /**
    The animation that takes the pictures from the first to the last in a list of names, with its names added to those
    of the map, when the map has one of them; a range that the WAD has not, or with a single picture, gives none
    @param first the place of the first picture in the names of the WAD, or -1
    @param last the place of the last picture in the names of the WAD, or -1
    */
    static void addAnimation(ArrayList<DoomPictureAnimation> &animations, BOOLEAN flat,
                             const ArrayList<String> &namesOfTheWad, long first, long last,
                             ArrayList<String> &namesOfTheMap);

    /**
    Adds the animations of the wall textures of the map, in the order of their definitions
    */
    static void addTextureAnimations(ArrayList<DoomPictureAnimation> &animations,
                                     const ArrayList<DoomTextureDefinition> &definitions,
                                     ArrayList<String> &textureNames);

    /**
    Adds the animations of the flats of the map, in the order of the directory
    */
    static void addFlatAnimations(ArrayList<DoomPictureAnimation> &animations, const WadDirectory &directory,
                                  ArrayList<String> &flatNames);

  public:
    /**
    The definitions of TEXTURE1 and then of TEXTURE2, when the WAD has them
    */
    /// BORROW: `outDefinitionsRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importDefinitions(PersistenceElement &wad, const WadDirectory &directory,
                                     ArrayList<DoomTextureDefinition> *outDefinitionsRef, String *outProblemRef);

    /**
    The index of the last flat of the name, between the markers of the flats, or -1
    */
    static long findFlat(const WadDirectory &directory, const String &name);

    /**
    The place of the first definition of the name, or -1
    */
    static long findDefinition(const ArrayList<DoomTextureDefinition> &definitions, const String &name);

    /**
    The media of the map, owned by the caller
    */
    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static DoomMapMedia *importMedia(PersistenceElement &wad, const WadDirectory &directory, const DoomMap &map,
                                     String *outProblemRef);
    /**
    The same, with the textures of the sides and the other textures given
    */
    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static DoomMapMedia *importMedia(PersistenceElement &wad, const WadDirectory &directory, const DoomMap &map,
                                     const ArrayList<String> &otherTextureNames, String *outProblemRef);
};

#endif
