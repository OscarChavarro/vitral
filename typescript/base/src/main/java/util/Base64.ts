import { IllegalArgumentException } from "../lang/IllegalArgumentException.js";

const ALPHABET = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
const PADDING = 0x3d;

/** Emulation of `java.util.Base64.Encoder` (see `Base64.getEncoder`). */
export class Base64Encoder {
    /// BORROW: `bytesRef`: valid during the call
    public encodeToString(bytesRef: Uint8Array): string {
        let text = "";
        for (let i = 0; i < bytesRef.length; i += 3) {
            const count: number = bytesRef.length - i;
            const bits: number = ((bytesRef[i] ?? 0) << 16) | ((bytesRef[i + 1] ?? 0) << 8) | (bytesRef[i + 2] ?? 0);
            text += ALPHABET.charAt((bits >> 18) & 63) + ALPHABET.charAt((bits >> 12) & 63);
            text += count > 1 ? ALPHABET.charAt((bits >> 6) & 63) : "=";
            text += count > 2 ? ALPHABET.charAt(bits & 63) : "=";
        }
        return text;
    }

    /** As `encodeToString`, but gives the characters as bytes. */
    /// BORROW: `bytesRef`: valid during the call
    public encode(bytesRef: Uint8Array): Uint8Array {
        return new TextEncoder().encode(this.encodeToString(bytesRef));
    }
}

/** Emulation of `java.util.Base64.Decoder` (see `Base64.getDecoder`). */
export class Base64Decoder {
    /**
    As in Java, the padding may be absent, but not incomplete.
    @param source the text, or its characters as bytes
    @throws IllegalArgumentException if the text is not in Base64
    */
    public decode(source: string | Uint8Array): Uint8Array {
        const characters: Uint8Array =
            typeof source === "string"
                ? Uint8Array.from(source, (character: string): number => Math.min(character.charCodeAt(0), 0xff))
                : source;
        const length: number = characters.length;
        if (length === 1) {
            throw new IllegalArgumentException("Input byte[] should at least have 2 bytes for base64 bytes");
        }

        const bytes: Uint8Array = new Uint8Array(Math.floor((length * 3) / 4));
        let size = 0;
        let bits = 0;
        // Position of the 6 bits of the next character in the group of 24
        let shift = 18;
        let position = 0;
        while (position < length) {
            const character: number = characters[position]!;
            position++;
            if (character === PADDING) {
                // xx== or xxx=
                if (shift === 18 || shift === 12 || (shift === 6 && characters[position++] !== PADDING)) {
                    throw new IllegalArgumentException("Input byte array has wrong 4-byte ending unit");
                }
                break;
            }
            const value: number = ALPHABET.indexOf(String.fromCharCode(character));
            if (value < 0) {
                throw new IllegalArgumentException("Illegal base64 character " + character.toString(16));
            }
            bits |= value << shift;
            shift -= 6;
            if (shift < 0) {
                bytes[size] = bits >> 16;
                bytes[size + 1] = bits >> 8;
                bytes[size + 2] = bits;
                size += 3;
                shift = 18;
                bits = 0;
            }
        }
        if (shift === 12) {
            throw new IllegalArgumentException("Last unit does not have enough valid bits");
        }
        if (shift === 6 || shift === 0) {
            bytes[size] = bits >> 16;
            size++;
        }
        if (shift === 0) {
            bytes[size] = bits >> 8;
            size++;
        }
        if (position < length) {
            throw new IllegalArgumentException("Input byte array has incorrect ending byte at " + position);
        }
        return bytes.slice(0, size);
    }
}

/**
Emulation of `java.util.Base64`, with the basic alphabet of RFC 4648 and
padding.
*/
export class Base64 {
    private static readonly ENCODER = new Base64Encoder();
    private static readonly DECODER = new Base64Decoder();

    private constructor() {}

    public static getEncoder(): Base64Encoder {
        return Base64.ENCODER;
    }

    public static getDecoder(): Base64Decoder {
        return Base64.DECODER;
    }
}
