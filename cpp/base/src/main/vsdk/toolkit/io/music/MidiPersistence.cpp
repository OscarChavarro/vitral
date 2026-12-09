#include "java/io/IOException.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/image/doom/DoomLumpBytes.h"
#include "vsdk/toolkit/io/music/MidiPersistence.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"

constexpr int MidiPersistence::HEADER_SIZE;
constexpr int MidiPersistence::CHUNK_HEADER_SIZE;

int MidiPersistence::readUnsignedShortBE(const DoomLumpBytes &lump, int position)
{
    return (lump.readUnsignedByte(position) << 8) | lump.readUnsignedByte(position + 1);
}

unsigned int MidiPersistence::readUnsignedIntBE(const DoomLumpBytes &lump, int position)
{
    return (static_cast<unsigned int>(readUnsignedShortBE(lump, position)) << 16) |
           static_cast<unsigned int>(readUnsignedShortBE(lump, position + 2));
}

bool MidiPersistence::isChunk(const DoomLumpBytes &lump, int position, const char *type)
{
    for (int i = 0; i < 4; i++)
    {
        if (lump.readUnsignedByte(position + i) != static_cast<unsigned char>(type[i]))
        {
            return false;
        }
    }
    return true;
}

void MidiPersistence::check(int status)
{
    if (status != PERSISTENCE_OK)
    {
        throw java::IOException("MidiPersistence: can not write the MIDI file");
    }
}

void MidiPersistence::writeChunkHeader(PersistenceElement &out, const char *type, int size)
{
    check(out.writeBytes(reinterpret_cast<const unsigned char *>(type), 0, 4));
    check(out.writeInt32BE(size));
}

MidiSequence *MidiPersistence::importMidi(PersistenceElement &in, int length)
{
    const DoomLumpBytes lump(in, length, "MidiPersistence", "vsdk.toolkit.media.music.MidiSequence", "sequence");
    if (lump.size() < CHUNK_HEADER_SIZE + HEADER_SIZE || !isChunk(lump, 0, "MThd"))
    {
        lump.fail("not a Standard MIDI File");
    }
    const unsigned int headerSize = readUnsignedIntBE(lump, 4);
    if (headerSize < HEADER_SIZE || headerSize > static_cast<unsigned int>(lump.size() - CHUNK_HEADER_SIZE))
    {
        lump.fail("the header goes past the end of the file");
    }
    const int format = readUnsignedShortBE(lump, CHUNK_HEADER_SIZE);
    const int trackCount = readUnsignedShortBE(lump, CHUNK_HEADER_SIZE + 2);
    const int division = readUnsignedShortBE(lump, CHUNK_HEADER_SIZE + 4);
    java::ArrayList<java::ArrayList<unsigned char>> tracks;
    int position = CHUNK_HEADER_SIZE + static_cast<int>(headerSize);
    while (static_cast<int>(tracks.size()) < trackCount && position + CHUNK_HEADER_SIZE <= lump.size())
    {
        const unsigned int size = readUnsignedIntBE(lump, position + 4);
        if (size > static_cast<unsigned int>(lump.size() - position - CHUNK_HEADER_SIZE))
        {
            lump.fail("a chunk goes past the end of the file");
        }
        if (isChunk(lump, position, "MTrk"))
        {
            java::ArrayList<unsigned char> track;
            for (int i = 0; i < static_cast<int>(size); i++)
            {
                track.add(static_cast<unsigned char>(lump.readUnsignedByte(position + CHUNK_HEADER_SIZE + i)));
            }
            tracks.add(track);
        }
        position += CHUNK_HEADER_SIZE + static_cast<int>(size);
    }
    return new MidiSequence(format, division, tracks);
}

void MidiPersistence::exportMidi(const MidiSequence &sequence, PersistenceElement &out)
{
    PersistenceLabel *label = out.startLabel("vsdk.toolkit.media.music.MidiSequence", "sequence");
    writeChunkHeader(out, "MThd", HEADER_SIZE);
    check(out.writeInt16BE(sequence.getFormat()));
    check(out.writeInt16BE(sequence.getTrackCount()));
    check(out.writeInt16BE(sequence.getDivision()));
    for (int i = 0; i < sequence.getTrackCount(); i++)
    {
        const java::ArrayList<unsigned char> &track = sequence.getTrack(i);
        writeChunkHeader(out, "MTrk", static_cast<int>(track.size()));
        if (track.size() > 0)
        {
            check(out.writeBytes(&track.get(0), 0, static_cast<int>(track.size())));
        }
    }
    out.endLabel(label);
}
