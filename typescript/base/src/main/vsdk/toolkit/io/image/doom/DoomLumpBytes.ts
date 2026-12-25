import { IOException } from "../../../../../java/io/IOException.js";
import type { PersistenceElement } from "../../PersistenceElement.js";

/**
The bytes of a lump of the Doom engine, read at once, with the little
endian numbers of its records. A read past the end throws
IOException, with the name of the reader.

C++ keeps the bytes in a `java::ArrayList<unsigned char>`; this private
store is a `Uint8Array`, which holds the same bytes.
*/
export class DoomLumpBytes {
    private readonly reader: string;
    private readonly bytes: Uint8Array;

    /**
    Reads length bytes of the element, inside a label of the type
    */
    public constructor(input: PersistenceElement, length: number, inReader: string, type: string, name: string) {
        this.reader = inReader;
        if (length < 0) {
            this.fail("negative length");
        }
        this.bytes = new Uint8Array(length);
        /// BORROW: label of the persistence element; valid until its `endLabel`
        const labelRef = input.startLabel(type, name);
        let read = true;
        try {
            if (length !== 0) {
                input.readBytes(this.bytes, 0, length);
            }
        } catch (e) {
            if (!(e instanceof IOException)) {
                throw e;
            }
            read = false;
        }
        input.endLabel(labelRef);
        if (!read) {
            this.fail("can not read the lump");
        }
    }

    public size(): number {
        return this.bytes.length;
    }

    public readUnsignedByte(position: number): number {
        if (position < 0 || position >= this.size()) {
            this.fail("read past the end of the lump");
        }
        return this.bytes[position]!;
    }

    public readShort(position: number): number {
        const value = this.readUnsignedByte(position) | (this.readUnsignedByte(position + 1) << 8);
        return value >= 0x8000 ? value - 0x10000 : value;
    }

    public readInt(position: number): number {
        const value =
            (this.readUnsignedByte(position) |
                (this.readUnsignedByte(position + 1) << 8) |
                (this.readUnsignedByte(position + 2) << 16) |
                (this.readUnsignedByte(position + 3) << 24)) >>>
            0;
        return value | 0;
    }

    /**
    A name of 8 characters at most, up to its first null character
    */
    public readName(position: number): string {
        return this.readText(position, 8);
    }

    /**
    A text of length characters at most, up to its first null character
    */
    public readText(position: number, length: number): string {
        let text = "";
        for (let i = 0; i < length; i++) {
            const c = this.readUnsignedByte(position + i);
            if (c === 0) {
                break;
            }
            text += String.fromCharCode(c);
        }
        return text;
    }

    /**
    Throws IOException with the message
    */
    public fail(message: string): never {
        throw new IOException(this.reader + ": " + message);
    }
}
