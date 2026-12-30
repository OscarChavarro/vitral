import { IOException } from "../../../../../java/io/IOException.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { Bounds2Di } from "../../../mathCore/linealAlgebra/Bounds2Di.js";
import { Vector2Di } from "../../../mathCore/linealAlgebra/Vector2Di.js";
import { DoomBspLeaf } from "../../../environment/geometry/doom/DoomBspLeaf.js";
import { DoomBspLineSegment } from "../../../environment/geometry/doom/DoomBspLineSegment.js";
import { DoomBspNode } from "../../../environment/geometry/doom/DoomBspNode.js";
import { DoomLine } from "../../../environment/geometry/doom/DoomLine.js";
import { DoomLineBlockGrid } from "../../../environment/geometry/doom/DoomLineBlockGrid.js";
import { DoomLineSide } from "../../../environment/geometry/doom/DoomLineSide.js";
import { DoomMap } from "../../../environment/geometry/doom/DoomMap.js";
import { DoomMapThing } from "../../../environment/geometry/doom/DoomMapThing.js";
import { DoomSector } from "../../../environment/geometry/doom/DoomSector.js";
import { DoomSectorReachRejectionTable } from "../../../environment/geometry/doom/DoomSectorReachRejectionTable.js";
import type { DoomSkyBackground } from "../../../environment/geometry/doom/DoomSkyBackground.js";
import type { PersistenceElement } from "../../PersistenceElement.js";
import type { WadDirectory } from "./wad/WadDirectory.js";
import type { WadLump } from "./wad/WadLump.js";

/**
Reads and writes the lumps of the geometry of a map (VERTEXES, SECTORS,
SIDEDEFS, LINEDEFS, SEGS, SSECTORS, NODES, BLOCKMAP, REJECT) as the model
of environment/geometry/doom.

Each lump is read from, or written to, a PersistenceElement that holds only
that lump. The readers label every lump and every record, so that a
MonitoredPersistenceElement can describe the bytes. A lump whose length is
not a whole number of records ignores its last bytes, as the games do. A
read or a write that fails throws IOException.

The C++ element returns a status that `check` turns into an exception; the
TypeScript element throws, and `check` runs the operation and gives its
exception the same message as C++, with the message of the element where C++
writes the status. The template `importLump` takes the reader of the lump as a
function, as C++ takes a pointer to it.
*/
export class DoomMapPersistence {
    // Type names of the labels, as the classes are named in VITRAL
    private static readonly THINGS_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomMapThing[]";
    private static readonly THING_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomMapThing";
    private static readonly VERTICES_TYPE = "vsdk.toolkit.mathCore.linealAlgebra.Vector2Di[]";
    private static readonly VERTEX_TYPE = "vsdk.toolkit.mathCore.linealAlgebra.Vector2Di";
    private static readonly SECTORS_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomSector[]";
    private static readonly SECTOR_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomSector";
    private static readonly SIDE_DEFS_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomLineSide[]";
    private static readonly SIDE_DEF_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomLineSide";
    private static readonly LINE_DEFS_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomLine[]";
    private static readonly LINE_DEF_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomLine";
    private static readonly SEGS_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspLineSegment[]";
    private static readonly SEG_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspLineSegment";
    private static readonly SUB_SECTORS_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspLeaf[]";
    private static readonly SUB_SECTOR_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspLeaf";
    private static readonly NODES_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspNode[]";
    private static readonly NODE_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspNode";
    private static readonly POINT_TYPE = "vsdk.toolkit.mathCore.linealAlgebra.Vector2Di";
    private static readonly BOUNDS_TYPE = "vsdk.toolkit.mathCore.linealAlgebra.Bounds2Di";
    private static readonly BLOCK_MAP_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomLineBlockGrid";
    private static readonly BLOCK_MAP_HEADER_TYPE = "blockMapHeader";
    private static readonly BLOCK_MAP_OFFSETS_TYPE = "blockMapOffsets";
    private static readonly BLOCK_MAP_LISTS_TYPE = "blockMapLists";
    private static readonly BLOCK_MAP_LIST_TYPE = "blockMapList";
    private static readonly REJECT_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomSectorReachRejectionTable";

    // Sizes of the records, in bytes
    public static readonly VERTEX_SIZE = 4;
    public static readonly SECTOR_SIZE = 26;
    public static readonly SIDE_DEF_SIZE = 30;
    public static readonly LINE_DEF_SIZE = 14;
    public static readonly SEG_SIZE = 12;
    public static readonly SUB_SECTOR_SIZE = 4;
    public static readonly NODE_SIZE = 28;
    public static readonly THING_SIZE = 10;
    // Size of the names of textures and flats
    public static readonly NAME_SIZE = 8;
    // Position of each lump of a map in the directory of the WAD, after the
    // marker lump that has the name of the map
    public static readonly THINGS_LUMP = 1;
    public static readonly LINE_DEFS_LUMP = 2;
    public static readonly SIDE_DEFS_LUMP = 3;
    public static readonly VERTEXES_LUMP = 4;
    public static readonly SEGS_LUMP = 5;
    public static readonly SUB_SECTORS_LUMP = 6;
    public static readonly NODES_LUMP = 7;
    public static readonly SECTORS_LUMP = 8;
    public static readonly REJECT_LUMP = 9;
    public static readonly BLOCK_MAP_LUMP = 10;
    // The lump after those of a map of Hexen, which has its scripts
    public static readonly BEHAVIOR_LUMP = 11;

    private static check<T>(operation: () => T, what: string): T {
        try {
            return operation();
        } catch (e) {
            if (e instanceof IOException) {
                throw new IOException(
                    "DoomMapPersistence: can not " + what + " (" + String(e.getMessage() ?? "") + ")",
                    e,
                );
            }
            throw e;
        }
    }

    private static readShort(input: PersistenceElement): number {
        return DoomMapPersistence.check(() => input.readInt16LE(), "read a map lump");
    }

    private static readUnsignedShort(input: PersistenceElement): number {
        return DoomMapPersistence.check(() => input.readUInt16LE(), "read a map lump");
    }

    private static readName(input: PersistenceElement): string {
        return DoomMapPersistence.check(
            () => input.readFixedSizeAsciiString(DoomMapPersistence.NAME_SIZE),
            "read a map lump",
        );
    }

    private static writeShort(out: PersistenceElement, value: number): void {
        DoomMapPersistence.check(() => out.writeInt16LE(value), "write a map lump");
    }

    /**
    The name and null characters up to its size
    */
    private static writeName(out: PersistenceElement, name: string): void {
        const bytes = new Uint8Array(DoomMapPersistence.NAME_SIZE);
        const length = name.length < DoomMapPersistence.NAME_SIZE ? name.length : DoomMapPersistence.NAME_SIZE;
        for (let i = 0; i < length; i++) {
            bytes[i] = name.charCodeAt(i) & 0xff;
        }
        DoomMapPersistence.check(() => out.writeBytes(bytes, 0, DoomMapPersistence.NAME_SIZE), "write a map lump");
    }

    /**
    A box as the NODES lump writes it: top, bottom, left and right, labeled with a name
    */
    private static readBox(input: PersistenceElement, name: string): Bounds2Di {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
        const labelRef = input.startLabel(DoomMapPersistence.BOUNDS_TYPE, name);
        const top = DoomMapPersistence.readShort(input);
        const bottom = DoomMapPersistence.readShort(input);
        const left = DoomMapPersistence.readShort(input);
        const right = DoomMapPersistence.readShort(input);
        input.endLabel(labelRef);
        return new Bounds2Di(new Vector2Di(left, bottom), new Vector2Di(right, top));
    }

    /**
    A point or a vector of two shorts, labeled with a name
    */
    private static readPoint(input: PersistenceElement, name: string): Vector2Di {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
        const labelRef = input.startLabel(DoomMapPersistence.POINT_TYPE, name);
        const x = DoomMapPersistence.readShort(input);
        const y = DoomMapPersistence.readShort(input);
        input.endLabel(labelRef);
        return new Vector2Di(x, y);
    }

    private static writeBox(out: PersistenceElement, box: Bounds2Di): void {
        DoomMapPersistence.writeShort(out, box.getMaximum().y());
        DoomMapPersistence.writeShort(out, box.getMinimum().y());
        DoomMapPersistence.writeShort(out, box.getMinimum().x());
        DoomMapPersistence.writeShort(out, box.getMaximum().x());
    }

    /**
    A lump of a map, read from the element of the whole WAD file
    */
    private static importLump<T>(
        wad: PersistenceElement,
        lump: WadLump,
        importer: (input: PersistenceElement, length: number) => T,
    ): T {
        DoomMapPersistence.check(() => wad.seek(lump.getPosition()), "seek a map lump");
        return importer(wad, lump.getSize());
    }

    /**
    Whether 0 <= index < size; throws IOException otherwise
    */
    private static checkIndex(index: number, size: number, what: string, element: number): void {
        if (index < 0 || index >= size) {
            throw new IOException(
                "DoomMapPersistence: " +
                    what +
                    " " +
                    String(element) +
                    " refers to " +
                    String(index) +
                    " of " +
                    String(size),
            );
        }
    }

    /**
    The indices that the elements of the map hold are in the lists they refer
    to, and the children of each node are before it (so the tree has no cycles)
    */
    private static checkReferences(map: DoomMap): void {
        const vertices = map.getVertices().size();
        for (let i = 0; i < map.getLines().size(); i++) {
            const line = map.getLines().get(i);
            DoomMapPersistence.checkIndex(line.getStartVertex(), vertices, "line", i);
            DoomMapPersistence.checkIndex(line.getEndVertex(), vertices, "line", i);
            for (let side = 0; side < 2; side++) {
                if (line.hasSide(side)) {
                    DoomMapPersistence.checkIndex(line.getSide(side), map.getLineSides().size(), "line", i);
                }
            }
        }
        for (let i = 0; i < map.getLineSides().size(); i++) {
            DoomMapPersistence.checkIndex(map.getLineSides().get(i).getSector(), map.getSectors().size(), "side", i);
        }
        for (let i = 0; i < map.getLineSegments().size(); i++) {
            const seg = map.getLineSegments().get(i);
            DoomMapPersistence.checkIndex(seg.getStartVertex(), vertices, "seg", i);
            DoomMapPersistence.checkIndex(seg.getEndVertex(), vertices, "seg", i);
            DoomMapPersistence.checkIndex(seg.getLine(), map.getLines().size(), "seg", i);
            DoomMapPersistence.checkIndex(seg.getSide(), 2, "seg", i);
            // The side of the line that the seg runs along
            DoomMapPersistence.checkIndex(
                map.getLines().get(seg.getLine()).getSide(seg.getSide()),
                map.getLineSides().size(),
                "seg",
                i,
            );
        }
        for (let i = 0; i < map.getLeaves().size(); i++) {
            const subSector = map.getLeaves().get(i);
            DoomMapPersistence.checkIndex(
                subSector.getLineSegmentCount() - 1,
                map.getLineSegments().size(),
                "sub sector",
                i,
            );
            DoomMapPersistence.checkIndex(
                subSector.getFirstLineSegment() + subSector.getLineSegmentCount() - 1,
                map.getLineSegments().size(),
                "sub sector",
                i,
            );
        }
        for (let i = 0; i < map.getNodes().size(); i++) {
            for (let side = 0; side < 2; side++) {
                const child = map.getNodes().get(i).getChild(side);
                if (DoomBspNode.isLeaf(child)) {
                    DoomMapPersistence.checkIndex(DoomBspNode.indexOf(child), map.getLeaves().size(), "node", i);
                } else {
                    DoomMapPersistence.checkIndex(child, i, "node", i);
                }
            }
        }
    }

    /**
    Whether the lump is the marker of a map: the lumps of a map follow it
    */
    public static isMapMarker(directory: WadDirectory, index: number): boolean {
        return (
            index >= 0 &&
            index + DoomMapPersistence.BLOCK_MAP_LUMP < directory.getLumpCount() &&
            directory.getLump(index + DoomMapPersistence.THINGS_LUMP).getName() === "THINGS"
        );
    }

    /**
    The indices of the marker lumps of the maps, in the order of the file
    */
    public static findMaps(directory: WadDirectory): ArrayList<number> {
        const maps = new ArrayList<number>();
        for (let i = 0; i < directory.getLumpCount(); i++) {
            if (DoomMapPersistence.isMapMarker(directory, i)) {
                maps.add(i);
            }
        }
        return maps;
    }

    /**
    Throws IOException when the marker is not the one of a map of Doom, Heretic or Strife
    */
    private static checkMap(directory: WadDirectory, marker: number): void {
        if (!DoomMapPersistence.isMapMarker(directory, marker)) {
            throw new IOException("DoomMapPersistence: no map at lump " + String(marker));
        }
        if (
            marker + DoomMapPersistence.BEHAVIOR_LUMP < directory.getLumpCount() &&
            directory
                .getLump(marker + DoomMapPersistence.BEHAVIOR_LUMP)
                .getName()
                .toUpperCase() === "BEHAVIOR"
        ) {
            throw new IOException(
                "DoomMapPersistence: " +
                    directory.getLump(marker).getName() +
                    " is a map of Hexen, whose lines are not read yet",
            );
        }
    }

    /**
    Reads the map whose marker is the lump `marker` of the directory, from
    the element that holds the whole WAD file (WadArchivePersistence). The
    lumps are in the format of Doom, Heretic and Strife: a map of Hexen (it
    has a BEHAVIOR lump), whose LINEDEFS have another format, throws
    IOException, as a map whose elements refer to elements it has not.
    */
    public static importMap(
        wad: PersistenceElement,
        directory: WadDirectory,
        marker: number,
        sky: DoomSkyBackground,
    ): DoomMap {
        DoomMapPersistence.checkMap(directory, marker);
        const lines = DoomMapPersistence.importLump(
            wad,
            directory.getLump(marker + DoomMapPersistence.LINE_DEFS_LUMP),
            DoomMapPersistence.importLineDefs,
        );
        const sides = DoomMapPersistence.importLump(
            wad,
            directory.getLump(marker + DoomMapPersistence.SIDE_DEFS_LUMP),
            DoomMapPersistence.importSideDefs,
        );
        const vertices = DoomMapPersistence.importLump(
            wad,
            directory.getLump(marker + DoomMapPersistence.VERTEXES_LUMP),
            DoomMapPersistence.importVertices,
        );
        const segs = DoomMapPersistence.importLump(
            wad,
            directory.getLump(marker + DoomMapPersistence.SEGS_LUMP),
            DoomMapPersistence.importSegs,
        );
        const subSectors = DoomMapPersistence.importLump(
            wad,
            directory.getLump(marker + DoomMapPersistence.SUB_SECTORS_LUMP),
            DoomMapPersistence.importSubSectors,
        );
        const nodes = DoomMapPersistence.importLump(
            wad,
            directory.getLump(marker + DoomMapPersistence.NODES_LUMP),
            DoomMapPersistence.importNodes,
        );
        const sectors = DoomMapPersistence.importLump(
            wad,
            directory.getLump(marker + DoomMapPersistence.SECTORS_LUMP),
            DoomMapPersistence.importSectors,
        );
        const rejectLump = directory.getLump(marker + DoomMapPersistence.REJECT_LUMP);
        DoomMapPersistence.check(() => wad.seek(rejectLump.getPosition()), "seek a map lump");
        const reject = DoomMapPersistence.importReject(wad, rejectLump.getSize(), sectors.size());
        const blockMap = DoomMapPersistence.importLump(
            wad,
            directory.getLump(marker + DoomMapPersistence.BLOCK_MAP_LUMP),
            DoomMapPersistence.importBlockMap,
        );
        const map = new DoomMap(
            directory.getLump(marker).getName(),
            sky,
            vertices,
            sectors,
            sides,
            lines,
            segs,
            subSectors,
            nodes,
            blockMap,
            reject,
        );
        DoomMapPersistence.checkReferences(map);
        return map;
    }

    /**
    The things of the map of the marker; throws IOException as importMap
    */
    public static importMapThings(
        wad: PersistenceElement,
        directory: WadDirectory,
        marker: number,
    ): ArrayList<DoomMapThing> {
        DoomMapPersistence.checkMap(directory, marker);
        return DoomMapPersistence.importLump(
            wad,
            directory.getLump(marker + DoomMapPersistence.THINGS_LUMP),
            DoomMapPersistence.importThings,
        );
    }

    public static importThings(input: PersistenceElement, length: number): ArrayList<DoomMapThing> {
        const count = Math.trunc(length / DoomMapPersistence.THING_SIZE);
        const things = new ArrayList<DoomMapThing>(count);
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
        const lumpLabelRef = input.startLabel(DoomMapPersistence.THINGS_TYPE, "things");
        for (let i = 0; i < count; i++) {
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
            const labelRef = input.startLabel(DoomMapPersistence.THING_TYPE, "thing");
            const x = DoomMapPersistence.readShort(input);
            const y = DoomMapPersistence.readShort(input);
            const angle = DoomMapPersistence.readShort(input);
            const type = DoomMapPersistence.readShort(input);
            const flags = DoomMapPersistence.readShort(input);
            things.add(new DoomMapThing(new Vector2Di(x, y), angle, type, flags));
            input.endLabel(labelRef);
        }
        input.endLabel(lumpLabelRef);
        return things;
    }

    public static importVertices(input: PersistenceElement, length: number): ArrayList<Vector2Di> {
        const count = Math.trunc(length / DoomMapPersistence.VERTEX_SIZE);
        const vertices = new ArrayList<Vector2Di>(count);
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
        const lumpLabelRef = input.startLabel(DoomMapPersistence.VERTICES_TYPE, "vertices");
        for (let i = 0; i < count; i++) {
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
            const labelRef = input.startLabel(DoomMapPersistence.VERTEX_TYPE, "vertex");
            const x = DoomMapPersistence.readShort(input);
            const y = DoomMapPersistence.readShort(input);
            vertices.add(new Vector2Di(x, y));
            input.endLabel(labelRef);
        }
        input.endLabel(lumpLabelRef);
        return vertices;
    }

    public static importSectors(input: PersistenceElement, length: number): ArrayList<DoomSector> {
        const count = Math.trunc(length / DoomMapPersistence.SECTOR_SIZE);
        const sectors = new ArrayList<DoomSector>(count);
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
        const lumpLabelRef = input.startLabel(DoomMapPersistence.SECTORS_TYPE, "sectors");
        for (let i = 0; i < count; i++) {
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
            const labelRef = input.startLabel(DoomMapPersistence.SECTOR_TYPE, "sector");
            const floorHeight = DoomMapPersistence.readShort(input);
            const ceilingHeight = DoomMapPersistence.readShort(input);
            const floorFlat = DoomMapPersistence.readName(input);
            const ceilingFlat = DoomMapPersistence.readName(input);
            const lightLevel = DoomMapPersistence.readShort(input);
            const special = DoomMapPersistence.readShort(input);
            const tag = DoomMapPersistence.readShort(input);
            sectors.add(new DoomSector(floorHeight, ceilingHeight, floorFlat, ceilingFlat, lightLevel, special, tag));
            input.endLabel(labelRef);
        }
        input.endLabel(lumpLabelRef);
        return sectors;
    }

    public static importSideDefs(input: PersistenceElement, length: number): ArrayList<DoomLineSide> {
        const count = Math.trunc(length / DoomMapPersistence.SIDE_DEF_SIZE);
        const sides = new ArrayList<DoomLineSide>(count);
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
        const lumpLabelRef = input.startLabel(DoomMapPersistence.SIDE_DEFS_TYPE, "sideDefs");
        for (let i = 0; i < count; i++) {
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
            const labelRef = input.startLabel(DoomMapPersistence.SIDE_DEF_TYPE, "sideDef");
            const x = DoomMapPersistence.readShort(input);
            const y = DoomMapPersistence.readShort(input);
            const upper = DoomMapPersistence.readName(input);
            const lower = DoomMapPersistence.readName(input);
            const middle = DoomMapPersistence.readName(input);
            const sector = DoomMapPersistence.readShort(input);
            sides.add(new DoomLineSide(new Vector2Di(x, y), upper, lower, middle, sector));
            input.endLabel(labelRef);
        }
        input.endLabel(lumpLabelRef);
        return sides;
    }

    public static importLineDefs(input: PersistenceElement, length: number): ArrayList<DoomLine> {
        const count = Math.trunc(length / DoomMapPersistence.LINE_DEF_SIZE);
        const lines = new ArrayList<DoomLine>(count);
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
        const lumpLabelRef = input.startLabel(DoomMapPersistence.LINE_DEFS_TYPE, "lineDefs");
        for (let i = 0; i < count; i++) {
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
            const labelRef = input.startLabel(DoomMapPersistence.LINE_DEF_TYPE, "lineDef");
            const startVertex = DoomMapPersistence.readShort(input);
            const endVertex = DoomMapPersistence.readShort(input);
            const flags = DoomMapPersistence.readShort(input);
            const special = DoomMapPersistence.readShort(input);
            const tag = DoomMapPersistence.readShort(input);
            const frontSide = DoomMapPersistence.readShort(input);
            const backSide = DoomMapPersistence.readShort(input);
            lines.add(new DoomLine(startVertex, endVertex, flags, special, tag, frontSide, backSide));
            input.endLabel(labelRef);
        }
        input.endLabel(lumpLabelRef);
        return lines;
    }

    public static importSegs(input: PersistenceElement, length: number): ArrayList<DoomBspLineSegment> {
        const count = Math.trunc(length / DoomMapPersistence.SEG_SIZE);
        const segs = new ArrayList<DoomBspLineSegment>(count);
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
        const lumpLabelRef = input.startLabel(DoomMapPersistence.SEGS_TYPE, "segs");
        for (let i = 0; i < count; i++) {
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
            const labelRef = input.startLabel(DoomMapPersistence.SEG_TYPE, "seg");
            const startVertex = DoomMapPersistence.readShort(input);
            const endVertex = DoomMapPersistence.readShort(input);
            const angle = DoomMapPersistence.readShort(input);
            const lineDef = DoomMapPersistence.readShort(input);
            const side = DoomMapPersistence.readShort(input);
            const offset = DoomMapPersistence.readShort(input);
            segs.add(new DoomBspLineSegment(startVertex, endVertex, angle, lineDef, side, offset));
            input.endLabel(labelRef);
        }
        input.endLabel(lumpLabelRef);
        return segs;
    }

    public static importSubSectors(input: PersistenceElement, length: number): ArrayList<DoomBspLeaf> {
        const count = Math.trunc(length / DoomMapPersistence.SUB_SECTOR_SIZE);
        const subSectors = new ArrayList<DoomBspLeaf>(count);
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
        const lumpLabelRef = input.startLabel(DoomMapPersistence.SUB_SECTORS_TYPE, "subSectors");
        for (let i = 0; i < count; i++) {
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
            const labelRef = input.startLabel(DoomMapPersistence.SUB_SECTOR_TYPE, "subSector");
            const segCount = DoomMapPersistence.readShort(input);
            const firstSeg = DoomMapPersistence.readShort(input);
            subSectors.add(new DoomBspLeaf(segCount, firstSeg));
            input.endLabel(labelRef);
        }
        input.endLabel(lumpLabelRef);
        return subSectors;
    }

    public static importNodes(input: PersistenceElement, length: number): ArrayList<DoomBspNode> {
        const count = Math.trunc(length / DoomMapPersistence.NODE_SIZE);
        const nodes = new ArrayList<DoomBspNode>(count);
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
        const lumpLabelRef = input.startLabel(DoomMapPersistence.NODES_TYPE, "nodes");
        for (let i = 0; i < count; i++) {
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
            const labelRef = input.startLabel(DoomMapPersistence.NODE_TYPE, "node");
            const partitionOrigin = DoomMapPersistence.readPoint(input, "partitionOrigin");
            const partitionDirection = DoomMapPersistence.readPoint(input, "partitionDirection");
            const rightBounds = DoomMapPersistence.readBox(input, "rightBounds");
            const leftBounds = DoomMapPersistence.readBox(input, "leftBounds");
            const rightChild = DoomMapPersistence.readUnsignedShort(input);
            const leftChild = DoomMapPersistence.readUnsignedShort(input);
            nodes.add(
                new DoomBspNode(partitionOrigin, partitionDirection, rightBounds, leftBounds, rightChild, leftChild),
            );
            input.endLabel(labelRef);
        }
        input.endLabel(lumpLabelRef);
        return nodes;
    }

    /**
    The BLOCKMAP lump in its three parts (DoomLineBlockGrid): the header, with
    the origin of the grid and its size in blocks; the offsets, one per block;
    and the lists of lines, each one up to its LIST_END. A lump shorter than a
    header is only words
    */
    public static importBlockMap(input: PersistenceElement, length: number): DoomLineBlockGrid {
        const self = DoomMapPersistence;
        const count = Math.trunc(length / 2);
        const words = new ArrayList<number>(count);
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
        const labelRef = input.startLabel(self.BLOCK_MAP_TYPE, "blockMap");
        if (count < DoomLineBlockGrid.HEADER_WORDS) {
            for (let i = 0; i < count; i++) {
                const word = self.readShort(input);
                words.add(word);
            }
            input.endLabel(labelRef);
            return new DoomLineBlockGrid(words);
        }

        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
        const headerLabelRef = input.startLabel(self.BLOCK_MAP_HEADER_TYPE, "header");
        const origin = self.readPoint(input, "origin");
        const columns = self.readShort(input);
        const rows = self.readShort(input);
        input.endLabel(headerLabelRef);
        words.add(origin.x());
        words.add(origin.y());
        words.add(columns);
        words.add(rows);

        const blockCount = Math.min(Math.max(0, columns) * Math.max(0, rows), count - DoomLineBlockGrid.HEADER_WORDS);
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
        const offsetsLabelRef = input.startLabel(self.BLOCK_MAP_OFFSETS_TYPE, "offsets");
        for (let i = 0; i < blockCount; i++) {
            const offset = self.readShort(input);
            words.add(offset);
        }
        input.endLabel(offsetsLabelRef);

        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
        const listsLabelRef = input.startLabel(self.BLOCK_MAP_LISTS_TYPE, "lists");
        while (words.size() < count) {
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
            const listLabelRef = input.startLabel(self.BLOCK_MAP_LIST_TYPE, "list");
            let ended = false;
            while (!ended && words.size() < count) {
                const line = self.readShort(input);
                words.add(line);
                ended = line === DoomLineBlockGrid.LIST_END;
            }
            input.endLabel(listLabelRef);
        }
        input.endLabel(listsLabelRef);
        input.endLabel(labelRef);
        return new DoomLineBlockGrid(words);
    }

    public static importReject(
        input: PersistenceElement,
        length: number,
        sectorCount: number,
    ): DoomSectorReachRejectionTable {
        // The bits are one matrix, not records: one read of the whole lump
        const bits = new Uint8Array(Math.max(0, length));
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it
        const labelRef = input.startLabel(DoomMapPersistence.REJECT_TYPE, "reject");
        try {
            DoomMapPersistence.check(() => input.readBytes(bits, 0, bits.length), "read a map lump");
        } finally {
            input.endLabel(labelRef);
        }
        const bytes = new ArrayList<number>(bits.length);
        for (let i = 0; i < bits.length; i++) {
            bytes.add(bits[i]!);
        }
        return new DoomSectorReachRejectionTable(sectorCount, bytes);
    }

    public static exportThings(out: PersistenceElement, things: ArrayList<DoomMapThing>): void {
        for (let i = 0; i < things.size(); i++) {
            const thing = things.get(i);
            DoomMapPersistence.writeShort(out, thing.getPosition().x());
            DoomMapPersistence.writeShort(out, thing.getPosition().y());
            DoomMapPersistence.writeShort(out, thing.getAngle());
            DoomMapPersistence.writeShort(out, thing.getType());
            DoomMapPersistence.writeShort(out, thing.getFlags());
        }
    }

    public static exportVertices(out: PersistenceElement, vertices: ArrayList<Vector2Di>): void {
        for (let i = 0; i < vertices.size(); i++) {
            DoomMapPersistence.writeShort(out, vertices.get(i).x());
            DoomMapPersistence.writeShort(out, vertices.get(i).y());
        }
    }

    public static exportSectors(out: PersistenceElement, sectors: ArrayList<DoomSector>): void {
        for (let i = 0; i < sectors.size(); i++) {
            const sector = sectors.get(i);
            DoomMapPersistence.writeShort(out, sector.getFloorHeight());
            DoomMapPersistence.writeShort(out, sector.getCeilingHeight());
            DoomMapPersistence.writeName(out, sector.getFloorFlat());
            DoomMapPersistence.writeName(out, sector.getCeilingFlat());
            DoomMapPersistence.writeShort(out, sector.getLightLevel());
            DoomMapPersistence.writeShort(out, sector.getSpecial());
            DoomMapPersistence.writeShort(out, sector.getTag());
        }
    }

    public static exportSideDefs(out: PersistenceElement, sides: ArrayList<DoomLineSide>): void {
        for (let i = 0; i < sides.size(); i++) {
            const side = sides.get(i);
            DoomMapPersistence.writeShort(out, side.getTextureOffset().x());
            DoomMapPersistence.writeShort(out, side.getTextureOffset().y());
            DoomMapPersistence.writeName(out, side.getUpperTexture());
            DoomMapPersistence.writeName(out, side.getLowerTexture());
            DoomMapPersistence.writeName(out, side.getMiddleTexture());
            DoomMapPersistence.writeShort(out, side.getSector());
        }
    }

    public static exportLineDefs(out: PersistenceElement, lines: ArrayList<DoomLine>): void {
        for (let i = 0; i < lines.size(); i++) {
            const line = lines.get(i);
            DoomMapPersistence.writeShort(out, line.getStartVertex());
            DoomMapPersistence.writeShort(out, line.getEndVertex());
            DoomMapPersistence.writeShort(out, line.getFlags());
            DoomMapPersistence.writeShort(out, line.getSpecial());
            DoomMapPersistence.writeShort(out, line.getTag());
            DoomMapPersistence.writeShort(out, line.getFrontSide());
            DoomMapPersistence.writeShort(out, line.getBackSide());
        }
    }

    public static exportSegs(out: PersistenceElement, segs: ArrayList<DoomBspLineSegment>): void {
        for (let i = 0; i < segs.size(); i++) {
            const seg = segs.get(i);
            DoomMapPersistence.writeShort(out, seg.getStartVertex());
            DoomMapPersistence.writeShort(out, seg.getEndVertex());
            DoomMapPersistence.writeShort(out, seg.getAngle());
            DoomMapPersistence.writeShort(out, seg.getLine());
            DoomMapPersistence.writeShort(out, seg.getSide());
            DoomMapPersistence.writeShort(out, seg.getOffset());
        }
    }

    public static exportSubSectors(out: PersistenceElement, subSectors: ArrayList<DoomBspLeaf>): void {
        for (let i = 0; i < subSectors.size(); i++) {
            DoomMapPersistence.writeShort(out, subSectors.get(i).getLineSegmentCount());
            DoomMapPersistence.writeShort(out, subSectors.get(i).getFirstLineSegment());
        }
    }

    public static exportNodes(out: PersistenceElement, nodes: ArrayList<DoomBspNode>): void {
        for (let i = 0; i < nodes.size(); i++) {
            const node = nodes.get(i);
            DoomMapPersistence.writeShort(out, node.getPartitionOrigin().x());
            DoomMapPersistence.writeShort(out, node.getPartitionOrigin().y());
            DoomMapPersistence.writeShort(out, node.getPartitionDirection().x());
            DoomMapPersistence.writeShort(out, node.getPartitionDirection().y());
            DoomMapPersistence.writeBox(out, node.getRightBounds());
            DoomMapPersistence.writeBox(out, node.getLeftBounds());
            DoomMapPersistence.writeShort(out, node.getRightChild());
            DoomMapPersistence.writeShort(out, node.getLeftChild());
        }
    }

    public static exportBlockMap(out: PersistenceElement, blockMap: DoomLineBlockGrid): void {
        for (let i = 0; i < blockMap.getWords().size(); i++) {
            DoomMapPersistence.writeShort(out, blockMap.getWords().get(i));
        }
    }

    public static exportReject(out: PersistenceElement, reject: DoomSectorReachRejectionTable): void {
        for (let i = 0; i < reject.getBytes().size(); i++) {
            const value = reject.getBytes().get(i);
            DoomMapPersistence.check(() => out.writeInt8(value), "write a map lump");
        }
    }
}
