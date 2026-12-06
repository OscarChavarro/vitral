// TypeScript only: the web elements have no Java counterpart.
import { describe, expect, it } from "vitest";
import { EOFException } from "java/io/EOFException.js";
import { IOException } from "java/io/IOException.js";
import { ByteArraySource } from "vsdk/toolkit/io/ByteArraySource.js";
import { HttpRangeByteSource } from "vsdk/toolkit/io/HttpRangeByteSource.js";
import { PersistenceDataNotLoadedException } from "vsdk/toolkit/io/PersistenceDataNotLoadedException.js";
import { WebPersistenceElement } from "vsdk/toolkit/io/WebPersistenceElement.js";

const SIZE = 200000;

function resource(): Uint8Array {
    const bytes = new Uint8Array(SIZE);
    for (let i = 0; i < SIZE; i++) {
        bytes[i] = (i * 7) & 0xff;
    }
    return bytes;
}

/** A `fetch` over the bytes that answers HEAD and range requests, and records the requests. */
function server(bytes: Uint8Array, options: { ranges: boolean; head: boolean }, requests: string[]): typeof fetch {
    return (_input, init) => {
        const range = new Headers(init?.headers).get("Range");
        const method = init?.method ?? "GET";
        requests.push(method + (range === null ? "" : " " + range));
        if (method === "HEAD") {
            return Promise.resolve(
                options.head
                    ? new Response(null, { status: 200, headers: { "Content-Length": String(bytes.length) } })
                    : new Response(null, { status: 405 }),
            );
        }
        if (range !== null && options.ranges) {
            const [from, to] = range.replace("bytes=", "").split("-").map(Number);
            return Promise.resolve(new Response(bytes.slice(from!, to! + 1), { status: 206 }));
        }
        return Promise.resolve(new Response(bytes.slice(), { status: 200 }));
    };
}

describe("WebPersistenceElementTest", () => {
    it("given_aByteArraySource_when_reading_then_readsTypedValuesAndSeeks", async () => {
        // 1. Arrange
        const bytes = Uint8Array.of(0x78, 0x56, 0x34, 0x12, 0x00, 0x00, 0xc0, 0x3f, 0x61, 0x62, 0x00, 0x7a);
        const element = await WebPersistenceElement.open(new ByteArraySource(bytes));

        // Action / Assert
        expect(element.length()).toBe(12);
        expect(element.readInt32LE()).toBe(0x12345678);
        expect(element.readFloat32LE()).toBe(1.5);
        expect(element.readAsciiString()).toBe("ab");
        expect(element.position()).toBe(11);
        element.seek(0);
        expect(element.readUInt16BE()).toBe(0x7856);
        expect(() => element.readFixedSizeAsciiString(20)).toThrow(EOFException);
        expect(element.position()).toBe(12);
        expect(() => element.writeInt8(1)).toThrow(IOException);
    });

    it("given_aServerWithRanges_when_openedWithoutPreload_then_loadsOnlyTheRangesAskedFor", async () => {
        // 1. Arrange
        const bytes = resource();
        const requests: string[] = [];
        const source = new HttpRangeByteSource(
            "http://test/model.bin",
            server(bytes, { ranges: true, head: true }, requests),
        );

        // Action
        const element = await WebPersistenceElement.open(source, { preload: "none" });
        element.seek(150000);
        let missing: PersistenceDataNotLoadedException | null = null;
        try {
            element.readUInt8();
        } catch (e) {
            missing = e as PersistenceDataNotLoadedException;
        }
        await source.load(missing!.getStart(), missing!.getEnd());

        // Assert
        expect(missing).toBeInstanceOf(PersistenceDataNotLoadedException);
        expect(missing!.getStart()).toBe(150000);
        expect(element.position()).toBe(150000);
        expect(element.readUInt8()).toBe(bytes[150000]);
        expect(requests).toEqual(["HEAD", "GET bytes=131072-196607"]);
        expect(source.isLoaded(0, 1)).toBe(false);
    });

    it("given_aServerWithRanges_when_openedWithPreload_then_readsEveryByte", async () => {
        // 1. Arrange
        const bytes = resource();
        const requests: string[] = [];
        const source = new HttpRangeByteSource(
            "http://test/model.bin",
            server(bytes, { ranges: true, head: true }, requests),
        );

        // Action
        const element = await WebPersistenceElement.open(source);
        const read = new Uint8Array(SIZE);
        element.readBytes(read, 0, SIZE);

        // Assert
        expect(read).toEqual(bytes);
        expect(requests).toEqual(["HEAD", "GET bytes=0-199999"]);
    });

    it("given_aServerWithoutRangesNorHead_when_opened_then_keepsTheWholeResource", async () => {
        // 1. Arrange
        const bytes = resource();
        const requests: string[] = [];
        const source = new HttpRangeByteSource(
            "http://test/model.bin",
            server(bytes, { ranges: false, head: false }, requests),
        );

        // Action
        const element = await WebPersistenceElement.open(source, { preload: "none" });
        element.seek(SIZE - 4);

        // Assert
        expect(element.length()).toBe(SIZE);
        expect(source.isLoaded(0, SIZE)).toBe(true);
        expect(element.readUInt8()).toBe(bytes[SIZE - 4]);
        expect(requests).toEqual(["HEAD", "GET"]);
    });

    it("given_aServerIgnoringRanges_when_loadingAPart_then_keepsTheWholeAnswer", async () => {
        // 1. Arrange
        const bytes = resource();
        const requests: string[] = [];
        const source = new HttpRangeByteSource(
            "http://test/model.bin",
            server(bytes, { ranges: false, head: true }, requests),
        );

        // Action
        await source.load(100, 200);

        // Assert
        expect(source.isLoaded(0, SIZE)).toBe(true);
        expect(requests).toEqual(["HEAD", "GET bytes=0-65535"]);
    });

    it("given_anUnreachableServer_when_opened_then_throwsIOException", async () => {
        // 1. Arrange
        const source = new HttpRangeByteSource("http://test/missing.bin", () =>
            Promise.resolve(new Response(null, { status: 404 })),
        );

        // Action / Assert
        await expect(WebPersistenceElement.open(source)).rejects.toBeInstanceOf(IOException);
    });
});
