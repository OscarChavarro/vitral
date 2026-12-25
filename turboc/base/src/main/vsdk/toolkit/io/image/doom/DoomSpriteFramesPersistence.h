#ifndef __VSDK_DOOM_SPRITES_PERSIST__
#define __VSDK_DOOM_SPRITES_PERSIST__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"
#include "vsdk/toolkit/media/doom/DoomSpriteFrames.h"

class PersistenceElement;

/**
Reads, from the element that holds a whole WAD file, the frames of some sprites (DoomSpriteFrames): the pictures
between S_START and S_END (or SS_START and SS_END) whose names start with the name of one of the sprites. As in the
engine, the last lump of a name counts. A lump that can not be read throws java::IOException.
*/
class DoomSpriteFramesPersistence
{
  public:
    /**
    The frames of the sprites of the names (4 letters each: PISG), owned by the caller

    C++ port note: NULL, with the message of the IOException of the cpp
    port in `outProblemRef`, when a lump can not be read (Turbo C++ 3.0 has no
    exceptions)
    */
    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static DoomSpriteFrames *importSpriteFrames(PersistenceElement &wad, const WadDirectory &directory,
                                                const ArrayList<String> &sprites, String *outProblemRef);
};

#endif
