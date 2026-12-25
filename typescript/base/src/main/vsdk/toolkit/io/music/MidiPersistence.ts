import { ArrayList } from "../../../../java/util/ArrayList.js";
import { GeneralMidi } from "../../media/music/GeneralMidi.js";
import { IOException } from "../../../../java/io/IOException.js";
import { MidiEvent } from "../../media/music/MidiEvent.js";
import { MidiEventCommand } from "../../media/music/MidiEventCommand.js";
import { MidiEventMetaType } from "../../media/music/MidiEventMetaType.js";
import { MidiSequence } from "../../media/music/MidiSequence.js";
import { MidiTrack } from "../../media/music/MidiTrack.js";
import type { PersistenceElement } from "../PersistenceElement.js";
import { PersistenceLabel } from "../PersistenceLabel.js";
import { _MidiPersistenceChunk } from "./_MidiPersistenceChunk.js";

/**
Port of `vsdk.toolkit.io.music.MidiPersistence`.

Reads and writes Standard MIDI Files: the MThd chunk (its length, format,
number of tracks and division, big endian) and the MTrk chunks, with their
events. The reader skips the chunks of other types, the bytes of a longer
header and what follows the end of a track, and takes the events that do not
repeat the status of the one before (running status); the writer always
writes it. As the games of the period, the reader takes a track whose length
does not match its bytes: a length past the end of the file ends at the end of
the file, and an event that crosses the length takes its bytes from after it,
and then the track goes on up to its end event. Each event is read inside a label named event, whose text says
what it is.
*/
export class MidiPersistence {
    public static readonly HEADER_SIZE = 6;
    public static readonly CHUNK_HEADER_SIZE = 8;
    private static readonly CHUNK_TYPE_SIZE = 4;
    private static readonly STATUS_BIT = 0x80;

    private static readonly SEQUENCE_TYPE = "vsdk.toolkit.media.music.MidiSequence";

    private static readonly TRACK_TYPE = "vsdk.toolkit.media.music.MidiTrack";

    private static readonly EVENT_TYPE = "vsdk.toolkit.media.music.MidiEvent";

    private constructor() {}

    /**
    The music of a file of length bytes. Throws IOException when it is not a Standard
    MIDI File, when a chunk goes past its end, or when it can not be read.
    */
    /// OWN (return): new object; the caller owns it
    public static importMidi(input: PersistenceElement, length: number): MidiSequence {
        /// BORROW: label of the persistence element; valid until its `endLabel`
        const labelRef = input.startLabel(MidiPersistence.SEQUENCE_TYPE, "sequence");
        try {
            return MidiPersistence.importChunks(input, length);
        } finally {
            input.endLabel(labelRef);
        }
    }

    /// OWN (return): new object; the caller owns it
    private static importChunks(input: PersistenceElement, length: number): MidiSequence {
        if (length < MidiPersistence.CHUNK_HEADER_SIZE + MidiPersistence.HEADER_SIZE) {
            throw new IOException("MidiPersistence: not a Standard MIDI File");
        }
        const headerType = input.readFixedSizeAsciiString(MidiPersistence.CHUNK_TYPE_SIZE);
        if (headerType !== "MThd") {
            throw new IOException("MidiPersistence: not a Standard MIDI File");
        }
        const headerSize = input.readUInt32BE();
        if (headerSize < MidiPersistence.HEADER_SIZE || headerSize > length - MidiPersistence.CHUNK_HEADER_SIZE) {
            throw new IOException("MidiPersistence: the header goes past the end of the file");
        }
        const format = input.readUInt16BE();
        const trackCount = input.readUInt16BE();
        const division = input.readUInt16BE();
        if (headerSize > MidiPersistence.HEADER_SIZE) {
            input.skip(headerSize - MidiPersistence.HEADER_SIZE);
        }
        const tracks = new ArrayList<MidiTrack>();
        let remaining = length - MidiPersistence.CHUNK_HEADER_SIZE - headerSize;
        while (tracks.size() < trackCount && remaining >= MidiPersistence.CHUNK_HEADER_SIZE) {
            const chunkType = input.readFixedSizeAsciiString(MidiPersistence.CHUNK_TYPE_SIZE);
            const size = input.readUInt32BE();
            remaining -= MidiPersistence.CHUNK_HEADER_SIZE;
            if (chunkType === "MTrk") {
                const chunk = new _MidiPersistenceChunk(input, size, remaining);
                tracks.add(MidiPersistence.importTrack(chunk));
                remaining = chunk.getBeyond();
                continue;
            }
            if (size > remaining) {
                throw new IOException("MidiPersistence: a chunk goes past the end of the file");
            }
            if (size > 0) {
                input.skip(size);
            }
            remaining -= size;
        }
        return new MidiSequence(format, division, tracks);
    }

    private static importTrack(chunk: _MidiPersistenceChunk): MidiTrack {
        const track = new MidiTrack();
        const input = chunk.getSource();
        let ended = false;
        /// BORROW: label of the persistence element; valid until its `endLabel`
        const trackLabelRef = input.startLabel(MidiPersistence.TRACK_TYPE, "track");
        try {
            while (chunk.hasMore() && !ended) {
                /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
                const labelRef = input.startLabel(MidiPersistence.EVENT_TYPE, "event");
                try {
                    const event = MidiPersistence.importEvent(chunk);
                    track.addEvent(event);
                    ended = event.getMetaType() === MidiEventMetaType.END_OF_TRACK;
                    if (labelRef !== PersistenceLabel.NONE) {
                        labelRef.setText(event.describe());
                    }
                } finally {
                    input.endLabel(labelRef);
                }
            }
            if (chunk.getRemaining() > 0) {
                input.skip(chunk.getRemaining());
                chunk.setRemaining(0);
            }
        } finally {
            input.endLabel(trackLabelRef);
        }
        return track;
    }

    private static importEvent(chunk: _MidiPersistenceChunk): MidiEvent {
        chunk.setTick(chunk.getTick() + MidiPersistence.importNumber(chunk));
        const status = chunk.readByte();
        const statusCommand = MidiEventCommand.ofStatus(status);
        if (statusCommand === MidiEventCommand.META) {
            const metaType = chunk.readByte();
            return MidiEvent.ofMetaNumber(chunk.getTick(), metaType, MidiPersistence.importBytes(chunk));
        }
        if (
            statusCommand === MidiEventCommand.SYSTEM_EXCLUSIVE ||
            statusCommand === MidiEventCommand.SYSTEM_EXCLUSIVE_REST
        ) {
            chunk.setRunningStatus(0);
            return MidiEvent.ofSystemExclusive(chunk.getTick(), statusCommand, MidiPersistence.importBytes(chunk));
        }
        if (status >= MidiEventCommand.SYSTEM_EXCLUSIVE.getStatus()) {
            throw new IOException("MidiPersistence: an event that a file does not have");
        }
        const repeated = status < MidiPersistence.STATUS_BIT;
        if (repeated && chunk.getRunningStatus() === 0) {
            throw new IOException("MidiPersistence: a track with data without an event");
        }
        if (!repeated) {
            chunk.setRunningStatus(status);
        }
        // Without a status of its own, the byte read is already the first number
        const command = MidiEventCommand.ofStatus(chunk.getRunningStatus());
        const channel = chunk.getRunningStatus() & 0x0f;
        const first = repeated ? status : chunk.readByte();
        let second = 0;
        if (command.getNumberCount() > 1) {
            second = chunk.readByte();
        }
        return MidiEvent.ofChannel(
            chunk.getTick(),
            command,
            channel,
            first & GeneralMidi.LAST_VALUE,
            second & GeneralMidi.LAST_VALUE,
        );
    }

    /**
    A number of variable length: 7 bits in each byte, from the high ones, the last one without its high bit
    */
    private static importNumber(chunk: _MidiPersistenceChunk): number {
        let number = 0;
        let more = true;
        while (more) {
            const digit = chunk.readByte();
            number = (number << 7) | (digit & 0x7f);
            more = (digit & 0x80) !== 0;
        }
        return number;
    }

    private static importBytes(chunk: _MidiPersistenceChunk): number[] {
        const size = MidiPersistence.importNumber(chunk);
        if (size < 0 || size > chunk.getRemaining() + chunk.getBeyond()) {
            throw new IOException("MidiPersistence: an event goes past the end of its track");
        }
        /// OWN: released at the end of this function
        const bytes: Uint8Array = new Uint8Array(size);
        if (size > 0) {
            chunk.getSource().readBytes(bytes, 0, size);
        }
        chunk.consume(size);
        const values: number[] = new Array<number>(size).fill(0);
        for (let i = 0; i < size; i++) {
            values[i] = bytes[i]! & 0xff;
        }
        return values;
    }

    /**
    Writes the header and one MTrk chunk for each track. Throws IOException when it can not write.
    */
    public static exportMidi(sequence: MidiSequence, out: PersistenceElement): void {
        /// BORROW: label owned by the persistence element `out`; valid until its `endLabel`
        const labelRef = out.startLabel(MidiPersistence.SEQUENCE_TYPE, "sequence");
        try {
            MidiPersistence.writeChunk(out, "MThd", MidiPersistence.headerOf(sequence));
            for (let i = 0; i < sequence.getTrackCount(); i++) {
                MidiPersistence.writeChunk(out, "MTrk", MidiPersistence.bytesOf(sequence.getTrack(i)));
            }
        } catch (e) {
            if (e instanceof IOException) {
                throw new IOException("MidiPersistence: can not write the MIDI file", e);
            }
            throw e;
        } finally {
            out.endLabel(labelRef);
        }
    }

    private static headerOf(sequence: MidiSequence): ArrayList<number> {
        const bytes = new ArrayList<number>();
        MidiPersistence.putShort(bytes, sequence.getFormat());
        MidiPersistence.putShort(bytes, sequence.getTrackCount());
        MidiPersistence.putShort(bytes, sequence.getDivision());
        return bytes;
    }

    private static putShort(bytes: ArrayList<number>, value: number): void {
        bytes.add((value >> 8) & 0xff);
        bytes.add(value & 0xff);
    }

    private static writeChunk(out: PersistenceElement, type: string, bytes: ArrayList<number>): void {
        /// OWN: released at the end of this function
        const chunk: Uint8Array = new Uint8Array(MidiPersistence.CHUNK_TYPE_SIZE + bytes.size());
        for (let i = 0; i < MidiPersistence.CHUNK_TYPE_SIZE; i++) {
            chunk[i] = type.charCodeAt(i);
        }
        for (let i = 0; i < bytes.size(); i++) {
            chunk[MidiPersistence.CHUNK_TYPE_SIZE + i] = Math.trunc(bytes.get(i));
        }
        out.writeBytes(chunk, 0, MidiPersistence.CHUNK_TYPE_SIZE);
        out.writeInt32BE(bytes.size());
        if (bytes.size() > 0) {
            out.writeBytes(chunk, MidiPersistence.CHUNK_TYPE_SIZE, bytes.size());
        }
    }

    private static bytesOf(track: MidiTrack): ArrayList<number> {
        const bytes = new ArrayList<number>();
        let tick = 0;
        for (let i = 0; i < track.getEventCount(); i++) {
            const event = track.getEvent(i);
            MidiPersistence.putNumber(bytes, event.getTick() - tick);
            tick = event.getTick();
            bytes.add(event.getStatus());
            if (event.getCommand() === MidiEventCommand.META) {
                bytes.add(event.getMetaNumber());
            }
            if (!event.isOfChannel()) {
                MidiPersistence.putNumber(bytes, event.getDataCount());
            }
            for (let k = 0; k < event.getDataCount(); k++) {
                bytes.add(event.getData(k));
            }
        }
        return bytes;
    }

    private static putNumber(bytes: ArrayList<number>, number: number): void {
        let shift = 0;
        while (shift < 28 && number >> (shift + 7) !== 0) {
            shift += 7;
        }
        for (; shift > 0; shift -= 7) {
            bytes.add(((number >> shift) & 0x7f) | 0x80);
        }
        bytes.add(number & 0x7f);
    }
}
