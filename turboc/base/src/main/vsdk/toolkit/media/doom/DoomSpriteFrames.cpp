#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/doom/DoomSpriteFrames.h"

long DoomSpriteFrames::find(const String &name) const
{
    for (long i = 0; i < getCount(); i++)
    {
        if (names.get(i).equalsIgnoreCase(name))
        {
            return i;
        }
    }
    return -1;
}
