#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/doom/DoomSoundLump.h"

DoomSoundLump::DoomSoundLump(const String &inName, const PcmSound &inSound, const String &inDescription)
    : name(inName), sound(inSound), description(inDescription)
{
}

String DoomSoundLump::describe() const
{
    String text(name);

    text += "  ";
    text += description;
    return text;
}
