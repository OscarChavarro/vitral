#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/sound/DmxPcSpeakerPersistence.h"
#include "vsdk/toolkit/io/sound/DmxSoundPersistence.h"
#include "vsdk/toolkit/io/sound/doom/DoomSoundLumpPersistence.h"
#include "vsdk/toolkit/media/doom/DoomSoundLump.h"
#include "vsdk/toolkit/media/sound/PcSpeakerSound.h"
#include "vsdk/toolkit/media/sound/PcSpeakerSoundSynthesizer.h"

const long DoomSoundLumpPersistence::PC_SPEAKER_SAMPLE_RATE = 44100L;

DoomSoundLump *DoomSoundLumpPersistence::importSoundLump(PersistenceElement &in, long length,
                                                         const String &name, String *outProblemRef)
{
    if (name.startsWith("DP"))
    {
        /// OWN: deleted in this function.
        const PcSpeakerSound *speaker = DmxPcSpeakerPersistence::importSound(in, length, outProblemRef);
        if (speaker == NULL)
        {
            return NULL;
        }
        /// OWN: deleted in this function.
        const PcmSound *waves = PcSpeakerSoundSynthesizer::toPcmSound(*speaker, PC_SPEAKER_SAMPLE_RATE);
        String description("PC speaker, ");
        description += String::valueOf(speaker->getLength());
        description += " tones";
        /// OWN: returned to the caller.
        DoomSoundLump *lump = new DoomSoundLump(name, *waves, description);
        delete waves;
        delete speaker;
        return lump;
    }
    /// OWN: deleted in this function.
    const PcmSound *sound = DmxSoundPersistence::importSound(in, length, outProblemRef);
    if (sound == NULL)
    {
        return NULL;
    }
    /// OWN: returned to the caller.
    DoomSoundLump *lump = new DoomSoundLump(name, *sound, sound->describeFormat());
    delete sound;
    return lump;
}
