#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/sound/DmxPcSpeakerPersistence.h"
#include "vsdk/toolkit/io/sound/DmxSoundPersistence.h"
#include "vsdk/toolkit/io/sound/doom/DoomSoundLumpPersistence.h"
#include "vsdk/toolkit/media/doom/DoomSoundLump.h"
#include "vsdk/toolkit/media/sound/PcSpeakerSound.h"
#include "vsdk/toolkit/media/sound/PcSpeakerSoundSynthesizer.h"

const long DoomSoundLumpPersistence::PC_SPEAKER_SAMPLE_RATE = 44100L;

DoomSoundLump *DoomSoundLumpPersistence::importSoundLump(PersistenceElement &in, long length,
                                                         const String &name, String *outProblem)
{
    if (name.startsWith("DP"))
    {
        const PcSpeakerSound *speaker = DmxPcSpeakerPersistence::importSound(in, length, outProblem);
        if (speaker == NULL)
        {
            return NULL;
        }
        const PcmSound *waves = PcSpeakerSoundSynthesizer::toPcmSound(*speaker, PC_SPEAKER_SAMPLE_RATE);
        String description("PC speaker, ");
        description += String::valueOf(speaker->getLength());
        description += " tones";
        DoomSoundLump *lump = new DoomSoundLump(name, *waves, description);
        delete waves;
        delete speaker;
        return lump;
    }
    const PcmSound *sound = DmxSoundPersistence::importSound(in, length, outProblem);
    if (sound == NULL)
    {
        return NULL;
    }
    DoomSoundLump *lump = new DoomSoundLump(name, *sound, sound->describeFormat());
    delete sound;
    return lump;
}
