#include "vsdk/toolkit/io/image/doom/DoomLumpBytes.h"
#include "vsdk/toolkit/io/music/MusPersistence.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"

constexpr int MusPersistence::CONTROLLERS[];

constexpr int MusPersistence::CHANNELS;
constexpr int MusPersistence::DIVISION;
constexpr int MusPersistence::MUS_PERCUSSION;
constexpr int MusPersistence::MIDI_PERCUSSION;

MusPersistence::MusPersistence()
    : queuedTime(0)
{
    for (int i = 0; i < CHANNELS; i++)
    {
        velocities[i] = 127;
    }
}

MusPersistence::Conversion::Conversion(MusPersistence &inReader, const DoomLumpBytes &inLump, int start)
    : reader(inReader), lump(inLump), position(start), track()
{
    for (int i = 0; i < CHANNELS; i++)
    {
        channelMap[i] = -1;
    }
}

bool MusPersistence::Conversion::getByte(int &value)
{
    if (position >= lump.size())
    {
        return false;
    }
    value = lump.readUnsignedByte(position++);
    return true;
}

void MusPersistence::Conversion::put(int value)
{
    track.add(static_cast<unsigned char>(value & 0xFF));
}

/**
The delay as a number of variable length, from its high 7 bits
*/
void MusPersistence::Conversion::writeTime()
{
    unsigned int time = reader.queuedTime;
    unsigned int buffer = time & 0x7F;
    while ((time >>= 7) != 0)
    {
        buffer <<= 8;
        buffer |= ((time & 0x7F) | 0x80);
    }
    for (;;)
    {
        put(static_cast<int>(buffer & 0xFF));
        if ((buffer & 0x80) == 0)
        {
            break;
        }
        buffer >>= 8;
    }
    reader.queuedTime = 0;
}

void MusPersistence::Conversion::writeEvent(int status, int first)
{
    writeTime();
    put(status);
    put(first);
}

void MusPersistence::Conversion::writeEvent(int status, int first, int second)
{
    writeEvent(status, first);
    put(second);
}

void MusPersistence::Conversion::writePressKey(int channel, int key, int velocity)
{
    writeEvent(MIDI_PRESS_KEY | channel, key & 0x7F, velocity & 0x7F);
}

void MusPersistence::Conversion::writeReleaseKey(int channel, int key)
{
    writeEvent(MIDI_RELEASE_KEY | channel, key & 0x7F, 0);
}

void MusPersistence::Conversion::writePitchWheel(int channel, int wheel)
{
    writeEvent(MIDI_PITCH_WHEEL | channel, wheel & 0x7F, (wheel >> 7) & 0x7F);
}

void MusPersistence::Conversion::writeChangePatch(int channel, int patch)
{
    writeEvent(MIDI_CHANGE_PATCH | channel, patch & 0x7F);
}

/**
The values of MUS have 8 bits, but MIDI ones have 7
*/
void MusPersistence::Conversion::writeController(int channel, int control, int value)
{
    writeEvent(MIDI_CHANGE_CONTROLLER | channel, control & 0x7F, (value & 0x80) != 0 ? 0x7F : value);
}

void MusPersistence::Conversion::writeChangeController(int channel, int control, int value)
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
int MusPersistence::Conversion::allocateMidiChannel() const
{
    int highest = -1;
    for (int i = 0; i < CHANNELS; i++)
    {
        highest = channelMap[i] > highest ? channelMap[i] : highest;
    }
    const int channel = highest + 1;
    return channel == MIDI_PERCUSSION ? channel + 1 : channel;
}

/**
The first time that a channel is used, all its notes go off (the "D_DDTBLU disease")
*/
int MusPersistence::Conversion::getMidiChannel(int musChannel)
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

bool MusPersistence::convert(Conversion &conversion)
{
    bool scoreEnd = false;
    while (!scoreEnd)
    {
        // A block of events, up to the one with its high bit set
        for (;;)
        {
            int descriptor = 0;
            if (!conversion.getByte(descriptor))
            {
                return false;
            }
            const int channel = conversion.getMidiChannel(descriptor & 0x0F);
            int first = 0;
            int second = 0;
            switch (descriptor & 0x70)
            {
                case RELEASE_KEY:
                    if (!conversion.getByte(first))
                    {
                        return false;
                    }
                    conversion.writeReleaseKey(channel, first);
                    break;
                case PRESS_KEY:
                    if (!conversion.getByte(first))
                    {
                        return false;
                    }
                    if ((first & 0x80) != 0)
                    {
                        if (!conversion.getByte(second))
                        {
                            return false;
                        }
                        velocities[channel] = static_cast<unsigned char>(second & 0x7F);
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
                        return false;
                    }
                    conversion.writeChangeController(channel, CONTROLLERS[first], 0);
                    break;
                case CHANGE_CONTROLLER:
                    if (!conversion.getByte(first) || !conversion.getByte(second))
                    {
                        return false;
                    }
                    if (first == 0)
                    {
                        conversion.writeChangePatch(channel, second);
                    }
                    else if (first > 9)
                    {
                        return false;
                    }
                    else
                    {
                        conversion.writeChangeController(channel, CONTROLLERS[first], second);
                    }
                    break;
                case SCORE_END:
                    scoreEnd = true;
                    break;
                default:
                    return false;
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
            unsigned int delay = 0;
            int value = 0x80;
            while ((value & 0x80) != 0)
            {
                if (!conversion.getByte(value))
                {
                    return false;
                }
                delay = delay * 128 + static_cast<unsigned int>(value & 0x7F);
            }
            queuedTime += delay;
        }
    }
    conversion.writeEndTrack();
    return true;
}

MidiSequence *MusPersistence::importMus(PersistenceElement &in, int length)
{
    const DoomLumpBytes lump(in, length, "MusPersistence", "vsdk.toolkit.media.music.MidiSequence", "sequence");
    if (lump.size() < HEADER_SIZE)
    {
        return nullptr;
    }
    const int scoreStart = lump.readUnsignedByte(6) | (lump.readUnsignedByte(7) << 8);
    if (scoreStart >= lump.size())
    {
        return nullptr;
    }
    Conversion conversion(*this, lump, scoreStart);
    if (!convert(conversion))
    {
        return nullptr;
    }
    java::ArrayList<java::ArrayList<unsigned char>> tracks;
    tracks.add(conversion.getTrack());
    return new MidiSequence(MidiSequence::ONE_TRACK, DIVISION, tracks);
}
