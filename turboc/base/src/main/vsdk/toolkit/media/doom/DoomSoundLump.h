#ifndef __VSDK_DOOM_SOUND_LUMP__
#define __VSDK_DOOM_SOUND_LUMP__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"

/**
A sound of a WAD file of the Doom engine seen as its lump, ready to be played
or saved: the name of the lump, its samples and its format in words. A
digitized sound (DS*) has its own samples, and a sound of the PC speaker (DP*)
the square waves of its tones.

C++ port of Java's `vsdk.toolkit.media.doom.DoomSoundLump`.
*/
class DoomSoundLump
{
  private:
    String name;
    PcmSound sound;
    String description;

  public:
    DoomSoundLump(const String &inName, const PcmSound &inSound, const String &inDescription);

    const String &getName() const;
    const PcmSound &getSound() const;
    const String &getDescription() const;

    /**
    The name and the format, as a player shows them
    */
    String describe() const;
};

inline const String &DoomSoundLump::getName() const
{
    return name;
}

inline const PcmSound &DoomSoundLump::getSound() const
{
    return sound;
}

/**
The format of the lump: `11025 Hz, 8 bits, mono`, or `PC speaker, 27 tones`
*/
inline const String &DoomSoundLump::getDescription() const
{
    return description;
}

#endif
