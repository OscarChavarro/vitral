#ifndef __VSDK_DOOM_PICTURE_PERSIST__
#define __VSDK_DOOM_PICTURE_PERSIST__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"

class PersistenceElement;

/**
Reads the images of the Doom engine:
- a picture (patches and sprites): width, height, left and top offsets (4
  shorts), the offset of each column in the lump (ints), and each column as
  posts: the row of the post (a byte, 255 ends the column), its length, a
  padding byte, its texels and another padding byte;
- a flat: rows of 64 texels, without transparent texels.
A lump that is not an image throws java::IOException.

C++ port note: without exceptions (Turbo C++ 3.0), a reader returns FALSE
and writes the message of the IOException of the cpp port in `outProblem`.
*/
class DoomPicturePersistence
{
  public:
    enum { FLAT_WIDTH = 64 };
    // The largest width and height of a picture
    enum { MAXIMUM_SIZE = 4096 };

    /// BORROW: `outPictureRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importPicture(PersistenceElement &in, long length, DoomPicture *outPictureRef,
                                 String *outProblemRef);
    /// BORROW: `outPictureRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importFlat(PersistenceElement &in, long length, DoomPicture *outPictureRef, String *outProblemRef);
};

#endif
