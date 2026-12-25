import { IOException } from "../../../../../../java/io/IOException.js";
import { ArrayList } from "../../../../../../java/util/ArrayList.js";
import type { PersistenceElement } from "../../../PersistenceElement.js";
import { WadDirectory } from "./WadDirectory.js";
import { WadHeader } from "./WadHeader.js";
import { WadLump } from "./WadLump.js";

/**
Reads and writes the header and the directory of a WAD file, and reads the
bytes of its lumps.

The element holds the whole file and is seekable: the positions of the file
count from its first byte. The reader labels the header and every entry, so
that a MonitoredPersistenceElement can describe the bytes. A read or a write
that fails throws IOException.

The C++ element returns a status that `check` turns into an exception; the
TypeScript element throws, and `check` runs the operation and gives its
exception the same message as C++, with the message of the element where C++
writes the status.
*/
export class WadArchivePersistence {
    // Type names of the labels, as the classes are named in VITRAL
    private static readonly DIRECTORY_TYPE = "vsdk.toolkit.common.archive.WadDirectory";
    private static readonly LUMP_TYPE = "vsdk.toolkit.common.archive.WadLump";

    // Sizes, in bytes: the header (identification, lump count, position of the
    // directory), an entry of the directory (position, size, name) and a name
    public static readonly HEADER_SIZE = 12;
    public static readonly ENTRY_SIZE = 16;
    public static readonly NAME_SIZE = 8;
    public static readonly IDENTIFICATION_SIZE = 4;

    private static check<T>(operation: () => T, what: string): T {
        try {
            return operation();
        } catch (e) {
            if (e instanceof IOException) {
                throw new IOException(
                    "WadArchivePersistence: can not " + what + " (" + String(e.getMessage() ?? "") + ")",
                    e,
                );
            }
            throw e;
        }
    }

    private static readInt(input: PersistenceElement): number {
        return WadArchivePersistence.check(() => input.readInt32LE(), "read the directory");
    }

    /**
    The text and null characters up to its size
    */
    private static writeText(out: PersistenceElement, text: string, size: number): void {
        const bytes = new Uint8Array(WadArchivePersistence.NAME_SIZE);
        const length = text.length < size ? text.length : size;
        for (let i = 0; i < length; i++) {
            bytes[i] = text.charCodeAt(i) & 0xff;
        }
        WadArchivePersistence.check(() => out.writeBytes(bytes, 0, size), "write the directory");
    }

    /**
    The header and then the directory, wherever the header says it is
    */
    public static importDirectory(input: PersistenceElement): WadDirectory {
        const header = WadArchivePersistence.importHeader(input);
        WadArchivePersistence.check(() => input.seek(header.getDirectoryPosition()), "seek the directory");
        return WadArchivePersistence.importEntries(input, header);
    }

    /**
    The header, at the start of the file
    */
    public static importHeader(input: PersistenceElement): WadHeader {
        WadArchivePersistence.check(() => input.seek(0), "seek the header");
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
        const directoryLabelRef = input.startLabel(WadArchivePersistence.DIRECTORY_TYPE, "header");
        const identification = WadArchivePersistence.check(
            () => input.readFixedSizeAsciiString(WadArchivePersistence.IDENTIFICATION_SIZE),
            "read the header",
        );
        const count = WadArchivePersistence.readInt(input);
        const directoryPosition = WadArchivePersistence.readInt(input);
        input.endLabel(directoryLabelRef);
        if (count < 0 || directoryPosition < 0) {
            throw new IOException("WadArchivePersistence: not a WAD file");
        }
        return new WadHeader(identification, count, directoryPosition);
    }

    /**
    The entries of the directory of the header, at the position of the element
    */
    public static importEntries(input: PersistenceElement, header: WadHeader): WadDirectory {
        const count = header.getLumpCount();
        const identification = header.getIdentification();
        const lumps = new ArrayList<WadLump>(count);
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
        const lumpsLabelRef = input.startLabel(WadArchivePersistence.DIRECTORY_TYPE, "lumps");
        for (let i = 0; i < count; i++) {
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
            const labelRef = input.startLabel(WadArchivePersistence.LUMP_TYPE, "lump");
            const position = WadArchivePersistence.readInt(input);
            const size = WadArchivePersistence.readInt(input);
            const name = WadArchivePersistence.check(
                () => input.readFixedSizeAsciiString(WadArchivePersistence.NAME_SIZE),
                "read the directory",
            );
            lumps.add(new WadLump(name, position, size));
            input.endLabel(labelRef);
        }
        input.endLabel(lumpsLabelRef);
        return new WadDirectory(identification, lumps);
    }

    public static importLump(input: PersistenceElement, lump: WadLump): ArrayList<number> {
        const bytes = new ArrayList<number>(lump.getSize() > 0 ? lump.getSize() : 0);
        if (lump.getSize() <= 0) {
            return bytes;
        }
        /// OWN: released at the end of this function
        const data = new Uint8Array(lump.getSize());
        WadArchivePersistence.check(() => {
            input.seek(lump.getPosition());
            input.readBytes(data, 0, lump.getSize());
        }, "read a lump");
        for (let i = 0; i < lump.getSize(); i++) {
            bytes.add(data[i]!);
        }
        return bytes;
    }

    /**
    The header, at the position of the element, with the position of the
    directory in the file
    */
    public static exportHeader(out: PersistenceElement, directory: WadDirectory, directoryPosition: number): void {
        WadArchivePersistence.writeText(out, directory.getIdentification(), WadArchivePersistence.IDENTIFICATION_SIZE);
        WadArchivePersistence.check(() => out.writeInt32LE(directory.getLumpCount()), "write the header");
        WadArchivePersistence.check(() => out.writeInt32LE(directoryPosition), "write the header");
    }

    /**
    The entries of the directory, at the position of the element
    */
    public static exportDirectory(out: PersistenceElement, directory: WadDirectory): void {
        for (let i = 0; i < directory.getLumpCount(); i++) {
            const lump = directory.getLump(i);
            WadArchivePersistence.check(() => out.writeInt32LE(lump.getPosition()), "write the directory");
            WadArchivePersistence.check(() => out.writeInt32LE(lump.getSize()), "write the directory");
            WadArchivePersistence.writeText(out, lump.getName(), WadArchivePersistence.NAME_SIZE);
        }
    }
}
