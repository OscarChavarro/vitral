#include "vsdk/toolkit/io/image/doom/DoomLumpBytes.h"
#include "vsdk/toolkit/io/sound/DmxSoundPersistence.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"


PcmSound *DmxSoundPersistence::importSound(PersistenceElement &in, long length, String *outProblemRef)
{
    long i;
    String problem;
    const DoomLumpBytes lump(in, length, "DmxSoundPersistence", "vsdk.toolkit.media.sound.PcmSound", "sound", &problem);

    if (lump.hasFailed())
    {
        *outProblemRef = problem;
        return NULL;
    }
    if (lump.size() < HEADER_SIZE || lump.readUnsignedByte(0) != DIGITIZED || lump.readUnsignedByte(1) != 0)
    {
        return NULL;
    }
    const long sampleRate = lump.readUnsignedByte(2) | (lump.readUnsignedByte(3) << 8);
    unsigned long samples = 0;
    for (i = 7; i >= 4; i--)
    {
        samples = (samples << 8) | ((unsigned long)(lump.readUnsignedByte(i)));
    }
    if (samples > ((unsigned long)(lump.size() - HEADER_SIZE)) || samples <= SHORTEST)
    {
        return NULL;
    }
    ArrayList<unsigned char> data;
    const long last = HEADER_SIZE + ((long)(samples)) - PADDING;
    for (i = HEADER_SIZE + PADDING; i < last; i++)
    {
        data.add(((unsigned char)(lump.readUnsignedByte(i))));
    }
    return new PcmSound(sampleRate, 1, 8, data);
}
