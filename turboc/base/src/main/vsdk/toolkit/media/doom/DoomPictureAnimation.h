#ifndef __DOOM_PICTURE_ANIMATION__
#define __DOOM_PICTURE_ANIMATION__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"

/**
An animation of the Doom engine: the names of the flats or of the wall textures that take turns, in their order. Every
place of the map that shows one of them shows the next one after some tics, and the first one after the last one, so
that each place starts with the picture it names.

C++ port of Java's `vsdk.toolkit.media.doom.DoomPictureAnimation`.
C++ port note: the default one, which the lists need, has no frames.
*/
class DoomPictureAnimation {
  private:
    BOOLEAN flat;
    ArrayList<String> names;
    long ticsPerFrame;

  public:
    // Only used by ArrayList
    DoomPictureAnimation();

    /**
    @param inFlat whether its pictures are flats or wall textures
    @param inNames the names of its frames, at least one
    @param inTicsPerFrame how long each frame is shown, in tics, at least 1
    */
    DoomPictureAnimation(BOOLEAN inFlat, const ArrayList<String> &inNames, long inTicsPerFrame);

    BOOLEAN isFlat() const;
    const ArrayList<String> &getNames() const;
    long getTicsPerFrame() const;

    /**
    The frame with a name, looked for without case, or -1
    */
    long indexOf(const String &name) const;

    /**
    The picture that a place which names one of the frames shows at a tic, from 0; the same name when it is not a frame
    */
    String getNameAt(const String &name, long tic) const;
};

#endif
