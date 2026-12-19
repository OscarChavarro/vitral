#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/doom/DoomTextureLump.h"

#include "vsdk/toolkit/media/doom/DoomPictureAnimationRange.h"

DoomTextureLump::DoomTextureLump(const String &inName, long inKind, long inByteSize, const String &inAnimationName,
                                 const ArrayList<String> &inFrameNames, const ArrayList<String> &inFrameTextures,
                                 const ArrayList<DoomPicture> &inFrames, long inOwnFrame)
    : name(inName), kind(inKind), byteSize(inByteSize), animationName(inAnimationName), frameNames(inFrameNames),
      frameTextures(inFrameTextures), frames(inFrames), ownFrame(inOwnFrame), angle(0), frameMirrored(), none()
{
}

DoomTextureLump::DoomTextureLump(const String &inName, long inKind, long inByteSize, const String &inAnimationName,
                                 const ArrayList<String> &inFrameNames, const ArrayList<String> &inFrameTextures,
                                 const ArrayList<DoomPicture> &inFrames, long inOwnFrame, long inAngle,
                                 const ArrayList<BOOLEAN> &inFrameMirrored)
    : name(inName), kind(inKind), byteSize(inByteSize), animationName(inAnimationName), frameNames(inFrameNames),
      frameTextures(inFrameTextures), frames(inFrames), ownFrame(inOwnFrame), angle(inAngle),
      frameMirrored(inFrameMirrored), none()
{
}

const String &DoomTextureLump::getName() const
{
    return name;
}

long DoomTextureLump::getKind() const
{
    return kind;
}

String DoomTextureLump::getKindName() const
{
    if ( kind == FLAT ) {
        return String("FLAT");
    }
    if ( kind == WALL_PATCH ) {
        return String("WALL PATCH");
    }
    if ( kind == SPRITE ) {
        return String("SPRITE");
    }
    if ( kind == HUD ) {
        return String("HUD");
    }
    if ( kind == GUI ) {
        return String("GUI");
    }
    return String("FONT");
}

long DoomTextureLump::getByteSize() const
{
    return byteSize;
}

const DoomPicture &DoomTextureLump::getPicture() const
{
    if ( ownFrame >= 0 && ownFrame < frames.size() ) {
        return frames.get(ownFrame);
    }
    return none;
}

long DoomTextureLump::getWidth() const
{
    return getPicture().getWidth();
}

long DoomTextureLump::getHeight() const
{
    return getPicture().getHeight();
}

BOOLEAN DoomTextureLump::isAnimated() const
{
    return !animationName.isEmpty() && frames.size() > 1;
}

const String &DoomTextureLump::getAnimationName() const
{
    return animationName;
}

long DoomTextureLump::getFrameCount() const
{
    return frames.size();
}

long DoomTextureLump::getOwnFrame() const
{
    return ownFrame;
}

const DoomPicture &DoomTextureLump::getFrame(long frame) const
{
    return frames.get(frame);
}

const String &DoomTextureLump::getFrameName(long frame) const
{
    return frameNames.get(frame);
}

String DoomTextureLump::getFrameTexture(long frame) const
{
    if ( frame < frameTextures.size() ) {
        return frameTextures.get(frame);
    }
    return String("");
}

long DoomTextureLump::getAngle() const
{
    return angle;
}

BOOLEAN DoomTextureLump::isFrameMirrored(long frame) const
{
    return frame < frameMirrored.size() && frameMirrored.get(frame);
}

String DoomTextureLump::getFrameLetter(long frame) const
{
    const String &frameName = frameNames.get(frame);
    const int place = isFrameMirrored(frame) ? 6 : 4;

    if ( kind != SPRITE || frameName.length() <= place ) {
        return String("");
    }
    return frameName.substring(place, place + 1);
}

long DoomTextureLump::getFrameAt(long tic) const
{
    const long count = frames.size();
    long steps;

    if ( count <= 1 ) {
        return ownFrame;
    }
    steps = (tic > 0 ? tic : 0) / DoomPictureAnimationRange::TICS_PER_FRAME;
    return (ownFrame + steps) % count;
}
