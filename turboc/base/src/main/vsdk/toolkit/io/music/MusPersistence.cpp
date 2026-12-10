#include "vsdk/toolkit/io/image/doom/DoomLumpBytes.h"
#include "vsdk/toolkit/io/music/MusPersistence.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"

const long MusPersistence::CONTROLLERS[15] = { 0x00, 0x20, 0x01, 0x07, 0x0A, 0x0B, 0x5B, 0x5D,
                                               0x40, 0x43, 0x78, 0x7B, 0x7E, 0x7F, 0x79 };


MusPersistence::MusPersistence()
    : queuedTime(0)
{
    for (long i = 0; i < CHANNELS; i++)
    {
        velocities[i] = 127;
    }
}

MusPersistence::Conversion::Conversion(MusPersistence &inReader, const DoomLumpBytes &inLump, long start)
    : reader(inReader), lump(inLump), position(start), track()
{
    for (long i = 0; i < CHANNELS; i++)
    {
        channelMap[i] = -1;
    }
}

BOOLEAN MusPersistence::Conversion::getByte(long &value)
{
    if (position >= lump.size())
    {
        return FALSE;
    }
    value = lump.readUnsignedByte(position++);
    return TRUE;
}

void MusPersistence::Conversion::put(long value)
{
    track.add(((unsigned char)(value & 0xFF)));
}

/**
The delay as a number of variable length, from its high 7 bits
*/
void MusPersistence::Conversion::writeTime()
{
    unsigned long time = reader.queuedTime;
    unsigned long buffer = time & 0x7F;
    while ((time >>= 7) != 0)
    {
        // C++ port note: the shifts and the sums wrap in 32 bits, as the
        // ones of the unsigned int of the cpp port
        buffer = (buffer << 8) & 0xFFFFFFFFUL;
        buffer |= ((time & 0x7F) | 0x80);
    }
    for (;;)
    {
        put(((long)(buffer & 0xFF)));
        if ((buffer & 0x80) == 0)
        {
            break;
        }
        buffer >>= 8;
    }
    reader.queuedTime = 0;
}

void MusPersistence::Conversion::writeEvent(long status, long first)
{
    writeTime();
    put(status);
    put(first);
}

void MusPersistence::Conversion::writeEvent(long status, long first, long second)
{
    writeEvent(status, first);
    put(second);
}

void MusPersistence::Conversion::writePressKey(long channel, long key, long velocity)
{
    writeEvent(MIDI_PRESS_KEY | channel, key & 0x7F, velocity & 0x7F);
}

void MusPersistence::Conversion::writeReleaseKey(long channel, long key)
{
    writeEvent(MIDI_RELEASE_KEY | channel, key & 0x7F, 0);
}

void MusPersistence::Conversion::writePitchWheel(long channel, long wheel)
{
    writeEvent(MIDI_PITCH_WHEEL | channel, wheel & 0x7F, (wheel >> 7) & 0x7F);
}

void MusPersistence::Conversion::writeChangePatch(long channel, long patch)
{
    writeEvent(MIDI_CHANGE_PATCH | channel, patch & 0x7F);
}

/**
The values of MUS have 8 bits, but MIDI ones have 7
*/
void MusPersistence::Conversion::writeController(long channel, long control, long value)
{
    writeEvent(MIDI_CHANGE_CONTROLLER | channel, control & 0x7F, (value & 0x80) != 0 ? 0x7F : value);
}

void MusPersistence::Conversion::writeChangeController(long channel, long control, long value)
{
    writeController(channel, control, value);
}

void MusPersistence::Conversion::writeEndTrack()
{
    writeTime();
    put(0xFF);
    put(0x2F);
    put(0x00);
}

/**
The channel after the highest one given, but the percussion one
*/
long MusPersistence::Conversion::allocateMidiChannel() const
{
    long highest = -1;
    for (long i = 0; i < CHANNELS; i++)
    {
        highest = channelMap[i] > highest ? channelMap[i] : highest;
    }
    const long channel = highest + 1;
    return channel == MIDI_PERCUSSION ? channel + 1 : channel;
}

/**
The first time that a channel is used, all its notes go off (the "D_DDTBLU disease")
*/
long MusPersistence::Conversion::getMidiChannel(long musChannel)
{
    if (musChannel == MUS_PERCUSSION)
    {
        return MIDI_PERCUSSION;
    }
    if (channelMap[musChannel] == -1)
    {
        channelMap[musChannel] = allocateMidiChannel();
        writeController(channelMap[musChannel], ALL_NOTES_OFF, 0);
    }
    return channelMap[musChannel];
}

BOOLEAN MusPersistence::convert(Conversion &conversion)
{
    BOOLEAN scoreEnd = FALSE;
    while (!scoreEnd)
    {
        // A block of events, up to the one with its high bit set
        for (;;)
        {
            long descriptor = 0;
            if (!conversion.getByte(descriptor))
            {
                return FALSE;
            }
            const long channel = conversion.getMidiChannel(descriptor & 0x0F);
            long first = 0;
            long second = 0;
            switch (descriptor & 0x70)
            {
                case RELEASE_KEY:
                    if (!conversion.getByte(first))
                    {
                        return FALSE;
                    }
                    conversion.writeReleaseKey(channel, first);
                    break;
                case PRESS_KEY:
                    if (!conversion.getByte(first))
                    {
                        return FALSE;
                    }
                    if ((first & 0x80) != 0)
                    {
                        if (!conversion.getByte(second))
                        {
                            return FALSE;
                        }
                        velocities[channel] = ((unsigned char)(second & 0x7F));
                    }
                    conversion.writePressKey(channel, first, velocities[channel]);
                    break;
                case PITCH_WHEEL:
                    // A pitch wheel at the end of the score is not written
                    if (conversion.getByte(first))
                    {
                        conversion.writePitchWheel(channel, first * 64);
                    }
                    break;
                case SYSTEM_EVENT:
                    if (!conversion.getByte(first) || first < 10 || first > 14)
                    {
                        return FALSE;
                    }
                    conversion.writeChangeController(channel, CONTROLLERS[first], 0);
                    break;
                case CHANGE_CONTROLLER:
                    if (!conversion.getByte(first) || !conversion.getByte(second))
                    {
                        return FALSE;
                    }
                    if (first == 0)
                    {
                        conversion.writeChangePatch(channel, second);
                    }
                    else if (first > 9)
                    {
                        return FALSE;
                    }
                    else
                    {
                        conversion.writeChangeController(channel, CONTROLLERS[first], second);
                    }
                    break;
                case SCORE_END:
                    scoreEnd = TRUE;
                    break;
                default:
                    return FALSE;
            }
            if ((descriptor & 0x80) != 0)
            {
                break;
            }
            if (scoreEnd)
            {
                break;
            }
        }
        // The delay after the block
        if (!scoreEnd)
        {
            unsigned long delay = 0;
            long value = 0x80;
            while ((value & 0x80) != 0)
            {
                if (!conversion.getByte(value))
                {
                    return FALSE;
                }
                delay = (delay * 128 + ((unsigned long)(value & 0x7F))) & 0xFFFFFFFFUL;
            }
            queuedTime = (queuedTime + delay) & 0xFFFFFFFFUL;
        }
    }
    conversion.writeEndTrack();
    return TRUE;
}

/**
C++ port note: without exceptions (Turbo C++ 3.0), NULL with the message of
the IOException of the cpp port in `outProblem` when the lump can not be
read; NULL with `outProblem` unchanged when it is not music, as the cpp port
*/
MidiSequence *MusPersistence::importMus(PersistenceElement &in, long length, String *outProblem)
{
    String problem;
    const DoomLumpBytes lump(in, length, "MusPersistence", "vsdk.toolkit.media.music.MidiSequence", "sequence",
                             &problem);

    if (lump.hasFailed())
    {
        *outProblem = problem;
        return NULL;
    }
    if (lump.size() < HEADER_SIZE)
    {
        return NULL;
    }
    const long scoreStart = lump.readUnsignedByte(6) | (lump.readUnsignedByte(7) << 8);
    if (scoreStart >= lump.size())
    {
        return NULL;
    }
    Conversion conversion(*this, lump, scoreStart);
    if (!convert(conversion))
    {
        return NULL;
    }
    ArrayList<ArrayList<unsigned char> > tracks;
    tracks.add(conversion.getTrack());
    return new MidiSequence(MidiSequence::ONE_TRACK, DIVISION, tracks);
}
