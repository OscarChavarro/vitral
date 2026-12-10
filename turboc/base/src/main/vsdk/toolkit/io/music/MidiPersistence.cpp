#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/image/doom/DoomLumpBytes.h"
#include "vsdk/toolkit/io/music/MidiPersistence.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"


long MidiPersistence::readUnsignedShortBE(const DoomLumpBytes &lump, long position)
{
    return (lump.readUnsignedByte(position) << 8) | lump.readUnsignedByte(position + 1);
}

unsigned long MidiPersistence::readUnsignedIntBE(const DoomLumpBytes &lump, long position)
{
    return (((unsigned long)(readUnsignedShortBE(lump, position))) << 16) |
           ((unsigned long)(readUnsignedShortBE(lump, position + 2)));
}

BOOLEAN MidiPersistence::isChunk(const DoomLumpBytes &lump, long position, const char *type)
{
    for (long i = 0; i < 4; i++)
    {
        if (lump.readUnsignedByte(position + i) != ((unsigned char)(type[i])))
        {
            return FALSE;
        }
    }
    return TRUE;
}

BOOLEAN MidiPersistence::check(int status, String *outProblem)
{
    if (status != PERSISTENCE_OK)
    {
        *outProblem = "MidiPersistence: can not write the MIDI file";
        return FALSE;
    }
    return TRUE;
}

BOOLEAN MidiPersistence::writeChunkHeader(PersistenceElement &out, const char *type, long size, String *outProblem)
{
    return check(out.writeBytes(((const unsigned char *)(type)), 0, 4), outProblem) &&
           check(out.writeInt32BE(size), outProblem);
}

MidiSequence *MidiPersistence::importMidi(PersistenceElement &in, long length, String *outProblem)
{
    String problem;
    const DoomLumpBytes lump(in, length, "MidiPersistence", "vsdk.toolkit.media.music.MidiSequence", "sequence",
                             &problem);
    long i;

    if (lump.size() < CHUNK_HEADER_SIZE + HEADER_SIZE || !isChunk(lump, 0, "MThd"))
    {
        lump.fail("not a Standard MIDI File");
    }
    if (lump.hasFailed())
    {
        *outProblem = problem;
        return NULL;
    }

    const unsigned long headerSize = readUnsignedIntBE(lump, 4);
    if (headerSize < HEADER_SIZE || headerSize > ((unsigned long)(lump.size() - CHUNK_HEADER_SIZE)))
    {
        lump.fail("the header goes past the end of the file");
        *outProblem = problem;
        return NULL;
    }

    const long format = readUnsignedShortBE(lump, CHUNK_HEADER_SIZE);
    const long trackCount = readUnsignedShortBE(lump, CHUNK_HEADER_SIZE + 2);
    const long division = readUnsignedShortBE(lump, CHUNK_HEADER_SIZE + 4);
    ArrayList<ArrayList<unsigned char> > tracks;
    long position = CHUNK_HEADER_SIZE + ((long)(headerSize));

    while (((long)(tracks.size())) < trackCount && position + CHUNK_HEADER_SIZE <= lump.size())
    {
        const unsigned long size = readUnsignedIntBE(lump, position + 4);

        if (size > ((unsigned long)(lump.size() - position - CHUNK_HEADER_SIZE)))
        {
            lump.fail("a chunk goes past the end of the file");
            *outProblem = problem;
            return NULL;
        }
        if (isChunk(lump, position, "MTrk"))
        {
            ArrayList<unsigned char> track;

            for (i = 0; i < ((long)(size)); i++)
            {
                track.add(((unsigned char)(lump.readUnsignedByte(position + CHUNK_HEADER_SIZE + i))));
            }
            tracks.add(track);
        }
        position += CHUNK_HEADER_SIZE + ((long)(size));
    }
    if (lump.hasFailed())
    {
        *outProblem = problem;
        return NULL;
    }
    return new MidiSequence(format, division, tracks);
}

BOOLEAN MidiPersistence::exportMidi(const MidiSequence &sequence, PersistenceElement &out, String *outProblem)
{
    PersistenceLabel *label = out.startLabel("vsdk.toolkit.media.music.MidiSequence", "sequence");
    long i;
    long done;

    if (!writeChunkHeader(out, "MThd", HEADER_SIZE, outProblem) ||
        !check(out.writeInt16BE((int)sequence.getFormat()), outProblem) ||
        !check(out.writeInt16BE((int)sequence.getTrackCount()), outProblem) ||
        !check(out.writeInt16BE((int)sequence.getDivision()), outProblem))
    {
        return FALSE;
    }
    for (i = 0; i < sequence.getTrackCount(); i++)
    {
        const ArrayList<unsigned char> &track = sequence.getTrack(i);

        if (!writeChunkHeader(out, "MTrk", ((long)(track.size())), outProblem))
        {
            return FALSE;
        }
        for (done = 0; done < track.size(); done += 0x4000)
        {
            const long piece = track.size() - done < 0x4000 ? track.size() - done : 0x4000;

            if (!check(out.writeBytes(&track.get(done), 0, (int)piece), outProblem))
            {
                return FALSE;
            }
        }
    }
    out.endLabel(label);
    return TRUE;
}
