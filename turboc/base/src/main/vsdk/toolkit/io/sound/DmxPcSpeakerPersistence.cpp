#include "vsdk/toolkit/io/image/doom/DoomLumpBytes.h"
#include "vsdk/toolkit/io/sound/DmxPcSpeakerPersistence.h"
#include "vsdk/toolkit/media/sound/PcSpeakerSound.h"


PcSpeakerSound *DmxPcSpeakerPersistence::importSound(PersistenceElement &in, long length, String *outProblemRef)
{
    String problem;
    const DoomLumpBytes lump(in, length, "DmxPcSpeakerPersistence", "vsdk.toolkit.media.sound.PcSpeakerSound",
                             "sound", &problem);

    if (lump.hasFailed())
    {
        *outProblemRef = problem;
        return NULL;
    }
    if (lump.size() < HEADER_SIZE || lump.readUnsignedByte(0) != PC_SPEAKER || lump.readUnsignedByte(1) != 0)
    {
        return NULL;
    }
    const long count = lump.readUnsignedByte(2) | (lump.readUnsignedByte(3) << 8);
    if (count > lump.size() - HEADER_SIZE)
    {
        return NULL;
    }
    ArrayList<unsigned char> tones;
    for (long i = 0; i < count; i++)
    {
        tones.add(((unsigned char)(lump.readUnsignedByte(HEADER_SIZE + i))));
    }
    return new PcSpeakerSound(tones);
}
