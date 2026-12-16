#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/doom/DoomPictureAnimation.h"

#include "java/util/ArrayList.txx"

DoomPictureAnimation::DoomPictureAnimation()
    : flat(FALSE), names(), ticsPerFrame(1)
{
}

DoomPictureAnimation::DoomPictureAnimation(BOOLEAN inFlat, const ArrayList<String> &inNames, long inTicsPerFrame)
    : flat(inFlat), names(inNames), ticsPerFrame(inTicsPerFrame)
{
}

BOOLEAN DoomPictureAnimation::isFlat() const
{
    return flat;
}

const ArrayList<String> &DoomPictureAnimation::getNames() const
{
    return names;
}

long DoomPictureAnimation::getTicsPerFrame() const
{
    return ticsPerFrame;
}

long DoomPictureAnimation::indexOf(const String &name) const
{
    long i;

    for ( i = 0; i < names.size(); i++ ) {
        if ( names.get(i).equalsIgnoreCase(name) ) {
            return i;
        }
    }
    return -1;
}

String DoomPictureAnimation::getNameAt(const String &name, long tic) const
{
    const long index = indexOf(name);

    if ( index < 0 ) {
        return name;
    }
    return names.get((index + tic / ticsPerFrame) % (long)names.size());
}
