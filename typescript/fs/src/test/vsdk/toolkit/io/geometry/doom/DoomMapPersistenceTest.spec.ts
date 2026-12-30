// Translation of cpp/base/src/test/vsdk/toolkit/io/geometry/doom/DoomMapPersistenceTest.cpp
import { describe, it, type TestContext } from "vitest";
import { ByteArrayOutputStream } from "@vitral/base/java/io/ByteArrayOutputStream";
import { IOException } from "@vitral/base/java/io/IOException";
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { Bounds2Di } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Bounds2Di";
import { Vector2Di } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector2Di";
import { DoomBspNode } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomBspNode";
import { DoomBspTree } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomBspTree";
import type { DoomLineBlockGrid } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomLineBlockGrid";
import { DoomMapThingType } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomMapThingType";
import { DoomSkyBackground } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomSkyBackground";
import { FilePersistenceElement } from "@vitral/base/vsdk/toolkit/io/FilePersistenceElement";
import type { PersistenceElement } from "@vitral/base/vsdk/toolkit/io/PersistenceElement";
import { DoomMapPersistence } from "@vitral/base/vsdk/toolkit/io/geometry/doom/DoomMapPersistence";
import { WadArchivePersistence } from "@vitral/base/vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence";
import { WadDirectory } from "@vitral/base/vsdk/toolkit/io/geometry/doom/wad/WadDirectory";
import { WadLump } from "@vitral/base/vsdk/toolkit/io/geometry/doom/wad/WadLump";
import {
    expectEq,
    expectFalse,
    expectTrue,
} from "../../../../../../../../base/src/test/vsdk/toolkit/GTestAssertions.js";
import { DoomTestWads } from "./wad/DoomTestWads.js";

/**
A lump of a WAD file: its name and its bytes (the nested class `TestLump`
of the C++ test)
*/
class TestLump {
    private readonly name: string;
    private readonly bytes: ArrayList<number>;

    public constructor(inName = "", inBytes: ArrayList<number> = new ArrayList<number>()) {
        this.name = inName;
        this.bytes = inBytes;
    }

    public getName(): string {
        return this.name;
    }

    public getBytes(): ArrayList<number> {
        return this.bytes;
    }

    public getLength(): number {
        return this.bytes.size();
    }

    public getData(): Uint8Array {
        return Uint8Array.from(this.bytes);
    }
}

/**
The tests of DoomMapPersistence, with their helpers. They live in
`@vitral/fs` because they read the WAD files of the tests. The C++ `memcmp`
of the bytes written is a comparison byte by byte.
*/
describe("DoomMapPersistenceTest", () => {
    /**
    The first difference of two byte sequences, as `memcmp`: 0 when they are equal
    */
    const memcmp = (a: Uint8Array, b: Uint8Array, length: number): number => {
        for (let i = 0; i < length; i++) {
            if (a[i]! !== b[i]!) {
                return a[i]! - b[i]!;
            }
        }
        return 0;
    };

    /**
    Every lump of a WAD file of the tests, read with the directory of the file
    */
    const readWad = (fileName: string): ArrayList<TestLump> => {
        const lumps = new ArrayList<TestLump>();
        const path = DoomTestWads.pathOf(fileName);
        const input = DoomTestWads.open(path);
        if (input === null) {
            return lumps;
        }
        const directory = WadArchivePersistence.importDirectory(input);
        for (let i = 0; i < directory.getLumpCount(); i++) {
            const lump = directory.getLump(i);
            lumps.add(new TestLump(lump.getName(), WadArchivePersistence.importLump(input, lump)));
        }
        input.close();
        return lumps;
    };

    const isMap = (lumps: ArrayList<TestLump>, i: number): boolean => {
        return i + 10 < lumps.size() && lumps.get(i + DoomMapPersistence.THINGS_LUMP).getName() === "THINGS";
    };

    /**
    Reads a lump with `importLump`, writes it back with `write` and compares the bytes
    */
    const expectRoundTrip = <T>(
        lump: TestLump,
        importLump: (input: PersistenceElement, length: number) => T,
        write: (out: PersistenceElement, model: T) => void,
        recordSize: number,
        where: string,
    ): void => {
        const input = FilePersistenceElement.ofBytes(lump.getData());
        const model = importLump(input, lump.getLength());
        const bytes = new ByteArrayOutputStream();
        const out = new FilePersistenceElement(bytes);
        write(out, model);
        const length = lump.getLength() - (lump.getLength() % recordSize);
        expectEq(bytes.size(), length, where);
        expectEq(0, memcmp(bytes.toByteArray(), lump.getData(), length), where);
    };

    const expectRejectRoundTrip = (lump: TestLump, sectorCount: number, where: string): void => {
        const input = FilePersistenceElement.ofBytes(lump.getData());
        const reject = DoomMapPersistence.importReject(input, lump.getLength(), sectorCount);
        const bytes = new ByteArrayOutputStream();
        const out = new FilePersistenceElement(bytes);
        DoomMapPersistence.exportReject(out, reject);
        expectEq(bytes.size(), lump.getLength(), where);
        expectEq(0, memcmp(bytes.toByteArray(), lump.getData(), lump.getLength()), where);
    };

    const blockMapExport = (out: PersistenceElement, blockMap: DoomLineBlockGrid): void => {
        DoomMapPersistence.exportBlockMap(out, blockMap);
    };

    /**
    The lump with zeros after the end of the texture names of each record (at nameOffsets, 8 bytes each): a name
    ends at its first null character, and some side definitions of E4M7 of The Ultimate Doom have bytes of the
    memory of the editor after it
    */
    const withCleanNames = (lump: TestLump, recordSize: number, nameOffsets: number[], nameCount: number): TestLump => {
        const bytes = new ArrayList<number>(lump.getBytes());
        for (let record = 0; record + recordSize <= lump.getLength(); record += recordSize) {
            for (let n = 0; n < nameCount; n++) {
                let ended = false;
                for (let k = 0; k < 8; k++) {
                    const at = record + nameOffsets[n]! + k;
                    const c = bytes.get(at);
                    ended = ended || c === 0;
                    bytes.set(at, ended ? 0 : c);
                }
            }
        }
        return new TestLump(lump.getName(), bytes);
    };

    /**
    Every map of a WAD: each geometry lump is written back as it was read
    */
    const expectMapsRoundTrip = (fileName: string): number => {
        const lumps = readWad(fileName);
        let maps = 0;
        for (let i = 0; i < lumps.size(); i++) {
            if (!isMap(lumps, i)) {
                continue;
            }
            maps++;
            const where = fileName + " " + lumps.get(i).getName();
            expectRoundTrip(
                lumps.get(i + DoomMapPersistence.LINE_DEFS_LUMP),
                DoomMapPersistence.importLineDefs,
                DoomMapPersistence.exportLineDefs,
                DoomMapPersistence.LINE_DEF_SIZE,
                where,
            );
            const sideDefNames = [4, 12, 20];
            expectRoundTrip(
                withCleanNames(
                    lumps.get(i + DoomMapPersistence.SIDE_DEFS_LUMP),
                    DoomMapPersistence.SIDE_DEF_SIZE,
                    sideDefNames,
                    3,
                ),
                DoomMapPersistence.importSideDefs,
                DoomMapPersistence.exportSideDefs,
                DoomMapPersistence.SIDE_DEF_SIZE,
                where,
            );
            expectRoundTrip(
                lumps.get(i + DoomMapPersistence.VERTEXES_LUMP),
                DoomMapPersistence.importVertices,
                DoomMapPersistence.exportVertices,
                DoomMapPersistence.VERTEX_SIZE,
                where,
            );
            expectRoundTrip(
                lumps.get(i + DoomMapPersistence.SEGS_LUMP),
                DoomMapPersistence.importSegs,
                DoomMapPersistence.exportSegs,
                DoomMapPersistence.SEG_SIZE,
                where,
            );
            expectRoundTrip(
                lumps.get(i + DoomMapPersistence.SUB_SECTORS_LUMP),
                DoomMapPersistence.importSubSectors,
                DoomMapPersistence.exportSubSectors,
                DoomMapPersistence.SUB_SECTOR_SIZE,
                where,
            );
            expectRoundTrip(
                lumps.get(i + DoomMapPersistence.NODES_LUMP),
                DoomMapPersistence.importNodes,
                DoomMapPersistence.exportNodes,
                DoomMapPersistence.NODE_SIZE,
                where,
            );
            const sectorNames = [4, 12];
            expectRoundTrip(
                withCleanNames(
                    lumps.get(i + DoomMapPersistence.SECTORS_LUMP),
                    DoomMapPersistence.SECTOR_SIZE,
                    sectorNames,
                    2,
                ),
                DoomMapPersistence.importSectors,
                DoomMapPersistence.exportSectors,
                DoomMapPersistence.SECTOR_SIZE,
                where,
            );
            expectRoundTrip(
                lumps.get(i + DoomMapPersistence.BLOCK_MAP_LUMP),
                DoomMapPersistence.importBlockMap,
                blockMapExport,
                2,
                where,
            );
            expectRejectRoundTrip(
                lumps.get(i + DoomMapPersistence.REJECT_LUMP),
                Math.trunc(lumps.get(i + DoomMapPersistence.SECTORS_LUMP).getLength() / DoomMapPersistence.SECTOR_SIZE),
                where,
            );
        }
        return maps;
    };

    /**
    The element of a WAD file of the tests, or null when it is not there
    */
    const openWad = (fileName: string): FilePersistenceElement | null => {
        const path = DoomTestWads.pathOf(fileName);
        return DoomTestWads.open(path);
    };

    it("DoomMapsRoundTrip", (context: TestContext) => {
        const maps = expectMapsRoundTrip("doom.wad");
        if (maps === 0) {
            context.skip(DoomTestWads.notFound("doom.wad"));
        }
        expectEq(maps, 36);
    }, 300000);

    it("SharewareMapsRoundTrip", (context: TestContext) => {
        const maps = expectMapsRoundTrip("doomShareware.wad");
        if (maps === 0) {
            context.skip(DoomTestWads.notFound("doomShareware.wad"));
        }
        expectEq(maps, 36);
    }, 300000);

    it("ReadsAMapOfAWadFile", (context: TestContext) => {
        // Arrange
        const path = DoomTestWads.pathOf("doom.wad");
        const input = DoomTestWads.open(path);
        if (input === null) {
            context.skip(DoomTestWads.notFound("doom.wad"));
        }
        const directory = WadArchivePersistence.importDirectory(input);
        const marker = directory.findLump("E1M1");

        // Action
        const maps = DoomMapPersistence.findMaps(directory);
        const map = DoomMapPersistence.importMap(input, directory, marker, new DoomSkyBackground("F_SKY1", "SKY1"));
        input.close();

        // Assert
        expectEq(36, maps.size());
        expectEq(marker, maps.get(0));
        expectFalse(DoomMapPersistence.isMapMarker(directory, marker + 1));
        expectTrue(map.getName() === "E1M1");
        expectTrue(map.getSkyBackground().getTexture() === "SKY1");
        expectEq(
            Math.trunc(
                directory.getLump(marker + DoomMapPersistence.VERTEXES_LUMP).getSize() / DoomMapPersistence.VERTEX_SIZE,
            ),
            map.getVertices().size(),
        );
        expectEq(
            Math.trunc(
                directory.getLump(marker + DoomMapPersistence.SECTORS_LUMP).getSize() / DoomMapPersistence.SECTOR_SIZE,
            ),
            map.getSectors().size(),
        );
        expectEq(
            Math.trunc(
                directory.getLump(marker + DoomMapPersistence.LINE_DEFS_LUMP).getSize() /
                    DoomMapPersistence.LINE_DEF_SIZE,
            ),
            map.getLines().size(),
        );
        expectEq(
            Math.trunc(
                directory.getLump(marker + DoomMapPersistence.NODES_LUMP).getSize() / DoomMapPersistence.NODE_SIZE,
            ),
            map.getNodes().size(),
        );
        expectEq(
            directory.getLump(marker + DoomMapPersistence.REJECT_LUMP).getSize(),
            map.getSectorReachRejectionTable().getBytes().size(),
        );
    });

    it("TheNodesOfEveryMapAreATreeWithTheLastNodeAsRoot", (context: TestContext) => {
        // Arrange
        const input = DoomTestWads.open(DoomTestWads.pathOf("doom.wad"));
        if (input === null) {
            context.skip(DoomTestWads.notFound("doom.wad"));
        }
        const directory = WadArchivePersistence.importDirectory(input);
        const maps = DoomMapPersistence.findMaps(directory);

        for (const marker of maps) {
            // Action
            const map = DoomMapPersistence.importMap(input, directory, marker, new DoomSkyBackground("F_SKY1", "SKY1"));
            const tree = new DoomBspTree(map.getNodes());

            // Assert: the root is the last node, and every node hangs from it, named by one parent only
            expectEq(tree.getRoot(), map.getNodes().size() - 1);
            let namedChildren = 0;
            for (let i = 0; i < tree.getNumberOfNodes(); i++) {
                expectTrue(tree.getDepth(i) >= 0);
                for (let side = 0; side < 2; side++) {
                    if (tree.getChildNode(i, side) !== DoomBspTree.NO_NODE) {
                        namedChildren++;
                    }
                }
            }
            expectEq(namedChildren, tree.getNumberOfNodes() - 1);
        }
        input.close();
    }, 300000);

    it("AMapWhoseSegsReferToNoLineIsNotRead", (context: TestContext) => {
        // Arrange: a WAD with the lumps of E1M1 of doom.wad, whose first seg
        // refers to the line 0x7fff
        const input = openWad("doom.wad");
        if (input === null) {
            context.skip(DoomTestWads.notFound("doom.wad"));
        }
        const original = WadArchivePersistence.importDirectory(input);
        const marker = original.findLump("E1M1");
        const lumps = new ArrayList<WadLump>();
        const contents = new ArrayList<ArrayList<number>>();
        let position = WadArchivePersistence.HEADER_SIZE;
        for (let i = 0; i <= DoomMapPersistence.BLOCK_MAP_LUMP; i++) {
            const lump = original.getLump(marker + i);
            const bytes = WadArchivePersistence.importLump(input, lump);
            if (i === DoomMapPersistence.SEGS_LUMP) {
                // The line of a seg is its fourth short
                bytes.set(6, 0xff);
                bytes.set(7, 0x7f);
            }
            lumps.add(new WadLump(lump.getName(), position, lump.getSize()));
            contents.add(bytes);
            position += lump.getSize();
        }
        input.close();
        const directory = new WadDirectory("PWAD", lumps);
        const bytes = new ByteArrayOutputStream();
        const out = new FilePersistenceElement(bytes);
        WadArchivePersistence.exportHeader(out, directory, position);
        for (let i = 0; i < contents.size(); i++) {
            if (contents.get(i).size() > 0) {
                out.writeBytes(Uint8Array.from(contents.get(i)), 0, contents.get(i).size());
            }
        }
        WadArchivePersistence.exportDirectory(out, directory);
        const wad = FilePersistenceElement.ofBytes(bytes.toByteArray());

        // Action
        let message = "";
        try {
            DoomMapPersistence.importMap(wad, directory, 0, new DoomSkyBackground("F_SKY1", "SKY1"));
        } catch (e) {
            if (!(e instanceof IOException)) {
                throw e;
            }
            message = e.getMessage() ?? "";
        }

        // Assert
        expectEq("DoomMapPersistence: seg 0 refers to 32767 of 486", message);
    });

    it("ReadsTheRecords", () => {
        // Arrange: one vertex and one node, little endian
        const vertex = Uint8Array.from([0x40, 0x00, 0xe0, 0xff]);
        const node = Uint8Array.from([
            0x10,
            0x00,
            0x20,
            0x00,
            0x00,
            0x00,
            0x40,
            0x00, // partition
            0x40,
            0x00,
            0x00,
            0x00,
            0x10,
            0x00,
            0x30,
            0x00, // right: top, bottom, left, right
            0x40,
            0x00,
            0x00,
            0x00,
            0xf0,
            0xff,
            0x10,
            0x00, // left
            0x03,
            0x00,
            0x05,
            0x80, // children
        ]);
        const vertexIn = FilePersistenceElement.ofBytes(vertex);
        const nodeIn = FilePersistenceElement.ofBytes(node);

        // Action
        const vertices = DoomMapPersistence.importVertices(vertexIn, 4);
        const nodes = DoomMapPersistence.importNodes(nodeIn, 28);

        // Assert
        expectEq(vertices.size(), 1);
        expectTrue(vertices.get(0).equals(new Vector2Di(64, -32)));
        expectEq(nodes.size(), 1);
        expectTrue(nodes.get(0).getPartitionOrigin().equals(new Vector2Di(16, 32)));
        expectTrue(nodes.get(0).getPartitionDirection().equals(new Vector2Di(0, 64)));
        expectTrue(
            nodes
                .get(0)
                .getRightBounds()
                .equals(new Bounds2Di(new Vector2Di(16, 0), new Vector2Di(48, 64))),
        );
        expectTrue(
            nodes
                .get(0)
                .getLeftBounds()
                .equals(new Bounds2Di(new Vector2Di(-16, 0), new Vector2Di(16, 64))),
        );
        expectEq(nodes.get(0).getRightChild(), 3);
        expectTrue(DoomBspNode.isLeaf(nodes.get(0).getLeftChild()));
        expectEq(DoomBspNode.indexOf(nodes.get(0).getLeftChild()), 5);
    });

    it("ReadsAndWritesTheThingsOfAMap", (context: TestContext) => {
        // Arrange
        const input = openWad("doom.wad");
        if (input === null) {
            context.skip(DoomTestWads.notFound("doom.wad"));
        }
        const directory = WadArchivePersistence.importDirectory(input);
        const marker = directory.findLump("E1M1");
        const lump = directory.getLump(marker + DoomMapPersistence.THINGS_LUMP);
        const original = WadArchivePersistence.importLump(input, lump);

        // Action
        const things = DoomMapPersistence.importMapThings(input, directory, marker);
        input.close();
        const bytes = new ByteArrayOutputStream();
        const out = new FilePersistenceElement(bytes);
        DoomMapPersistence.exportThings(out, things);

        // Assert: the first player starts at (1056, -3616), facing +y
        expectEq(Math.trunc(lump.getSize() / DoomMapPersistence.THING_SIZE), things.size());
        let starts = 0;
        for (let i = 0; i < things.size(); i++) {
            if (things.get(i).getThingType() === DoomMapThingType.PLAYER_1_START) {
                starts++;
                expectEq(1056, things.get(i).getPosition().x());
                expectEq(-3616, things.get(i).getPosition().y());
                expectEq(90, things.get(i).getAngle());
            }
        }
        expectEq(1, starts);
        expectEq(original.size(), bytes.size());
        expectEq(0, memcmp(Uint8Array.from(original), bytes.toByteArray(), original.size()));
    });
});
