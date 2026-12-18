#ifndef __VSDK_DOOM_TEXTURE_LUMP__
#define __VSDK_DOOM_TEXTURE_LUMP__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/doom/DoomPicture.h"

/**
A texture of a WAD file of the Doom engine seen as its lump: a flat (a lump between F_START and F_END) or a patch of the
walls (a lump between P_START and P_END, a piece of the wall textures that TEXTURE1 and TEXTURE2 put together), with
its name, its size in bytes and its picture. When it takes part in an animation of the engine
(DoomPictureAnimationRange), it also has the pictures of all the frames of the animation, in their order, and the place
of its own among them: a flat is a frame of the animations of the flats, and a patch is the patch at the same place of
each wall texture of an animation of the walls (WALL57_2 of SLADRIP1, WALL57_3 of SLADRIP2, WALL57_4 of SLADRIP3).

C++ port of Java's `vsdk.toolkit.media.doom.DoomTextureLump`.
C++ port note: getPicture gives an empty picture of its own (`none`) where Java makes a new one.
*/
class DoomTextureLump
{
  public:
    static constexpr int FLAT = 0;
    static constexpr int WALL_PATCH = 1;

  private:
    java::String name;
    int kind;
    int byteSize;
    java::String animationName;
    java::ArrayList<java::String> frameNames;
    java::ArrayList<java::String> frameTextures;
    java::ArrayList<DoomPicture> frames;
    int ownFrame;
    DoomPicture none;

  public:
    /**
    @param inName the name of the lump
    @param inKind FLAT or WALL_PATCH
    @param inByteSize the size of the lump, in bytes
    @param inAnimationName the name of the animation (DoomPictureAnimationRangeUtil::name), or "" for none
    @param inFrameNames the name of the lump of each frame; its own name alone without an animation
    @param inFrameTextures the wall texture of each frame, for a patch of an animation of the walls; empty otherwise
    @param inFrames the picture of each frame, as many as inFrameNames
    @param inOwnFrame the frame of the lump itself
    */
    DoomTextureLump(const java::String &inName, int inKind, int inByteSize, const java::String &inAnimationName,
                    const java::ArrayList<java::String> &inFrameNames,
                    const java::ArrayList<java::String> &inFrameTextures,
                    const java::ArrayList<DoomPicture> &inFrames, int inOwnFrame);

    const java::String &getName() const;
    int getKind() const;

    /**
    The kind as the HUD tells it: "FLAT" or "WALL PATCH"
    */
    java::String getKindName() const;

    int getByteSize() const;

    /**
    The picture of the lump itself
    */
    const DoomPicture &getPicture() const;

    int getWidth() const;
    int getHeight() const;

    /**
    Whether it takes part in an animation of more than one frame
    */
    bool isAnimated() const;

    const java::String &getAnimationName() const;
    int getFrameCount() const;
    int getOwnFrame() const;
    const DoomPicture &getFrame(int frame) const;
    const java::String &getFrameName(int frame) const;

    /**
    The wall texture of a frame, for a patch of an animation of the walls, or ""
    */
    java::String getFrameTexture(int frame) const;

    /**
    The frame shown at a tic of the animation, from 0: the animation starts at the lump itself and goes to the next
    frame every DoomPictureAnimationRangeUtil::TICS_PER_FRAME tics, as the engine does in each place that shows the
    lump
    */
    int getFrameAt(long long tic) const;
};

#endif
