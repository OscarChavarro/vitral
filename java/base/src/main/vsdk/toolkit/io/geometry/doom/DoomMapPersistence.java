package vsdk.toolkit.io.geometry.doom;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Bounds2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.environment.geometry.doom.DoomBspLeaf;
import vsdk.toolkit.environment.geometry.doom.DoomBspLineSegment;
import vsdk.toolkit.environment.geometry.doom.DoomBspNode;
import vsdk.toolkit.environment.geometry.doom.DoomLine;
import vsdk.toolkit.environment.geometry.doom.DoomLineBlockGrid;
import vsdk.toolkit.environment.geometry.doom.DoomLineSide;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomMapThing;
import vsdk.toolkit.environment.geometry.doom.DoomSector;
import vsdk.toolkit.environment.geometry.doom.DoomSectorReachRejectionTable;
import vsdk.toolkit.environment.geometry.doom.DoomSkyBackground;
import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.PersistenceLabel;
import vsdk.toolkit.io.geometry.doom.wad.WadDirectory;
import vsdk.toolkit.io.geometry.doom.wad.WadLump;

/**
Reads and writes the lumps of the geometry of a map (VERTEXES, SECTORS,
SIDEDEFS, LINEDEFS, SEGS, SSECTORS, NODES, BLOCKMAP, REJECT) as the model
of environment/geometry/doom.

Each lump is read from, or written to, a PersistenceElement that holds only
that lump. The readers label every lump and every record, so that a
MonitoredPersistenceElement can describe the bytes. A lump whose length is
not a whole number of records ignores its last bytes, as the games do. A
read or a write that fails throws IOException.
*/
public final class DoomMapPersistence
{
    // Sizes of the records, in bytes
    public static final int VERTEX_SIZE = 4;
    public static final int SECTOR_SIZE = 26;
    public static final int SIDE_DEF_SIZE = 30;
    public static final int LINE_DEF_SIZE = 14;
    public static final int SEG_SIZE = 12;
    public static final int SUB_SECTOR_SIZE = 4;
    public static final int NODE_SIZE = 28;
    public static final int THING_SIZE = 10;
    // Size of the names of textures and flats
    public static final int NAME_SIZE = 8;
    // Position of each lump of a map in the directory of the WAD, after the
    // marker lump that has the name of the map
    public static final int THINGS_LUMP = 1;
    public static final int LINE_DEFS_LUMP = 2;
    public static final int SIDE_DEFS_LUMP = 3;
    public static final int VERTEXES_LUMP = 4;
    public static final int SEGS_LUMP = 5;
    public static final int SUB_SECTORS_LUMP = 6;
    public static final int NODES_LUMP = 7;
    public static final int SECTORS_LUMP = 8;
    public static final int REJECT_LUMP = 9;
    public static final int BLOCK_MAP_LUMP = 10;
    // The lump after those of a map of Hexen, which has its scripts
    public static final int BEHAVIOR_LUMP = 11;

    // Type names of the labels, as the classes are named in VITRAL
    private static final String THINGS_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomMapThing[]";
    private static final String THING_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomMapThing";
    private static final String VERTICES_TYPE = "vsdk.toolkit.mathCore.linealAlgebra.Vector2Di[]";
    private static final String VERTEX_TYPE = "vsdk.toolkit.mathCore.linealAlgebra.Vector2Di";
    private static final String SECTORS_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomSector[]";
    private static final String SECTOR_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomSector";
    private static final String SIDE_DEFS_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomLineSide[]";
    private static final String SIDE_DEF_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomLineSide";
    private static final String LINE_DEFS_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomLine[]";
    private static final String LINE_DEF_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomLine";
    private static final String SEGS_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspLineSegment[]";
    private static final String SEG_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspLineSegment";
    private static final String SUB_SECTORS_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspLeaf[]";
    private static final String SUB_SECTOR_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspLeaf";
    private static final String NODES_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspNode[]";
    private static final String NODE_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspNode";
    private static final String POINT_TYPE = "vsdk.toolkit.mathCore.linealAlgebra.Vector2Di";
    private static final String BOUNDS_TYPE = "vsdk.toolkit.mathCore.linealAlgebra.Bounds2Di";
    private static final String BLOCK_MAP_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomLineBlockGrid";
    private static final String BLOCK_MAP_HEADER_TYPE = "blockMapHeader";
    private static final String BLOCK_MAP_OFFSETS_TYPE = "blockMapOffsets";
    private static final String BLOCK_MAP_LISTS_TYPE = "blockMapLists";
    private static final String BLOCK_MAP_LIST_TYPE = "blockMapList";
    private static final String REJECT_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomSectorReachRejectionTable";

    /**
    An operation of the element that fails with an IOException
    */
    private interface Operation
    {
        void run() throws IOException;
    }

    /**
    A read of the element that fails with an IOException
    */
    private interface Reading<T>
    {
        T read() throws IOException;
    }

    /**
    The reader of a lump of a map, from the element and the length of the lump
    */
    private interface LumpImport<T>
    {
        T importFrom(PersistenceElement in, int length) throws IOException;
    }

    private DoomMapPersistence()
    {
    }

    /**
    Runs an operation of the element; its failure throws an IOException that
    says what could not be done (the status of the C++ port is the message of
    the exception of the element)
    */
    private static void check(Operation operation, String what) throws IOException
    {
        try {
            operation.run();
        }
        catch ( IOException e ) {
            throw new IOException("DoomMapPersistence: can not " + what + " (" + e.getMessage() + ")", e);
        }
    }

    private static <T> T check(Reading<T> reading, String what) throws IOException
    {
        try {
            return reading.read();
        }
        catch ( IOException e ) {
            throw new IOException("DoomMapPersistence: can not " + what + " (" + e.getMessage() + ")", e);
        }
    }

    private static int readShort(PersistenceElement in) throws IOException
    {
        return check(() -> in.readInt16LE(), "read a map lump");
    }

    private static int readUnsignedShort(PersistenceElement in) throws IOException
    {
        return check(() -> in.readUInt16LE(), "read a map lump");
    }

    private static String readName(PersistenceElement in) throws IOException
    {
        return check(() -> in.readFixedSizeAsciiString(DoomMapPersistence.NAME_SIZE), "read a map lump");
    }

    private static void writeShort(PersistenceElement out, int value) throws IOException
    {
        check(() -> out.writeInt16LE(value), "write a map lump");
    }

    /**
    The name and null characters up to its size
    */
    private static void writeName(PersistenceElement out, String name) throws IOException
    {
        byte[] bytes = new byte[DoomMapPersistence.NAME_SIZE];
        final byte[] characters = name.getBytes(StandardCharsets.ISO_8859_1);
        final int length = characters.length < DoomMapPersistence.NAME_SIZE ? characters.length :
            DoomMapPersistence.NAME_SIZE;
        System.arraycopy(characters, 0, bytes, 0, length);
        check(() -> out.writeBytes(bytes, 0, DoomMapPersistence.NAME_SIZE), "write a map lump");
    }

    /**
    A box as the NODES lump writes it: top, bottom, left and right, labeled with a name
    */
    private static Bounds2Di readBox(PersistenceElement in, String name) throws IOException
    {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel labelRef = in.startLabel(BOUNDS_TYPE, name);
        final int top = readShort(in);
        final int bottom = readShort(in);
        final int left = readShort(in);
        final int right = readShort(in);
        in.endLabel(labelRef);
        return new Bounds2Di(new Vector2Di(left, bottom), new Vector2Di(right, top));
    }

    /**
    A point or a vector of two shorts, labeled with a name
    */
    private static Vector2Di readPoint(PersistenceElement in, String name) throws IOException
    {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel labelRef = in.startLabel(POINT_TYPE, name);
        final int x = readShort(in);
        final int y = readShort(in);
        in.endLabel(labelRef);
        return new Vector2Di(x, y);
    }

    private static void writeBox(PersistenceElement out, Bounds2Di box) throws IOException
    {
        writeShort(out, box.getMaximum().y());
        writeShort(out, box.getMinimum().y());
        writeShort(out, box.getMinimum().x());
        writeShort(out, box.getMaximum().x());
    }

    /**
    A lump of a map, read from the element of the whole WAD file
    */
    private static <T> T importLump(PersistenceElement wad, WadLump lump, LumpImport<T> lumpImport)
        throws IOException
    {
        check(() -> wad.seek(lump.getPosition()), "seek a map lump");
        return lumpImport.importFrom(wad, lump.getSize());
    }

    /**
    Whether 0 <= index < size; throws IOException otherwise
    */
    private static void checkIndex(long index, long size, String what, long element) throws IOException
    {
        if ( index < 0 || index >= size ) {
            throw new IOException("DoomMapPersistence: " + what + " " + element + " refers to " + index + " of " +
                size);
        }
    }

    /**
    The indices that the elements of the map hold are in the lists they refer
    to, and the children of each node are before it (so the tree has no cycles)
    */
    private static void checkReferences(DoomMap map) throws IOException
    {
        final long vertices = map.getVertices().size();
        for ( int i = 0; i < map.getLines().size(); i++ ) {
            final DoomLine line = map.getLines().get(i);
            checkIndex(line.getStartVertex(), vertices, "line", i);
            checkIndex(line.getEndVertex(), vertices, "line", i);
            for ( int side = 0; side < 2; side++ ) {
                if ( line.hasSide(side) ) {
                    checkIndex(line.getSide(side), map.getLineSides().size(), "line", i);
                }
            }
        }
        for ( int i = 0; i < map.getLineSides().size(); i++ ) {
            checkIndex(map.getLineSides().get(i).getSector(), map.getSectors().size(), "side", i);
        }
        for ( int i = 0; i < map.getLineSegments().size(); i++ ) {
            final DoomBspLineSegment seg = map.getLineSegments().get(i);
            checkIndex(seg.getStartVertex(), vertices, "seg", i);
            checkIndex(seg.getEndVertex(), vertices, "seg", i);
            checkIndex(seg.getLine(), map.getLines().size(), "seg", i);
            checkIndex(seg.getSide(), 2, "seg", i);
            // The side of the line that the seg runs along
            checkIndex(map.getLines().get(seg.getLine()).getSide(seg.getSide()), map.getLineSides().size(), "seg",
                i);
        }
        for ( int i = 0; i < map.getLeaves().size(); i++ ) {
            final DoomBspLeaf subSector = map.getLeaves().get(i);
            checkIndex(subSector.getLineSegmentCount() - 1, map.getLineSegments().size(), "sub sector", i);
            checkIndex(subSector.getFirstLineSegment() + subSector.getLineSegmentCount() - 1,
                map.getLineSegments().size(), "sub sector", i);
        }
        for ( int i = 0; i < map.getNodes().size(); i++ ) {
            for ( int side = 0; side < 2; side++ ) {
                final int child = map.getNodes().get(i).getChild(side);
                if ( DoomBspNode.isLeaf(child) ) {
                    checkIndex(DoomBspNode.indexOf(child), map.getLeaves().size(), "node", i);
                }
                else {
                    checkIndex(child, i, "node", i);
                }
            }
        }
    }

    /**
    Whether the lump is the marker of a map: the lumps of a map follow it
    */
    public static boolean isMapMarker(WadDirectory directory, int index)
    {
        return index >= 0 && index + BLOCK_MAP_LUMP < directory.getLumpCount() &&
            directory.getLump(index + THINGS_LUMP).getName().equals("THINGS");
    }

    /**
    The indices of the marker lumps of the maps, in the order of the file
    */
    public static ArrayList<Integer> findMaps(WadDirectory directory)
    {
        ArrayList<Integer> maps = new ArrayList<Integer>();
        for ( int i = 0; i < directory.getLumpCount(); i++ ) {
            if ( isMapMarker(directory, i) ) {
                maps.add(i);
            }
        }
        return maps;
    }

    /**
    Throws IOException when the marker is not the one of a map of Doom, Heretic or Strife
    */
    private static void checkMap(WadDirectory directory, int marker) throws IOException
    {
        if ( !DoomMapPersistence.isMapMarker(directory, marker) ) {
            throw new IOException("DoomMapPersistence: no map at lump " + marker);
        }
        if ( marker + DoomMapPersistence.BEHAVIOR_LUMP < directory.getLumpCount() &&
             directory.getLump(marker + DoomMapPersistence.BEHAVIOR_LUMP).getName().equalsIgnoreCase("BEHAVIOR") ) {
            throw new IOException("DoomMapPersistence: " + directory.getLump(marker).getName() +
                " is a map of Hexen, whose lines are not read yet");
        }
    }

    /**
    Reads the map whose marker is the lump `marker` of the directory, from
    the element that holds the whole WAD file (WadArchivePersistence). The
    lumps are in the format of Doom, Heretic and Strife: a map of Hexen (it
    has a BEHAVIOR lump), whose LINEDEFS have another format, throws
    IOException, as a map whose elements refer to elements it has not.
    */
    public static DoomMap importMap(PersistenceElement wad, WadDirectory directory, int marker,
                                    DoomSkyBackground sky) throws IOException
    {
        checkMap(directory, marker);
        final ArrayList<DoomLine> lines =
            importLump(wad, directory.getLump(marker + LINE_DEFS_LUMP), DoomMapPersistence::importLineDefs);
        final ArrayList<DoomLineSide> sides =
            importLump(wad, directory.getLump(marker + SIDE_DEFS_LUMP), DoomMapPersistence::importSideDefs);
        final ArrayList<Vector2Di> vertices =
            importLump(wad, directory.getLump(marker + VERTEXES_LUMP), DoomMapPersistence::importVertices);
        final ArrayList<DoomBspLineSegment> segs =
            importLump(wad, directory.getLump(marker + SEGS_LUMP), DoomMapPersistence::importSegs);
        final ArrayList<DoomBspLeaf> subSectors =
            importLump(wad, directory.getLump(marker + SUB_SECTORS_LUMP), DoomMapPersistence::importSubSectors);
        final ArrayList<DoomBspNode> nodes =
            importLump(wad, directory.getLump(marker + NODES_LUMP), DoomMapPersistence::importNodes);
        final ArrayList<DoomSector> sectors =
            importLump(wad, directory.getLump(marker + SECTORS_LUMP), DoomMapPersistence::importSectors);

        final WadLump rejectLump = directory.getLump(marker + REJECT_LUMP);
        check(() -> wad.seek(rejectLump.getPosition()), "seek a map lump");
        final DoomSectorReachRejectionTable reject = importReject(wad, rejectLump.getSize(), sectors.size());

        final DoomLineBlockGrid blockMap =
            importLump(wad, directory.getLump(marker + BLOCK_MAP_LUMP), DoomMapPersistence::importBlockMap);

        final DoomMap map = new DoomMap(directory.getLump(marker).getName(), sky, vertices, sectors, sides, lines,
            segs, subSectors, nodes, blockMap, reject);
        checkReferences(map);
        return map;
    }

    /**
    The things of the map of the marker; throws IOException as importMap
    */
    public static ArrayList<DoomMapThing> importMapThings(PersistenceElement wad, WadDirectory directory,
                                                          int marker) throws IOException
    {
        checkMap(directory, marker);
        return importLump(wad, directory.getLump(marker + THINGS_LUMP), DoomMapPersistence::importThings);
    }

    public static ArrayList<DoomMapThing> importThings(PersistenceElement in, int length) throws IOException
    {
        final int count = length / THING_SIZE;
        ArrayList<DoomMapThing> things = new ArrayList<DoomMapThing>();
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel lumpLabelRef = in.startLabel(THINGS_TYPE, "things");
        for ( int i = 0; i < count; i++ ) {
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel labelRef = in.startLabel(THING_TYPE, "thing");
            final int x = readShort(in);
            final int y = readShort(in);
            final int angle = readShort(in);
            final int type = readShort(in);
            final int flags = readShort(in);
            things.add(new DoomMapThing(new Vector2Di(x, y), angle, type, flags));
            in.endLabel(labelRef);
        }
        in.endLabel(lumpLabelRef);
        return things;
    }

    public static ArrayList<Vector2Di> importVertices(PersistenceElement in, int length) throws IOException
    {
        final int count = length / VERTEX_SIZE;
        ArrayList<Vector2Di> vertices = new ArrayList<Vector2Di>();
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel lumpLabelRef = in.startLabel(VERTICES_TYPE, "vertices");
        for ( int i = 0; i < count; i++ ) {
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel labelRef = in.startLabel(VERTEX_TYPE, "vertex");
            final int x = readShort(in);
            final int y = readShort(in);
            vertices.add(new Vector2Di(x, y));
            in.endLabel(labelRef);
        }
        in.endLabel(lumpLabelRef);
        return vertices;
    }

    public static ArrayList<DoomSector> importSectors(PersistenceElement in, int length) throws IOException
    {
        final int count = length / SECTOR_SIZE;
        ArrayList<DoomSector> sectors = new ArrayList<DoomSector>();
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel lumpLabelRef = in.startLabel(SECTORS_TYPE, "sectors");
        for ( int i = 0; i < count; i++ ) {
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel labelRef = in.startLabel(SECTOR_TYPE, "sector");
            final int floorHeight = readShort(in);
            final int ceilingHeight = readShort(in);
            final String floorFlat = readName(in);
            final String ceilingFlat = readName(in);
            final int lightLevel = readShort(in);
            final int special = readShort(in);
            final int tag = readShort(in);
            sectors.add(new DoomSector(floorHeight, ceilingHeight, floorFlat, ceilingFlat, lightLevel, special,
                tag));
            in.endLabel(labelRef);
        }
        in.endLabel(lumpLabelRef);
        return sectors;
    }

    public static ArrayList<DoomLineSide> importSideDefs(PersistenceElement in, int length) throws IOException
    {
        final int count = length / SIDE_DEF_SIZE;
        ArrayList<DoomLineSide> sides = new ArrayList<DoomLineSide>();
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel lumpLabelRef = in.startLabel(SIDE_DEFS_TYPE, "sideDefs");
        for ( int i = 0; i < count; i++ ) {
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel labelRef = in.startLabel(SIDE_DEF_TYPE, "sideDef");
            final int x = readShort(in);
            final int y = readShort(in);
            final String upper = readName(in);
            final String lower = readName(in);
            final String middle = readName(in);
            final int sector = readShort(in);
            sides.add(new DoomLineSide(new Vector2Di(x, y), upper, lower, middle, sector));
            in.endLabel(labelRef);
        }
        in.endLabel(lumpLabelRef);
        return sides;
    }

    public static ArrayList<DoomLine> importLineDefs(PersistenceElement in, int length) throws IOException
    {
        final int count = length / LINE_DEF_SIZE;
        ArrayList<DoomLine> lines = new ArrayList<DoomLine>();
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel lumpLabelRef = in.startLabel(LINE_DEFS_TYPE, "lineDefs");
        for ( int i = 0; i < count; i++ ) {
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel labelRef = in.startLabel(LINE_DEF_TYPE, "lineDef");
            final int startVertex = readShort(in);
            final int endVertex = readShort(in);
            final int flags = readShort(in);
            final int special = readShort(in);
            final int tag = readShort(in);
            final int frontSide = readShort(in);
            final int backSide = readShort(in);
            lines.add(new DoomLine(startVertex, endVertex, flags, special, tag, frontSide, backSide));
            in.endLabel(labelRef);
        }
        in.endLabel(lumpLabelRef);
        return lines;
    }

    public static ArrayList<DoomBspLineSegment> importSegs(PersistenceElement in, int length) throws IOException
    {
        final int count = length / SEG_SIZE;
        ArrayList<DoomBspLineSegment> segs = new ArrayList<DoomBspLineSegment>();
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel lumpLabelRef = in.startLabel(SEGS_TYPE, "segs");
        for ( int i = 0; i < count; i++ ) {
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel labelRef = in.startLabel(SEG_TYPE, "seg");
            final int startVertex = readShort(in);
            final int endVertex = readShort(in);
            final int angle = readShort(in);
            final int lineDef = readShort(in);
            final int side = readShort(in);
            final int offset = readShort(in);
            segs.add(new DoomBspLineSegment(startVertex, endVertex, angle, lineDef, side, offset));
            in.endLabel(labelRef);
        }
        in.endLabel(lumpLabelRef);
        return segs;
    }

    public static ArrayList<DoomBspLeaf> importSubSectors(PersistenceElement in, int length) throws IOException
    {
        final int count = length / SUB_SECTOR_SIZE;
        ArrayList<DoomBspLeaf> subSectors = new ArrayList<DoomBspLeaf>();
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel lumpLabelRef = in.startLabel(SUB_SECTORS_TYPE, "subSectors");
        for ( int i = 0; i < count; i++ ) {
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel labelRef = in.startLabel(SUB_SECTOR_TYPE, "subSector");
            final int segCount = readShort(in);
            final int firstSeg = readShort(in);
            subSectors.add(new DoomBspLeaf(segCount, firstSeg));
            in.endLabel(labelRef);
        }
        in.endLabel(lumpLabelRef);
        return subSectors;
    }

    public static ArrayList<DoomBspNode> importNodes(PersistenceElement in, int length) throws IOException
    {
        final int count = length / NODE_SIZE;
        ArrayList<DoomBspNode> nodes = new ArrayList<DoomBspNode>();
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel lumpLabelRef = in.startLabel(NODES_TYPE, "nodes");
        for ( int i = 0; i < count; i++ ) {
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel labelRef = in.startLabel(NODE_TYPE, "node");
            final Vector2Di partitionOrigin = readPoint(in, "partitionOrigin");
            final Vector2Di partitionDirection = readPoint(in, "partitionDirection");
            final Bounds2Di rightBounds = readBox(in, "rightBounds");
            final Bounds2Di leftBounds = readBox(in, "leftBounds");
            final int rightChild = readUnsignedShort(in);
            final int leftChild = readUnsignedShort(in);
            nodes.add(new DoomBspNode(partitionOrigin, partitionDirection, rightBounds, leftBounds, rightChild,
                leftChild));
            in.endLabel(labelRef);
        }
        in.endLabel(lumpLabelRef);
        return nodes;
    }

    /**
    The BLOCKMAP lump in its three parts (DoomLineBlockGrid): the header, with
    the origin of the grid and its size in blocks; the offsets, one per block;
    and the lists of lines, each one up to its LIST_END. A lump shorter than a
    header is only words
    */
    public static DoomLineBlockGrid importBlockMap(PersistenceElement in, int length) throws IOException
    {
        final int count = length / 2;
        ArrayList<Short> words = new ArrayList<Short>();
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel labelRef = in.startLabel(BLOCK_MAP_TYPE, "blockMap");
        if ( count < DoomLineBlockGrid.HEADER_WORDS ) {
            for ( int i = 0; i < count; i++ ) {
                final int word = readShort(in);
                words.add((short)word);
            }
            in.endLabel(labelRef);
            return new DoomLineBlockGrid(words);
        }

        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel headerLabelRef = in.startLabel(BLOCK_MAP_HEADER_TYPE, "header");
        final Vector2Di origin = readPoint(in, "origin");
        final int columns = readShort(in);
        final int rows = readShort(in);
        in.endLabel(headerLabelRef);
        words.add((short)origin.x());
        words.add((short)origin.y());
        words.add((short)columns);
        words.add((short)rows);

        final int blockCount =
            Math.min(Math.max(0, columns) * Math.max(0, rows), count - DoomLineBlockGrid.HEADER_WORDS);
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel offsetsLabelRef = in.startLabel(BLOCK_MAP_OFFSETS_TYPE, "offsets");
        for ( int i = 0; i < blockCount; i++ ) {
            final int offset = readShort(in);
            words.add((short)offset);
        }
        in.endLabel(offsetsLabelRef);

        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel listsLabelRef = in.startLabel(BLOCK_MAP_LISTS_TYPE, "lists");
        while ( words.size() < count ) {
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel listLabelRef = in.startLabel(BLOCK_MAP_LIST_TYPE, "list");
            boolean ended = false;
            while ( !ended && words.size() < count ) {
                final int line = readShort(in);
                words.add((short)line);
                ended = line == DoomLineBlockGrid.LIST_END;
            }
            in.endLabel(listLabelRef);
        }
        in.endLabel(listsLabelRef);
        in.endLabel(labelRef);
        return new DoomLineBlockGrid(words);
    }

    public static DoomSectorReachRejectionTable importReject(PersistenceElement in, int length, int sectorCount)
        throws IOException
    {
        // The bits are one matrix, not records: one read of the whole lump
        final byte[] bits = new byte[Math.max(0, length)];
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel labelRef = in.startLabel(REJECT_TYPE, "reject");
        try {
            check(() -> in.readBytes(bits, 0, bits.length), "read a map lump");
        }
        finally {
            in.endLabel(labelRef);
        }
        ArrayList<Integer> bytes = new ArrayList<Integer>(bits.length);
        for ( int i = 0; i < bits.length; i++ ) {
            bytes.add(bits[i] & 0xFF);
        }
        return new DoomSectorReachRejectionTable(sectorCount, bytes);
    }

    public static void exportThings(PersistenceElement out, ArrayList<DoomMapThing> things) throws IOException
    {
        for ( int i = 0; i < things.size(); i++ ) {
            final DoomMapThing thing = things.get(i);
            writeShort(out, thing.getPosition().x());
            writeShort(out, thing.getPosition().y());
            writeShort(out, thing.getAngle());
            writeShort(out, thing.getType());
            writeShort(out, thing.getFlags());
        }
    }

    public static void exportVertices(PersistenceElement out, ArrayList<Vector2Di> vertices) throws IOException
    {
        for ( int i = 0; i < vertices.size(); i++ ) {
            writeShort(out, vertices.get(i).x());
            writeShort(out, vertices.get(i).y());
        }
    }

    public static void exportSectors(PersistenceElement out, ArrayList<DoomSector> sectors) throws IOException
    {
        for ( int i = 0; i < sectors.size(); i++ ) {
            final DoomSector sector = sectors.get(i);
            writeShort(out, sector.getFloorHeight());
            writeShort(out, sector.getCeilingHeight());
            writeName(out, sector.getFloorFlat());
            writeName(out, sector.getCeilingFlat());
            writeShort(out, sector.getLightLevel());
            writeShort(out, sector.getSpecial());
            writeShort(out, sector.getTag());
        }
    }

    public static void exportSideDefs(PersistenceElement out, ArrayList<DoomLineSide> sides) throws IOException
    {
        for ( int i = 0; i < sides.size(); i++ ) {
            final DoomLineSide side = sides.get(i);
            writeShort(out, side.getTextureOffset().x());
            writeShort(out, side.getTextureOffset().y());
            writeName(out, side.getUpperTexture());
            writeName(out, side.getLowerTexture());
            writeName(out, side.getMiddleTexture());
            writeShort(out, side.getSector());
        }
    }

    public static void exportLineDefs(PersistenceElement out, ArrayList<DoomLine> lines) throws IOException
    {
        for ( int i = 0; i < lines.size(); i++ ) {
            final DoomLine line = lines.get(i);
            writeShort(out, line.getStartVertex());
            writeShort(out, line.getEndVertex());
            writeShort(out, line.getFlags());
            writeShort(out, line.getSpecial());
            writeShort(out, line.getTag());
            writeShort(out, line.getFrontSide());
            writeShort(out, line.getBackSide());
        }
    }

    public static void exportSegs(PersistenceElement out, ArrayList<DoomBspLineSegment> segs) throws IOException
    {
        for ( int i = 0; i < segs.size(); i++ ) {
            final DoomBspLineSegment seg = segs.get(i);
            writeShort(out, seg.getStartVertex());
            writeShort(out, seg.getEndVertex());
            writeShort(out, seg.getAngle());
            writeShort(out, seg.getLine());
            writeShort(out, seg.getSide());
            writeShort(out, seg.getOffset());
        }
    }

    public static void exportSubSectors(PersistenceElement out, ArrayList<DoomBspLeaf> subSectors)
        throws IOException
    {
        for ( int i = 0; i < subSectors.size(); i++ ) {
            writeShort(out, subSectors.get(i).getLineSegmentCount());
            writeShort(out, subSectors.get(i).getFirstLineSegment());
        }
    }

    public static void exportNodes(PersistenceElement out, ArrayList<DoomBspNode> nodes) throws IOException
    {
        for ( int i = 0; i < nodes.size(); i++ ) {
            final DoomBspNode node = nodes.get(i);
            writeShort(out, node.getPartitionOrigin().x());
            writeShort(out, node.getPartitionOrigin().y());
            writeShort(out, node.getPartitionDirection().x());
            writeShort(out, node.getPartitionDirection().y());
            writeBox(out, node.getRightBounds());
            writeBox(out, node.getLeftBounds());
            writeShort(out, node.getRightChild());
            writeShort(out, node.getLeftChild());
        }
    }

    public static void exportBlockMap(PersistenceElement out, DoomLineBlockGrid blockMap) throws IOException
    {
        for ( int i = 0; i < blockMap.getWords().size(); i++ ) {
            writeShort(out, blockMap.getWords().get(i));
        }
    }

    public static void exportReject(PersistenceElement out, DoomSectorReachRejectionTable reject) throws IOException
    {
        for ( int i = 0; i < reject.getBytes().size(); i++ ) {
            final int value = reject.getBytes().get(i);
            check(() -> out.writeInt8(value), "write a map lump");
        }
    }
}
