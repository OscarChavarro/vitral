// Port of java/base/src/test/vsdk/toolkit/io/GzipPersistenceElementTest.java
import * as fs from "node:fs";
import { describe, expect, it } from "vitest";
import { EOFException } from "@vitral/base/java/io/EOFException";
import type { PersistenceElement } from "@vitral/base/vsdk/toolkit/io/PersistenceElement";
import { FilePersistenceElement } from "../../../../main/vsdk/toolkit/io/FilePersistenceElement";
import { GzipPersistenceElement } from "../../../../main/vsdk/toolkit/io/GzipPersistenceElement";
import { VITRAL_REPOSITORY_ROOT } from "../ReaderTestPaths.js";

/**
`GzipPersistenceElement` over `etc/geometry/vrml/earth.wrl.gz`, made by `gzip`
from `etc/geometry/vrml/earth.wrl`.
TypeScript port note: the element inflates with `node:zlib`, so the C++ test
of a build without zlib has no TypeScript counterpart.
*/
describe("GzipPersistenceElementTest", () => {
    const PLAIN = VITRAL_REPOSITORY_ROOT + "/etc/geometry/vrml/earth.wrl";

    const COMPRESSED = VITRAL_REPOSITORY_ROOT + "/etc/geometry/vrml/earth.wrl.gz";

    function fileBytes(file: string): Uint8Array {
        try {
            return new Uint8Array(fs.readFileSync(file));
        } catch {
            return new Uint8Array(0);
        }
    }

    function elementOf(bytes: Uint8Array): PersistenceElement {
        return FilePersistenceElement.ofBytes(bytes);
    }

    /** Every byte the element gives, up to its end */
    function readAll(element: PersistenceElement): Uint8Array {
        const bytes: number[] = [];
        try {
            for (;;) {
                bytes.push(element.readUInt8());
            }
        } catch (caught) {
            if (!(caught instanceof EOFException)) {
                throw caught;
            }
            // The end of the bytes
        }
        return Uint8Array.from(bytes);
    }

    function concatenated(a: Uint8Array, b: Uint8Array): Uint8Array {
        const both = new Uint8Array(a.length + b.length);
        both.set(a, 0);
        both.set(b, a.length);
        return both;
    }

    it("given_elements_when_checkingTheMagicNumber_then_findsGzipAndKeepsThePosition", () => {
        // 1. Arrange
        const compressed = fileBytes(COMPRESSED);
        const plain = fileBytes(PLAIN);
        expect(compressed.length).toBeGreaterThan(2);
        const gzip = elementOf(compressed);
        const text = elementOf(plain);

        // Action and assert
        expect(GzipPersistenceElement.startsWithGzipMagic(gzip)).toBe(true);
        expect(GzipPersistenceElement.startsWithGzipMagic(text)).toBe(false);
        expect(gzip.position()).toBe(0);
        expect(gzip.readUInt8()).toBe(0x1f);
        expect(GzipPersistenceElement.startsWithGzipMagic(null)).toBe(false);
    });

    it("given_gzipFile_when_reading_then_givesTheBytesOfTheOriginal", () => {
        // 1. Arrange
        const compressed = fileBytes(COMPRESSED);
        const plain = fileBytes(PLAIN);
        expect(plain.length).toBeGreaterThan(0);
        const element = GzipPersistenceElement.of(elementOf(compressed));
        expect(element).not.toBeNull();

        // Action
        const inflated = readAll(element!);

        // Assert
        expect(GzipPersistenceElement.isAvailable()).toBe(true);
        expect(inflated).toEqual(plain);
        expect(element!.getProblem()).toBe("");
        expect(element!.isSeekable()).toBe(false);
    });

    it("given_twoGzipMembers_when_reading_then_givesBothOneAfterTheOther", () => {
        // 1. Arrange: RFC 1952, 2.2: a gzip file is a series of members
        const compressed = fileBytes(COMPRESSED);
        const plain = fileBytes(PLAIN);
        const element = GzipPersistenceElement.of(elementOf(concatenated(compressed, compressed)));

        // Action
        const inflated = readAll(element!);

        // Assert
        expect(inflated).toEqual(concatenated(plain, plain));
        expect(element!.getProblem()).toBe("");
    });

    it("given_zeroPaddingAfterTheLastMember_when_reading_then_ignoresIt", () => {
        // 1. Arrange: as Java's GZIPInputStream, bytes after the last member
        // that do not start another one are not data
        const compressed = fileBytes(COMPRESSED);
        const plain = fileBytes(PLAIN);
        const element = GzipPersistenceElement.of(elementOf(concatenated(compressed, new Uint8Array(16))));

        // Action
        const inflated = readAll(element!);

        // Assert
        expect(inflated).toEqual(plain);
        expect(element!.getProblem()).toBe("");
    });

    it("given_truncatedGzipFile_when_reading_then_endsAndTellsTheProblem", () => {
        // 1. Arrange
        const compressed = fileBytes(COMPRESSED);
        const plain = fileBytes(PLAIN);
        const half = compressed.slice(0, Math.trunc(compressed.length / 2));
        const element = GzipPersistenceElement.of(elementOf(half));

        // Action
        const inflated = readAll(element!);

        // Assert
        expect(inflated.length).toBeLessThan(plain.length);
        expect(inflated).toEqual(plain.slice(0, inflated.length));
        expect(element!.getProblem()).not.toBe("");
    });

    it("given_corruptGzipFile_when_reading_then_endsAndTellsTheProblem", () => {
        // 1. Arrange: a changed byte of the deflated data breaks its codes or
        // its CRC-32
        const compressed = fileBytes(COMPRESSED);
        const middle = Math.trunc(compressed.length / 2);
        compressed[middle] = compressed[middle]! ^ 0x5a;
        const element = GzipPersistenceElement.of(elementOf(compressed));

        // Action
        readAll(element!);

        // Assert
        expect(element!.getProblem()).not.toBe("");
    });
});
