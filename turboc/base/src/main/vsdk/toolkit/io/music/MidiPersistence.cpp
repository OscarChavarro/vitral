#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/music/MidiPersistence.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/music/MidiTrack.h"

const char *const MidiPersistence::SEQUENCE_TYPE = "vsdk.toolkit.media.music.MidiSequence";
const char *const MidiPersistence::TRACK_TYPE = "vsdk.toolkit.media.music.MidiTrack";
const char *const MidiPersistence::EVENT_TYPE = "vsdk.toolkit.media.music.MidiEvent";

/**
The reading of the bytes of one MTrk chunk

C++ port note: the class `Chunk` nested in Java's MidiPersistence.
*/
class _MidiPersistenceChunk
{
  private:
    /// BORROW: data of the caller; must outlive this object; never deleted here.
    PersistenceElement &source;
    /// Bytes up to the length of the chunk, or up to the end of the file if it is shorter
    long remaining;
    /// Bytes of the file after the length of the chunk
    long beyond;
    /// An event took bytes from after the length: the length is wrong, and the events say where the track ends
    BOOLEAN crossed;
    long tick;
    /// The status of the last message of a channel, or 0
    int runningStatus;

  public:
    _MidiPersistenceChunk(PersistenceElement &inElement, unsigned long size, long available);

    PersistenceElement &getSource() const { return source; }
    long getRemaining() const { return remaining; }
    void setRemaining(long value) { remaining = value; }
    long getBeyond() const { return beyond; }
    long getTick() const { return tick; }
    void setTick(long value) { tick = value; }
    int getRunningStatus() const { return runningStatus; }
    void setRunningStatus(int value) { runningStatus = value; }

    BOOLEAN hasMore() const;

    /**
    Counts the bytes read, from after the length when it is passed
    */
    void consume(long count);

    /**
    The status of the reading of the next byte, or PERSISTENCE_INVALID_ARGUMENT, with the problem, when the chunk has
    no more bytes
    */
    /// BORROW: `outValueRef`, `outProblemRef`: valid during the call; never deleted here.
    int readByte(int *outValueRef, String *outProblemRef);
};

_MidiPersistenceChunk::_MidiPersistenceChunk(PersistenceElement &inElement, unsigned long size, long available)
    : source(inElement), remaining(size < (unsigned long)available ? (long)size : available),
      beyond(size < (unsigned long)available ? available - (long)size : 0), crossed(FALSE), tick(0),
      runningStatus(0)
{
}

BOOLEAN _MidiPersistenceChunk::hasMore() const
{
    return remaining > 0 || (crossed && beyond > 0);
}

void _MidiPersistenceChunk::consume(long count)
{
    if (count > remaining)
    {
        crossed = TRUE;
        beyond -= count - remaining;
        remaining = 0;
    }
    else
    {
        remaining -= count;
    }
}

int _MidiPersistenceChunk::readByte(int *outValueRef, String *outProblemRef)
{
    if (remaining + beyond <= 0)
    {
        *outProblemRef = "MidiPersistence: a track ends inside an event";
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    consume(1);
    return source.readUInt8(outValueRef);
}

BOOLEAN MidiPersistence::check(int status, String *outProblemRef)
{
    if (status == PERSISTENCE_OK)
    {
        return TRUE;
    }
    if (outProblemRef->isEmpty())
    {
        // C++ port note: one String temporary per statement (gcc 2.7.2)
        *outProblemRef = "MidiPersistence: can not use the file (status ";
        *outProblemRef += String::valueOf((long)status);
        *outProblemRef += ")";
    }
    return FALSE;
}

MidiSequence *MidiPersistence::importMidi(PersistenceElement &in, long length, String *outProblemRef)
{
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *labelRef = in.startLabel(SEQUENCE_TYPE, "sequence");
    String problem;
    /// OWN: returned to the caller.
    MidiSequence *sequence = importChunks(in, length, &problem);

    in.endLabel(labelRef);
    if (sequence == NULL)
    {
        *outProblemRef = problem;
    }
    return sequence;
}

MidiSequence *MidiPersistence::importChunks(PersistenceElement &in, long length, String *outProblemRef)
{
    String headerType;
    unsigned long headerSize = 0;
    long format = 0;
    long trackCount = 0;
    long division = 0;

    if (length < CHUNK_HEADER_SIZE + HEADER_SIZE)
    {
        *outProblemRef = "MidiPersistence: not a Standard MIDI File";
        return NULL;
    }
    if (!check(in.readFixedSizeAsciiString(CHUNK_TYPE_SIZE, &headerType), outProblemRef))
    {
        return NULL;
    }
    if (!headerType.equals("MThd"))
    {
        *outProblemRef = "MidiPersistence: not a Standard MIDI File";
        return NULL;
    }
    if (!check(in.readUInt32BE(&headerSize), outProblemRef))
    {
        return NULL;
    }
    if (headerSize < HEADER_SIZE || headerSize > (unsigned long)(length - CHUNK_HEADER_SIZE))
    {
        *outProblemRef = "MidiPersistence: the header goes past the end of the file";
        return NULL;
    }
    if (!check(in.readUInt16BE(&format), outProblemRef) || !check(in.readUInt16BE(&trackCount), outProblemRef) ||
        !check(in.readUInt16BE(&division), outProblemRef))
    {
        return NULL;
    }
    if (headerSize > HEADER_SIZE && !check(in.skip((long)headerSize - HEADER_SIZE), outProblemRef))
    {
        return NULL;
    }
    ArrayList<MidiTrack> tracks;
    long remaining = length - CHUNK_HEADER_SIZE - (long)headerSize;
    while (tracks.size() < trackCount && remaining >= CHUNK_HEADER_SIZE)
    {
        String chunkType;
        unsigned long size = 0;
        if (!check(in.readFixedSizeAsciiString(CHUNK_TYPE_SIZE, &chunkType), outProblemRef) ||
            !check(in.readUInt32BE(&size), outProblemRef))
        {
            return NULL;
        }
        remaining -= CHUNK_HEADER_SIZE;
        if (chunkType.equals("MTrk"))
        {
            _MidiPersistenceChunk chunk(in, size, remaining);
            MidiTrack track;
            if (!importTrack(chunk, &track, outProblemRef))
            {
                return NULL;
            }
            tracks.add(track);
            remaining = chunk.getBeyond();
            continue;
        }
        if (size > (unsigned long)remaining)
        {
            *outProblemRef = "MidiPersistence: a chunk goes past the end of the file";
            return NULL;
        }
        if (size > 0 && !check(in.skip((long)size), outProblemRef))
        {
            return NULL;
        }
        remaining -= (long)size;
    }
    return new MidiSequence(format, division, tracks);
}

BOOLEAN MidiPersistence::importTrack(_MidiPersistenceChunk &chunk, MidiTrack *outTrackRef, String *outProblemRef)
{
    PersistenceElement &in = chunk.getSource();
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *trackLabelRef = in.startLabel(TRACK_TYPE, "track");
    BOOLEAN imported = importEvents(chunk, outTrackRef, outProblemRef);

    if (imported && chunk.getRemaining() > 0)
    {
        imported = check(in.skip(chunk.getRemaining()), outProblemRef);
        chunk.setRemaining(0);
    }
    in.endLabel(trackLabelRef);
    return imported;
}

BOOLEAN MidiPersistence::importEvents(_MidiPersistenceChunk &chunk, MidiTrack *outTrackRef, String *outProblemRef)
{
    BOOLEAN ended = FALSE;

    while (chunk.hasMore() && !ended)
    {
        /// BORROW: label owned by the persistence element `chunk.getSource()`; valid until its
        /// `endLabel`; never deleted here.
        PersistenceLabel *labelRef = chunk.getSource().startLabel(EVENT_TYPE, "event");
        MidiEvent event;
        const BOOLEAN imported = importEvent(chunk, &event, outProblemRef);
        if (imported)
        {
            outTrackRef->addEvent(event);
            ended = event.getMetaType() == MidiEventMetaType::END_OF_TRACK;
            if (labelRef != &PersistenceLabel::NONE)
            {
                labelRef->setText(event.describe());
            }
        }
        chunk.getSource().endLabel(labelRef);
        if (!imported)
        {
            return FALSE;
        }
    }
    return TRUE;
}

BOOLEAN MidiPersistence::importEvent(_MidiPersistenceChunk &chunk, MidiEvent *outEventRef, String *outProblemRef)
{
    ArrayList<int> bytes;
    long wait = 0;
    int status = 0;
    int metaType = 0;
    int first = 0;
    int second = 0;

    if (!importNumber(chunk, &wait, outProblemRef))
    {
        return FALSE;
    }
    chunk.setTick(chunk.getTick() + wait);
    if (!check(chunk.readByte(&status, outProblemRef), outProblemRef))
    {
        return FALSE;
    }
    const MidiEventCommand statusCommand = MidiEventCommand::ofStatus(status);
    if (statusCommand == MidiEventCommand::META)
    {
        if (!check(chunk.readByte(&metaType, outProblemRef), outProblemRef) || !importBytes(chunk, &bytes, outProblemRef))
        {
            return FALSE;
        }
        *outEventRef = MidiEvent::ofMetaNumber(chunk.getTick(), metaType, bytes);
        return TRUE;
    }
    if (statusCommand == MidiEventCommand::SYSTEM_EXCLUSIVE || statusCommand == MidiEventCommand::SYSTEM_EXCLUSIVE_REST)
    {
        chunk.setRunningStatus(0);
        if (!importBytes(chunk, &bytes, outProblemRef))
        {
            return FALSE;
        }
        *outEventRef = MidiEvent::ofSystemExclusive(chunk.getTick(), statusCommand, bytes);
        return TRUE;
    }
    if (status >= MidiEventCommand(MidiEventCommand::SYSTEM_EXCLUSIVE).getStatus())
    {
        *outProblemRef = "MidiPersistence: an event that a file does not have";
        return FALSE;
    }
    const BOOLEAN repeated = status < STATUS_BIT;
    if (repeated && chunk.getRunningStatus() == 0)
    {
        *outProblemRef = "MidiPersistence: a track with data without an event";
        return FALSE;
    }
    if (repeated)
    {
        // Without a status of its own, the byte read is already the first number
        first = status;
    }
    else
    {
        chunk.setRunningStatus(status);
        if (!check(chunk.readByte(&first, outProblemRef), outProblemRef))
        {
            return FALSE;
        }
    }
    const MidiEventCommand command = MidiEventCommand::ofStatus(chunk.getRunningStatus());
    const int channel = chunk.getRunningStatus() & 0x0F;
    if (command.getNumberCount() > 1 && !check(chunk.readByte(&second, outProblemRef), outProblemRef))
    {
        return FALSE;
    }
    *outEventRef = MidiEvent::ofChannel(chunk.getTick(), command, channel, first & GeneralMidi::LAST_VALUE,
                                     second & GeneralMidi::LAST_VALUE);
    return TRUE;
}

BOOLEAN MidiPersistence::importNumber(_MidiPersistenceChunk &chunk, long *outNumberRef, String *outProblemRef)
{
    unsigned long number = 0;
    BOOLEAN more = TRUE;

    while (more)
    {
        int digit = 0;
        if (!check(chunk.readByte(&digit, outProblemRef), outProblemRef))
        {
            return FALSE;
        }
        number = ((number << 7) | (unsigned long)(digit & 0x7F)) & 0xFFFFFFFFUL;
        more = (digit & 0x80) != 0;
    }
    // C++ port note: the bits of the int of 32 bits of the cpp port, as a long
    if (number >= 0x80000000UL)
    {
        *outNumberRef = -((long)(0xFFFFFFFFUL - number)) - 1L;
    }
    else
    {
        *outNumberRef = (long)number;
    }
    return TRUE;
}

BOOLEAN MidiPersistence::importBytes(_MidiPersistenceChunk &chunk, ArrayList<int> *outBytesRef, String *outProblemRef)
{
    /// OWN: deleted in this function.
    unsigned char *bytes;
    long size = 0;
    long done;
    int status = PERSISTENCE_OK;
    int i;

    if (!importNumber(chunk, &size, outProblemRef))
    {
        return FALSE;
    }
    if (size < 0 || size > chunk.getRemaining() + chunk.getBeyond())
    {
        *outProblemRef = "MidiPersistence: an event goes past the end of its track";
        return FALSE;
    }
    if (size == 0)
    {
        return TRUE;
    }
    bytes = new unsigned char[(int)Math::min(size, (long)PIECE)];
    for (done = 0; done < size && status == PERSISTENCE_OK; done += PIECE)
    {
        const int piece = (int)Math::min(size - done, (long)PIECE);
        status = chunk.getSource().readBytes(bytes, 0, piece);
        for (i = 0; i < piece && status == PERSISTENCE_OK; i++)
        {
            outBytesRef->add(bytes[i]);
        }
    }
    delete[] bytes;
    chunk.consume(size);
    return check(status, outProblemRef);
}

BOOLEAN MidiPersistence::exportMidi(const MidiSequence &sequence, PersistenceElement &out, String *outProblemRef)
{
    /// BORROW: label owned by the persistence element `out`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *labelRef = out.startLabel(SEQUENCE_TYPE, "sequence");
    BOOLEAN written = writeChunk(out, "MThd", headerOf(sequence));
    long i;

    for (i = 0; i < sequence.getTrackCount() && written; i++)
    {
        written = writeChunk(out, "MTrk", bytesOf(sequence.getTrack(i)));
    }
    out.endLabel(labelRef);
    if (!written)
    {
        *outProblemRef = "MidiPersistence: can not write the MIDI file";
    }
    return written;
}

ArrayList<unsigned char> MidiPersistence::headerOf(const MidiSequence &sequence)
{
    ArrayList<unsigned char> bytes;

    putShort(bytes, sequence.getFormat());
    putShort(bytes, sequence.getTrackCount());
    putShort(bytes, sequence.getDivision());
    return bytes;
}

void MidiPersistence::putShort(ArrayList<unsigned char> &bytes, long value)
{
    bytes.add((unsigned char)((value >> 8) & 0xFF));
    bytes.add((unsigned char)(value & 0xFF));
}

BOOLEAN MidiPersistence::writeChunk(PersistenceElement &out, const char *typeRef, const ArrayList<unsigned char> &bytes)
{
    const long size = bytes.size();
    int status = out.writeBytes((const unsigned char *)typeRef, 0, CHUNK_TYPE_SIZE);
    /// OWN: deleted in this function.
    unsigned char *chunk;
    long done;
    int i;

    if (status == PERSISTENCE_OK)
    {
        status = out.writeInt32BE(size);
    }
    if (status != PERSISTENCE_OK || size == 0)
    {
        return status == PERSISTENCE_OK;
    }
    chunk = new unsigned char[(int)Math::min(size, (long)PIECE)];
    for (done = 0; done < size && status == PERSISTENCE_OK; done += PIECE)
    {
        const int piece = (int)Math::min(size - done, (long)PIECE);
        for (i = 0; i < piece; i++)
        {
            chunk[i] = bytes.get(done + i);
        }
        status = out.writeBytes(chunk, 0, piece);
    }
    delete[] chunk;
    return status == PERSISTENCE_OK;
}

ArrayList<unsigned char> MidiPersistence::bytesOf(const MidiTrack &track)
{
    ArrayList<unsigned char> bytes;
    long tick = 0;
    long i;
    long k;

    for (i = 0; i < track.getEventCount(); i++)
    {
        const MidiEvent &event = track.getEvent(i);
        putNumber(bytes, event.getTick() - tick);
        tick = event.getTick();
        bytes.add((unsigned char)event.getStatus());
        if (event.getCommand() == MidiEventCommand::META)
        {
            bytes.add((unsigned char)event.getMetaNumber());
        }
        if (!event.isOfChannel())
        {
            putNumber(bytes, event.getDataCount());
        }
        for (k = 0; k < event.getDataCount(); k++)
        {
            bytes.add((unsigned char)event.getData(k));
        }
    }
    return bytes;
}

void MidiPersistence::putNumber(ArrayList<unsigned char> &bytes, long number)
{
    int shift = 0;

    while (shift < 28 && (number >> (shift + 7)) != 0)
    {
        shift += 7;
    }
    for (; shift > 0; shift -= 7)
    {
        bytes.add((unsigned char)(((number >> shift) & 0x7F) | 0x80));
    }
    bytes.add((unsigned char)(number & 0x7F));
}
