#include "vsdk/toolkit/media/doom/DoomTextureLump.h"

#include "vsdk/toolkit/media/doom/DoomPictureAnimationRange.h"

constexpr int DoomTextureLump::FLAT;
constexpr int DoomTextureLump::WALL_PATCH;

DoomTextureLump::DoomTextureLump(const java::String &inName, int inKind, int inByteSize,
                                 const java::String &inAnimationName,
                                 const java::ArrayList<java::String> &inFrameNames,
                                 const java::ArrayList<java::String> &inFrameTextures,
                                 const java::ArrayList<DoomPicture> &inFrames, int inOwnFrame)
    : name(inName), kind(inKind), byteSize(inByteSize), animationName(inAnimationName), frameNames(inFrameNames),
      frameTextures(inFrameTextures), frames(inFrames), ownFrame(inOwnFrame), none()
{
}

const java::String &DoomTextureLump::getName() const
{
    return name;
}

int DoomTextureLump::getKind() const
{
    return kind;
}

java::String DoomTextureLump::getKindName() const
{
    return kind == FLAT ? "FLAT" : "WALL PATCH";
}

int DoomTextureLump::getByteSize() const
{
    return byteSize;
}

const DoomPicture &DoomTextureLump::getPicture() const
{
    return ownFrame >= 0 && ownFrame < frames.size() ? frames.get(ownFrame) : none;
}

int DoomTextureLump::getWidth() const
{
    return getPicture().getWidth();
}

int DoomTextureLump::getHeight() const
{
    return getPicture().getHeight();
}

bool DoomTextureLump::isAnimated() const
{
    return !animationName.isEmpty() && frames.size() > 1;
}

const java::String &DoomTextureLump::getAnimationName() const
{
    return animationName;
}

int DoomTextureLump::getFrameCount() const
{
    return frames.size();
}

int DoomTextureLump::getOwnFrame() const
{
    return ownFrame;
}

const DoomPicture &DoomTextureLump::getFrame(int frame) const
{
    return frames.get(frame);
}

const java::String &DoomTextureLump::getFrameName(int frame) const
{
    return frameNames.get(frame);
}

java::String DoomTextureLump::getFrameTexture(int frame) const
{
    return frame < frameTextures.size() ? frameTextures.get(frame) : java::String("");
}

int DoomTextureLump::getFrameAt(long long tic) const
{
    const int count = frames.size();
    if (count <= 1)
    {
        return ownFrame;
    }
    const long long steps = (tic > 0 ? tic : 0) / DoomPictureAnimationRangeUtil::TICS_PER_FRAME;
    return static_cast<int>((ownFrame + steps) % count);
}
