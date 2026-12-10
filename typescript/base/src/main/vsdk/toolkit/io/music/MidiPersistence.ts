import { IOException } from "../../../../java/io/IOException.js";
import { ArrayList } from "../../../../java/util/ArrayList.js";
import { MidiSequence } from "../../media/music/MidiSequence.js";
import { DoomLumpBytes } from "../image/doom/DoomLumpBytes.js";
import type { PersistenceElement } from "../PersistenceElement.js";

/**
Reads and writes Standard MIDI Files: the MThd chunk (its length, format,
number of tracks and division, big endian) and the MTrk chunks. The reader
skips the chunks of other types and the bytes of a longer header.

The C++ element returns a status that `check` turns into an exception; the
TypeScript element throws, and `check` runs the write and gives its exception
the message of C++.
*/
export class MidiPersistence {
    public static readonly HEADER_SIZE = 6;
    public static readonly CHUNK_HEADER_SIZE = 8;

    private static readUnsignedShortBE(lump: DoomLumpBytes, position: number): number {
        return (lump.readUnsignedByte(position) << 8) | lump.readUnsignedByte(position + 1);
    }

    private static readUnsignedIntBE(lump: DoomLumpBytes, position: number): number {
        return (
            ((MidiPersistence.readUnsignedShortBE(lump, position) << 16) |
                MidiPersistence.readUnsignedShortBE(lump, position + 2)) >>>
            0
        );
    }

    private static isChunk(lump: DoomLumpBytes, position: number, type: string): boolean {
        for (let i = 0; i < 4; i++) {
            if (lump.readUnsignedByte(position + i) !== (type.charCodeAt(i) & 0xff)) {
                return false;
            }
        }
        return true;
    }

    private static check(operation: () => void): void {
        try {
            operation();
        } catch (e) {
            if (e instanceof IOException) {
                throw new IOException("MidiPersistence: can not write the MIDI file", e);
            }
            throw e;
        }
    }

    private static writeChunkHeader(out: PersistenceElement, type: string, size: number): void {
        const bytes = new Uint8Array(4);
        for (let i = 0; i < 4; i++) {
            bytes[i] = type.charCodeAt(i) & 0xff;
        }
        MidiPersistence.check(() => out.writeBytes(bytes, 0, 4));
        MidiPersistence.check(() => out.writeInt32BE(size));
    }

    /**
    The music of a file of length bytes. Throws IOException when it is not a Standard
    MIDI File, when a chunk goes past its end, or when the lump can not be read.
    */
    public static importMidi(input: PersistenceElement, length: number): MidiSequence {
        const lump = new DoomLumpBytes(
            input,
            length,
            "MidiPersistence",
            "vsdk.toolkit.media.music.MidiSequence",
            "sequence",
        );
        if (
            lump.size() < MidiPersistence.CHUNK_HEADER_SIZE + MidiPersistence.HEADER_SIZE ||
            !MidiPersistence.isChunk(lump, 0, "MThd")
        ) {
            lump.fail("not a Standard MIDI File");
        }
        const headerSize = MidiPersistence.readUnsignedIntBE(lump, 4);
        if (
            headerSize < MidiPersistence.HEADER_SIZE ||
            headerSize > (lump.size() - MidiPersistence.CHUNK_HEADER_SIZE) >>> 0
        ) {
            lump.fail("the header goes past the end of the file");
        }
        const format = MidiPersistence.readUnsignedShortBE(lump, MidiPersistence.CHUNK_HEADER_SIZE);
        const trackCount = MidiPersistence.readUnsignedShortBE(lump, MidiPersistence.CHUNK_HEADER_SIZE + 2);
        const division = MidiPersistence.readUnsignedShortBE(lump, MidiPersistence.CHUNK_HEADER_SIZE + 4);
        const tracks = new ArrayList<ArrayList<number>>();
        let position = MidiPersistence.CHUNK_HEADER_SIZE + headerSize;
        while (tracks.size() < trackCount && position + MidiPersistence.CHUNK_HEADER_SIZE <= lump.size()) {
            const size = MidiPersistence.readUnsignedIntBE(lump, position + 4);
            if (size > (lump.size() - position - MidiPersistence.CHUNK_HEADER_SIZE) >>> 0) {
                lump.fail("a chunk goes past the end of the file");
            }
            if (MidiPersistence.isChunk(lump, position, "MTrk")) {
                const track = new ArrayList<number>(size);
                for (let i = 0; i < size; i++) {
                    track.add(lump.readUnsignedByte(position + MidiPersistence.CHUNK_HEADER_SIZE + i));
                }
                tracks.add(track);
            }
            position += MidiPersistence.CHUNK_HEADER_SIZE + size;
        }
        return new MidiSequence(format, division, tracks);
    }

    /**
    Writes the header and one MTrk chunk for each track. Throws IOException when it can not write.
    */
    public static exportMidi(sequence: MidiSequence, out: PersistenceElement): void {
        const label = out.startLabel("vsdk.toolkit.media.music.MidiSequence", "sequence");
        MidiPersistence.writeChunkHeader(out, "MThd", MidiPersistence.HEADER_SIZE);
        MidiPersistence.check(() => out.writeInt16BE(sequence.getFormat()));
        MidiPersistence.check(() => out.writeInt16BE(sequence.getTrackCount()));
        MidiPersistence.check(() => out.writeInt16BE(sequence.getDivision()));
        for (let i = 0; i < sequence.getTrackCount(); i++) {
            const track = sequence.getTrack(i);
            MidiPersistence.writeChunkHeader(out, "MTrk", track.size());
            if (track.size() > 0) {
                const bytes = Uint8Array.from(track);
                MidiPersistence.check(() => out.writeBytes(bytes, 0, track.size()));
            }
        }
        out.endLabel(label);
    }
}
