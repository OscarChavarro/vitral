// Translation of cpp/base/src/test/vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistenceTest.cpp
import { describe, it, type TestContext } from "vitest";
import { ByteArrayOutputStream } from "@vitral/base/java/io/ByteArrayOutputStream";
import { IOException } from "@vitral/base/java/io/IOException";
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { FilePersistenceElement } from "@vitral/base/vsdk/toolkit/io/FilePersistenceElement";
import { WadArchivePersistence } from "@vitral/base/vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence";
import { WadDirectory } from "@vitral/base/vsdk/toolkit/io/geometry/doom/wad/WadDirectory";
import { WadLump } from "@vitral/base/vsdk/toolkit/io/geometry/doom/wad/WadLump";
import {
    expectEq,
    expectGe,
    expectThrow,
    expectTrue,
} from "../../../../../../../../../base/src/test/vsdk/toolkit/GTestAssertions.js";
import { DoomTestWads } from "./DoomTestWads.js";

/**
The tests of WadArchivePersistence, with their helpers. They live in
`@vitral/fs` because some of them read the WAD files of the tests. The C++
`memcmp` of the bytes written is a comparison byte by byte.
*/
describe("WadArchivePersistenceTest", () => {
    /**
    A WAD of two lumps: the header, the bytes of the lumps and the directory
    */
    const writeSmallWad = (): ByteArrayOutputStream => {
        const lumps = new ArrayList<WadLump>();
        lumps.add(new WadLump("FIRST", WadArchivePersistence.HEADER_SIZE, 3));
        lumps.add(new WadLump("SECOND", WadArchivePersistence.HEADER_SIZE + 3, 0));
        const directory = new WadDirectory("PWAD", lumps);
        const data = Uint8Array.from([7, 8, 9]);
        const bytes = new ByteArrayOutputStream();
        const out = new FilePersistenceElement(bytes);
        WadArchivePersistence.exportHeader(out, directory, WadArchivePersistence.HEADER_SIZE + 3);
        out.writeBytes(data, 0, 3);
        WadArchivePersistence.exportDirectory(out, directory);
        return bytes;
    };

    /**
    The first difference of two byte sequences, as `memcmp`: 0 when they are equal
    */
    const compare = (written: Uint8Array, from: number, expected: ArrayList<number>): number => {
        for (let i = 0; i < expected.size(); i++) {
            if (written[from + i]! !== expected.get(i)) {
                return written[from + i]! - expected.get(i);
            }
        }
        return 0;
    };

    it("ReadsWhatItWrites", () => {
        // Arrange
        const bytes = writeSmallWad();
        const input = FilePersistenceElement.ofBytes(bytes.toByteArray());

        // Action
        const directory = WadArchivePersistence.importDirectory(input);
        const first = WadArchivePersistence.importLump(input, directory.getLump(0));
        const second = WadArchivePersistence.importLump(input, directory.getLump(1));

        // Assert
        expectEq(WadArchivePersistence.HEADER_SIZE + 3 + 2 * WadArchivePersistence.ENTRY_SIZE, bytes.size());
        expectTrue(directory.getIdentification() === "PWAD");
        expectEq(2, directory.getLumpCount());
        expectTrue(directory.getLump(1).getName() === "SECOND");
        expectEq(1, directory.findLump("second"));
        expectEq(-1, directory.findLump("THIRD"));
        expectEq(3, first.size());
        expectEq(9, first.get(2));
        expectEq(0, second.size());
    });

    it("AShortFileIsNotAWad", () => {
        const bytes = Uint8Array.from([
            "I".charCodeAt(0),
            "W".charCodeAt(0),
            "A".charCodeAt(0),
            "D".charCodeAt(0),
            1,
            0,
        ]);
        const input = FilePersistenceElement.ofBytes(bytes);
        expectThrow(IOException, () => WadArchivePersistence.importDirectory(input));
    });

    /**
    The header and the directory of a WAD file of the tests, written as they were
    */
    const expectTheDirectoryWrittenAsItWas = (context: TestContext, fileName: string): void => {
        // Arrange
        const path = DoomTestWads.pathOf(fileName);
        const input = DoomTestWads.open(path);
        if (input === null) {
            context.skip(DoomTestWads.notFound(fileName));
        }
        const directory = WadArchivePersistence.importDirectory(input);
        const header = WadArchivePersistence.importLump(input, new WadLump("", 0, WadArchivePersistence.HEADER_SIZE));
        const directoryPosition =
            header.get(8) | (header.get(9) << 8) | (header.get(10) << 16) | (header.get(11) << 24);
        const entries = WadArchivePersistence.importLump(
            input,
            new WadLump("", directoryPosition, directory.getLumpCount() * WadArchivePersistence.ENTRY_SIZE),
        );
        input.close();

        // Action
        const bytes = new ByteArrayOutputStream();
        const out = new FilePersistenceElement(bytes);
        WadArchivePersistence.exportHeader(out, directory, directoryPosition);
        WadArchivePersistence.exportDirectory(out, directory);

        // Assert
        expectTrue(directory.getIdentification() === "IWAD");
        expectGe(directory.findLump("E1M1"), 0);
        expectEq(header.size() + entries.size(), bytes.size());
        expectEq(0, compare(bytes.toByteArray(), 0, header));
        expectEq(0, compare(bytes.toByteArray(), header.size(), entries));
    };

    it("WritesTheDirectoryOfDoomAsItWas", (context: TestContext) => {
        expectTheDirectoryWrittenAsItWas(context, "doom.wad");
    });

    it("WritesTheDirectoryOfTheSharewareWadAsItWas", (context: TestContext) => {
        expectTheDirectoryWrittenAsItWas(context, "doomShareware.wad");
    });
});
