#include "java/io/IOException.h"

#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/music/MidiPersistence.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/music/MidiTrack.h"

constexpr int MidiPersistence::HEADER_SIZE;
constexpr int MidiPersistence::CHUNK_HEADER_SIZE;
constexpr int MidiPersistence::CHUNK_TYPE_SIZE;
constexpr int MidiPersistence::STATUS_BIT;
constexpr const char *MidiPersistence::SEQUENCE_TYPE;
constexpr const char *MidiPersistence::TRACK_TYPE;
constexpr const char *MidiPersistence::EVENT_TYPE;

MidiPersistence::Chunk::Chunk(PersistenceElement &inElement, long long size, long long available)
    : source(inElement), remaining(size < available ? size : available),
      beyond(size < available ? available - size : 0), crossed(false), tick(0), runningStatus(0)
{
}

bool MidiPersistence::Chunk::hasMore() const
{
    return remaining > 0 || (crossed && beyond > 0);
}

void MidiPersistence::Chunk::consume(long long count)
{
    if (count > remaining)
    {
        crossed = true;
        beyond -= count - remaining;
        remaining = 0;
    }
    else
    {
        remaining -= count;
    }
}

int MidiPersistence::Chunk::readByte()
{
    if (remaining + beyond <= 0)
    {
        throw java::IOException("MidiPersistence: a track ends inside an event");
    }
    consume(1);
    int value = 0;
    check(source.readUInt8(&value));
    return value;
}

void MidiPersistence::check(int status)
{
    if (status != PERSISTENCE_OK)
    {
        throw java::IOException(java::String("MidiPersistence: can not use the file (status ") +
                                java::String::valueOf(static_cast<long>(status)) + ")");
    }
}

int MidiPersistence::readUInt16BE(PersistenceElement &in)
{
    int value = 0;
    check(in.readUInt16BE(&value));
    return value;
}

long long MidiPersistence::readUInt32BE(PersistenceElement &in)
{
    unsigned int value = 0;
    check(in.readUInt32BE(&value));
    return value;
}

java::String MidiPersistence::readChunkType(PersistenceElement &in)
{
    java::String value;
    check(in.readFixedSizeAsciiString(CHUNK_TYPE_SIZE, &value));
    return value;
}

void MidiPersistence::skip(PersistenceElement &in, long long count)
{
    check(in.skip(static_cast<long>(count)));
}

MidiSequence *MidiPersistence::importMidi(PersistenceElement &in, int length)
{
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *labelRef = in.startLabel(SEQUENCE_TYPE, "sequence");
    /// OWN: returned to the caller.
    MidiSequence *sequence = nullptr;
    try
    {
        sequence = importChunks(in, length);
    }
    catch (...)
    {
        in.endLabel(labelRef);
        throw;
    }
    in.endLabel(labelRef);
    return sequence;
}

MidiSequence *MidiPersistence::importChunks(PersistenceElement &in, int length)
{
    if (length < CHUNK_HEADER_SIZE + HEADER_SIZE)
    {
        throw java::IOException("MidiPersistence: not a Standard MIDI File");
    }
    const java::String headerType = readChunkType(in);
    if (!headerType.equals("MThd"))
    {
        throw java::IOException("MidiPersistence: not a Standard MIDI File");
    }
    const long long headerSize = readUInt32BE(in);
    if (headerSize < HEADER_SIZE || headerSize > length - CHUNK_HEADER_SIZE)
    {
        throw java::IOException("MidiPersistence: the header goes past the end of the file");
    }
    const int format = readUInt16BE(in);
    const int trackCount = readUInt16BE(in);
    const int division = readUInt16BE(in);
    if (headerSize > HEADER_SIZE)
    {
        skip(in, headerSize - HEADER_SIZE);
    }
    java::ArrayList<MidiTrack> tracks;
    long long remaining = length - CHUNK_HEADER_SIZE - headerSize;
    while (tracks.size() < trackCount && remaining >= CHUNK_HEADER_SIZE)
    {
        const java::String chunkType = readChunkType(in);
        const long long size = readUInt32BE(in);
        remaining -= CHUNK_HEADER_SIZE;
        if (chunkType.equals("MTrk"))
        {
            Chunk chunk(in, size, remaining);
            tracks.add(importTrack(chunk));
            remaining = chunk.beyond;
            continue;
        }
        if (size > remaining)
        {
            throw java::IOException("MidiPersistence: a chunk goes past the end of the file");
        }
        if (size > 0)
        {
            skip(in, size);
        }
        remaining -= size;
    }
    return new MidiSequence(format, division, tracks);
}

MidiTrack MidiPersistence::importTrack(Chunk &chunk)
{
    MidiTrack track;
    PersistenceElement &in = chunk.source;
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *trackLabelRef = in.startLabel(TRACK_TYPE, "track");
    try
    {
        importEvents(chunk, track);
        if (chunk.remaining > 0)
        {
            skip(in, chunk.remaining);
            chunk.remaining = 0;
        }
    }
    catch (...)
    {
        in.endLabel(trackLabelRef);
        throw;
    }
    in.endLabel(trackLabelRef);
    return track;
}

void MidiPersistence::importEvents(Chunk &chunk, MidiTrack &track)
{
    bool ended = false;
    while (chunk.hasMore() && !ended)
    {
        /// BORROW: label owned by the persistence element `chunk.source`; valid until its
        /// `endLabel`; never deleted here.
        PersistenceLabel *labelRef = chunk.source.startLabel(EVENT_TYPE, "event");
        try
        {
            const MidiEvent event = importEvent(chunk);
            track.addEvent(event);
            ended = event.getMetaType() == MidiEventMetaType::END_OF_TRACK;
            if (labelRef != &PersistenceLabel::NONE)
            {
                labelRef->setText(event.describe());
            }
        }
        catch (...)
        {
            chunk.source.endLabel(labelRef);
            throw;
        }
        chunk.source.endLabel(labelRef);
    }
}

MidiEvent MidiPersistence::importEvent(Chunk &chunk)
{
    chunk.tick += importNumber(chunk);
    const int status = chunk.readByte();
    const MidiEventCommand statusCommand = MidiEventCommandUtil::ofStatus(status);
    if (statusCommand == MidiEventCommand::META)
    {
        const int metaType = chunk.readByte();
        return MidiEvent::ofMetaNumber(chunk.tick, metaType, importBytes(chunk));
    }
    if (statusCommand == MidiEventCommand::SYSTEM_EXCLUSIVE ||
        statusCommand == MidiEventCommand::SYSTEM_EXCLUSIVE_REST)
    {
        chunk.runningStatus = 0;
        return MidiEvent::ofSystemExclusive(chunk.tick, statusCommand, importBytes(chunk));
    }
    if (status >= MidiEventCommandUtil::getStatus(MidiEventCommand::SYSTEM_EXCLUSIVE))
    {
        throw java::IOException("MidiPersistence: an event that a file does not have");
    }
    const bool repeated = status < STATUS_BIT;
    if (repeated && chunk.runningStatus == 0)
    {
        throw java::IOException("MidiPersistence: a track with data without an event");
    }
    if (!repeated)
    {
        chunk.runningStatus = status;
    }
    // Without a status of its own, the byte read is already the first number
    const MidiEventCommand command = MidiEventCommandUtil::ofStatus(chunk.runningStatus);
    const int channel = chunk.runningStatus & 0x0F;
    const int first = repeated ? status : chunk.readByte();
    int second = 0;
    if (MidiEventCommandUtil::getNumberCount(command) > 1)
    {
        second = chunk.readByte();
    }
    return MidiEvent::ofChannel(chunk.tick, command, channel, first & GeneralMidi::LAST_VALUE,
                                second & GeneralMidi::LAST_VALUE);
}

int MidiPersistence::importNumber(Chunk &chunk)
{
    unsigned int number = 0;
    bool more = true;
    while (more)
    {
        const int digit = chunk.readByte();
        number = (number << 7) | static_cast<unsigned int>(digit & 0x7F);
        more = (digit & 0x80) != 0;
    }
    return static_cast<int>(number);
}

java::ArrayList<int> MidiPersistence::importBytes(Chunk &chunk)
{
    const int size = importNumber(chunk);
    if (size < 0 || size > chunk.remaining + chunk.beyond)
    {
        throw java::IOException("MidiPersistence: an event goes past the end of its track");
    }
    java::ArrayList<int> values;
    if (size == 0)
    {
        return values;
    }
    /// OWN: deleted in this function.
    unsigned char *bytes = new unsigned char[size];
    const int status = chunk.source.readBytes(bytes, 0, size);
    for (int i = 0; i < size && status == PERSISTENCE_OK; i++)
    {
        values.add(bytes[i]);
    }
    delete[] bytes;
    check(status);
    chunk.consume(size);
    return values;
}

void MidiPersistence::exportMidi(const MidiSequence &sequence, PersistenceElement &out)
{
    /// BORROW: label owned by the persistence element `out`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *labelRef = out.startLabel(SEQUENCE_TYPE, "sequence");
    try
    {
        writeChunk(out, "MThd", headerOf(sequence));
        for (int i = 0; i < sequence.getTrackCount(); i++)
        {
            writeChunk(out, "MTrk", bytesOf(sequence.getTrack(i)));
        }
    }
    catch (const java::IOException &)
    {
        out.endLabel(labelRef);
        throw java::IOException("MidiPersistence: can not write the MIDI file");
    }
    out.endLabel(labelRef);
}

java::ArrayList<unsigned char> MidiPersistence::headerOf(const MidiSequence &sequence)
{
    java::ArrayList<unsigned char> bytes;
    putShort(bytes, sequence.getFormat());
    putShort(bytes, sequence.getTrackCount());
    putShort(bytes, sequence.getDivision());
    return bytes;
}

void MidiPersistence::putShort(java::ArrayList<unsigned char> &bytes, int value)
{
    bytes.add(static_cast<unsigned char>((value >> 8) & 0xFF));
    bytes.add(static_cast<unsigned char>(value & 0xFF));
}

void MidiPersistence::writeChunk(PersistenceElement &out, const char *typeRef,
                                 const java::ArrayList<unsigned char> &bytes)
{
    const int size = static_cast<int>(bytes.size());
    /// OWN: deleted in this function.
    unsigned char *chunk = new unsigned char[CHUNK_TYPE_SIZE + size];
    for (int i = 0; i < CHUNK_TYPE_SIZE; i++)
    {
        chunk[i] = static_cast<unsigned char>(typeRef[i]);
    }
    for (int i = 0; i < size; i++)
    {
        chunk[CHUNK_TYPE_SIZE + i] = bytes.get(i);
    }
    int status = out.writeBytes(chunk, 0, CHUNK_TYPE_SIZE);
    if (status == PERSISTENCE_OK)
    {
        status = out.writeInt32BE(size);
    }
    if (status == PERSISTENCE_OK && size > 0)
    {
        status = out.writeBytes(chunk, CHUNK_TYPE_SIZE, size);
    }
    delete[] chunk;
    check(status);
}

java::ArrayList<unsigned char> MidiPersistence::bytesOf(const MidiTrack &track)
{
    java::ArrayList<unsigned char> bytes;
    int tick = 0;
    for (int i = 0; i < track.getEventCount(); i++)
    {
        const MidiEvent &event = track.getEvent(i);
        putNumber(bytes, event.getTick() - tick);
        tick = event.getTick();
        bytes.add(static_cast<unsigned char>(event.getStatus()));
        if (event.getCommand() == MidiEventCommand::META)
        {
            bytes.add(static_cast<unsigned char>(event.getMetaNumber()));
        }
        if (!event.isOfChannel())
        {
            putNumber(bytes, event.getDataCount());
        }
        for (int k = 0; k < event.getDataCount(); k++)
        {
            bytes.add(static_cast<unsigned char>(event.getData(k)));
        }
    }
    return bytes;
}

void MidiPersistence::putNumber(java::ArrayList<unsigned char> &bytes, int number)
{
    int shift = 0;
    while (shift < 28 && (number >> (shift + 7)) != 0)
    {
        shift += 7;
    }
    for (; shift > 0; shift -= 7)
    {
        bytes.add(static_cast<unsigned char>(((number >> shift) & 0x7F) | 0x80));
    }
    bytes.add(static_cast<unsigned char>(number & 0x7F));
}
