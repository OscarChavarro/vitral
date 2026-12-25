#ifndef __VSDK_DOOM_SOUND_LUMP_PERS__
#define __VSDK_DOOM_SOUND_LUMP_PERS__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

class DoomSoundLump;
class PersistenceElement;

/**
Reads a sound lump of Doom as samples that can be played, whatever its kind:
a digitized one (DS*) with `DmxSoundPersistence`, and one of the PC speaker
(DP*) with `DmxPcSpeakerPersistence` and the square waves of
`PcSpeakerSoundSynthesizer`

C++ port of Java's `vsdk.toolkit.io.sound.doom.DoomSoundLumpPersistence`.
*/
class DoomSoundLumpPersistence
{
  public:
    /// The sample rate of the square waves of the PC speaker
    static const long PC_SPEAKER_SAMPLE_RATE;

    /**
    The sound of the next length bytes, the ones of the lump of a name, owned
    by the caller, or null when DMX does not play it.

    C++ port note: without exceptions (Turbo C++ 3.0), NULL with the message
    of the IOException of the cpp port in `outProblemRef` when they can not be
    read; NULL with `outProblemRef` unchanged when DMX does not play it.
    */
    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static DoomSoundLump *importSoundLump(PersistenceElement &in, long length, const String &name,
                                          String *outProblemRef);
};

#endif
