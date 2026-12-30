package vsdk.toolkit.io.geometry.doom;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.IOException;
import java.util.ArrayList;

import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Bounds2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.environment.geometry.doom.DoomBspNode;
import vsdk.toolkit.environment.geometry.doom.DoomBspTree;
import vsdk.toolkit.environment.geometry.doom.DoomLineBlockGrid;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomMapThing;
import vsdk.toolkit.environment.geometry.doom.DoomMapThingType;
import vsdk.toolkit.environment.geometry.doom.DoomSectorReachRejectionTable;
import vsdk.toolkit.environment.geometry.doom.DoomSkyBackground;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.geometry.doom.wad.DoomTestWads;
import vsdk.toolkit.io.geometry.doom.wad.WadArchivePersistence;
import vsdk.toolkit.io.geometry.doom.wad.WadDirectory;
import vsdk.toolkit.io.geometry.doom.wad.WadLump;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The tests of DoomMapPersistence, with their helpers.
*/
class DoomMapPersistenceTest
{
    /**
    A lump of a WAD file: its name and its bytes
    */
    static class TestLump
    {
        private final String name;
        private final ArrayList<Integer> bytes;

        TestLump()
        {
            name = "";
            bytes = new ArrayList<Integer>();
        }

        TestLump(String inName, ArrayList<Integer> inBytes)
        {
            name = inName;
            bytes = new ArrayList<Integer>(inBytes);
        }

        String getName()
        {
            return name;
        }

        ArrayList<Integer> getBytes()
        {
            return bytes;
        }

        int getLength()
        {
            return bytes.size();
        }

        byte[] getData()
        {
            byte[] data = new byte[bytes.size()];
            for ( int i = 0; i < data.length; i++ ) {
                data[i] = (byte)(int)bytes.get(i);
            }
            return data;
        }
    }

    /**
    The reader of a lump
    */
    private interface LumpImport<T>
    {
        T importFrom(PersistenceElement in, int length) throws IOException;
    }

    /**
    The writer of a lump
    */
    private interface LumpExport<T>
    {
        void exportTo(PersistenceElement out, T model) throws IOException;
    }

    /**
    memcmp: 0 when the first length bytes of both are the same
    */
    private static int compareBytes(byte[] a, int aStart, byte[] b, int length)
    {
        for ( int i = 0; i < length; i++ ) {
            if ( a[aStart + i] != b[i] ) {
                return (a[aStart + i] & 0xFF) - (b[i] & 0xFF);
            }
        }
        return 0;
    }

    /**
    Every lump of a WAD file of the tests, read with the directory of the file
    */
    static ArrayList<TestLump> readWad(String fileName) throws IOException
    {
        ArrayList<TestLump> lumps = new ArrayList<TestLump>();
        FilePersistenceElement in = openWad(fileName);
        if ( in == null ) {
            return lumps;
        }
        final WadDirectory directory = WadArchivePersistence.importDirectory(in);
        for ( int i = 0; i < directory.getLumpCount(); i++ ) {
            final WadLump lump = directory.getLump(i);
            lumps.add(new TestLump(lump.getName(), WadArchivePersistence.importLump(in, lump)));
        }
        in.close();
        return lumps;
    }

    static boolean isMap(ArrayList<TestLump> lumps, int i)
    {
        return i + 10 < lumps.size() && lumps.get(i + DoomMapPersistence.THINGS_LUMP).getName().equals("THINGS");
    }

    /**
    Reads a lump with `lumpImport`, writes it back with `write` and compares the bytes
    */
    static <T> void expectRoundTrip(TestLump lump, LumpImport<T> lumpImport, LumpExport<T> write, int recordSize,
                                    String where) throws IOException
    {
        FilePersistenceElement in = FilePersistenceElement.ofBytes(lump.getData());
        final T model = lumpImport.importFrom(in, lump.getLength());
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        FilePersistenceElement out = new FilePersistenceElement(bytes);
        write.exportTo(out, model);
        final int length = lump.getLength() - lump.getLength() % recordSize;
        expectEq(bytes.size(), length, where);
        expectEq(0, compareBytes(bytes.toByteArray(), 0, lump.getData(), length), where);
    }

    static void expectRejectRoundTrip(TestLump lump, int sectorCount, String where) throws IOException
    {
        FilePersistenceElement in = FilePersistenceElement.ofBytes(lump.getData());
        final DoomSectorReachRejectionTable reject = DoomMapPersistence.importReject(in, lump.getLength(), sectorCount);
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        FilePersistenceElement out = new FilePersistenceElement(bytes);
        DoomMapPersistence.exportReject(out, reject);
        expectEq(bytes.size(), lump.getLength(), where);
        expectEq(0, compareBytes(bytes.toByteArray(), 0, lump.getData(), lump.getLength()), where);
    }

    static void blockMapExport(PersistenceElement out, DoomLineBlockGrid blockMap) throws IOException
    {
        DoomMapPersistence.exportBlockMap(out, blockMap);
    }

    /**
    The lump with zeros after the end of the texture names of each record (at nameOffsets, 8 bytes each): a name
    ends at its first null character, and some side definitions of E4M7 of The Ultimate Doom have bytes of the
    memory of the editor after it
    */
    static TestLump withCleanNames(TestLump lump, int recordSize, int[] nameOffsets, int nameCount)
    {
        ArrayList<Integer> bytes = new ArrayList<Integer>(lump.getBytes());
        for ( int record = 0; record + recordSize <= lump.getLength(); record += recordSize ) {
            for ( int n = 0; n < nameCount; n++ ) {
                boolean ended = false;
                for ( int k = 0; k < 8; k++ ) {
                    final int at = record + nameOffsets[n] + k;
                    final int c = bytes.get(at);
                    ended = ended || c == 0;
                    bytes.set(at, ended ? 0 : c);
                }
            }
        }
        return new TestLump(lump.getName(), bytes);
    }

    /**
    Every map of a WAD: each geometry lump is written back as it was read
    */
    static int expectMapsRoundTrip(String fileName) throws IOException
    {
        final ArrayList<TestLump> lumps = readWad(fileName);
        int maps = 0;
        for ( int i = 0; i < lumps.size(); i++ ) {
            if ( !isMap(lumps, i) ) {
                continue;
            }
            maps++;
            final String where = fileName + " " + lumps.get(i).getName();
            expectRoundTrip(lumps.get(i + DoomMapPersistence.LINE_DEFS_LUMP), DoomMapPersistence::importLineDefs,
                DoomMapPersistence::exportLineDefs, DoomMapPersistence.LINE_DEF_SIZE, where);
            final int[] sideDefNames = { 4, 12, 20 };
            expectRoundTrip(withCleanNames(lumps.get(i + DoomMapPersistence.SIDE_DEFS_LUMP),
                    DoomMapPersistence.SIDE_DEF_SIZE, sideDefNames, 3),
                DoomMapPersistence::importSideDefs,
                DoomMapPersistence::exportSideDefs, DoomMapPersistence.SIDE_DEF_SIZE, where);
            expectRoundTrip(lumps.get(i + DoomMapPersistence.VERTEXES_LUMP), DoomMapPersistence::importVertices,
                DoomMapPersistence::exportVertices, DoomMapPersistence.VERTEX_SIZE, where);
            expectRoundTrip(lumps.get(i + DoomMapPersistence.SEGS_LUMP), DoomMapPersistence::importSegs,
                DoomMapPersistence::exportSegs, DoomMapPersistence.SEG_SIZE, where);
            expectRoundTrip(lumps.get(i + DoomMapPersistence.SUB_SECTORS_LUMP), DoomMapPersistence::importSubSectors,
                DoomMapPersistence::exportSubSectors, DoomMapPersistence.SUB_SECTOR_SIZE, where);
            expectRoundTrip(lumps.get(i + DoomMapPersistence.NODES_LUMP), DoomMapPersistence::importNodes,
                DoomMapPersistence::exportNodes, DoomMapPersistence.NODE_SIZE, where);
            final int[] sectorNames = { 4, 12 };
            expectRoundTrip(withCleanNames(lumps.get(i + DoomMapPersistence.SECTORS_LUMP),
                    DoomMapPersistence.SECTOR_SIZE, sectorNames, 2),
                DoomMapPersistence::importSectors,
                DoomMapPersistence::exportSectors, DoomMapPersistence.SECTOR_SIZE, where);
            expectRoundTrip(lumps.get(i + DoomMapPersistence.BLOCK_MAP_LUMP), DoomMapPersistence::importBlockMap,
                DoomMapPersistenceTest::blockMapExport, 2, where);
            expectRejectRoundTrip(
                lumps.get(i + DoomMapPersistence.REJECT_LUMP),
                lumps.get(i + DoomMapPersistence.SECTORS_LUMP).getLength() / DoomMapPersistence.SECTOR_SIZE, where);
        }
        return maps;
    }

    /**
    The element of a WAD file of the tests, or null when it is not there
    */
    static FilePersistenceElement openWad(String fileName) throws IOException
    {
        final File file = new File(DoomTestWads.pathOf(fileName));
        return file.isFile() ? new FilePersistenceElement(file) : null;
    }

    @Test
    void doomMapsRoundTrip() throws IOException
    {
        final int maps = expectMapsRoundTrip("doom.wad");
        if ( maps == 0 ) {
            Assumptions.abort(DoomTestWads.notFound("doom.wad"));
        }
        expectEq(maps, 36);
    }

    @Test
    void sharewareMapsRoundTrip() throws IOException
    {
        final int maps = expectMapsRoundTrip("doomShareware.wad");
        if ( maps == 0 ) {
            Assumptions.abort(DoomTestWads.notFound("doomShareware.wad"));
        }
        expectEq(maps, 36);
    }

    @Test
    void readsAMapOfAWadFile() throws IOException
    {
        // Arrange
        FilePersistenceElement in = openWad("doom.wad");
        if ( in == null ) {
            Assumptions.abort(DoomTestWads.notFound("doom.wad"));
        }
        final WadDirectory directory = WadArchivePersistence.importDirectory(in);
        final int marker = directory.findLump("E1M1");

        // Action
        final ArrayList<Integer> maps = DoomMapPersistence.findMaps(directory);
        final DoomMap map = DoomMapPersistence.importMap(in, directory, marker,
            new DoomSkyBackground("F_SKY1", "SKY1"));
        in.close();

        // Assert
        expectEq(36, maps.size());
        expectEq(marker, maps.get(0));
        expectFalse(DoomMapPersistence.isMapMarker(directory, marker + 1));
        expectTrue(map.getName().equals("E1M1"));
        expectTrue(map.getSkyBackground().getTexture().equals("SKY1"));
        expectEq(directory.getLump(marker + DoomMapPersistence.VERTEXES_LUMP).getSize() /
            DoomMapPersistence.VERTEX_SIZE, map.getVertices().size());
        expectEq(directory.getLump(marker + DoomMapPersistence.SECTORS_LUMP).getSize() /
            DoomMapPersistence.SECTOR_SIZE, map.getSectors().size());
        expectEq(directory.getLump(marker + DoomMapPersistence.LINE_DEFS_LUMP).getSize() /
            DoomMapPersistence.LINE_DEF_SIZE, map.getLines().size());
        expectEq(directory.getLump(marker + DoomMapPersistence.NODES_LUMP).getSize() /
            DoomMapPersistence.NODE_SIZE, map.getNodes().size());
        expectEq(directory.getLump(marker + DoomMapPersistence.REJECT_LUMP).getSize(),
            map.getSectorReachRejectionTable().getBytes().size());
    }

    @Test
    void theNodesOfEveryMapAreATreeWithTheLastNodeAsRoot() throws IOException
    {
        // Arrange
        FilePersistenceElement in = openWad("doom.wad");
        if ( in == null ) {
            Assumptions.abort(DoomTestWads.notFound("doom.wad"));
        }
        final WadDirectory directory = WadArchivePersistence.importDirectory(in);
        final ArrayList<Integer> maps = DoomMapPersistence.findMaps(directory);

        for ( int marker : maps ) {
            // Action
            final DoomMap map = DoomMapPersistence.importMap(in, directory, marker,
                new DoomSkyBackground("F_SKY1", "SKY1"));
            final DoomBspTree tree = new DoomBspTree(map.getNodes());

            // Assert: the root is the last node, and every node hangs from it, named by one parent only
            expectEq(tree.getRoot(), map.getNodes().size() - 1);
            int namedChildren = 0;
            for ( int i = 0; i < tree.getNumberOfNodes(); i++ ) {
                expectTrue(tree.getDepth(i) >= 0);
                for ( int side = 0; side < 2; side++ ) {
                    if ( tree.getChildNode(i, side) != DoomBspTree.NO_NODE ) {
                        namedChildren++;
                    }
                }
            }
            expectEq(namedChildren, tree.getNumberOfNodes() - 1);
        }
        in.close();
    }

    @Test
    void aMapWhoseSegsReferToNoLineIsNotRead() throws IOException
    {
        // Arrange: a WAD with the lumps of E1M1 of doom.wad, whose first seg
        // refers to the line 0x7fff
        FilePersistenceElement in = openWad("doom.wad");
        if ( in == null ) {
            Assumptions.abort(DoomTestWads.notFound("doom.wad"));
        }
        final WadDirectory original = WadArchivePersistence.importDirectory(in);
        final int marker = original.findLump("E1M1");
        ArrayList<WadLump> lumps = new ArrayList<WadLump>();
        ArrayList<ArrayList<Integer>> contents = new ArrayList<ArrayList<Integer>>();
        int position = WadArchivePersistence.HEADER_SIZE;
        for ( int i = 0; i <= DoomMapPersistence.BLOCK_MAP_LUMP; i++ ) {
            final WadLump lump = original.getLump(marker + i);
            ArrayList<Integer> bytes = WadArchivePersistence.importLump(in, lump);
            if ( i == DoomMapPersistence.SEGS_LUMP ) {
                // The line of a seg is its fourth short
                bytes.set(6, 0xff);
                bytes.set(7, 0x7f);
            }
            lumps.add(new WadLump(lump.getName(), position, lump.getSize()));
            contents.add(bytes);
            position += lump.getSize();
        }
        in.close();
        final WadDirectory directory = new WadDirectory("PWAD", lumps);
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        FilePersistenceElement out = new FilePersistenceElement(bytes);
        WadArchivePersistence.exportHeader(out, directory, position);
        for ( int i = 0; i < contents.size(); i++ ) {
            if ( contents.get(i).size() > 0 ) {
                final byte[] data = new TestLump("", contents.get(i)).getData();
                out.writeBytes(data, 0, data.length);
            }
        }
        WadArchivePersistence.exportDirectory(out, directory);
        FilePersistenceElement wad = FilePersistenceElement.ofBytes(bytes.toByteArray());

        // Action
        String message = "";
        try {
            DoomMapPersistence.importMap(wad, directory, 0, new DoomSkyBackground("F_SKY1", "SKY1"));
        }
        catch ( IOException e ) {
            message = e.getMessage();
        }

        // Assert
        expectEq("DoomMapPersistence: seg 0 refers to 32767 of 486", message);
    }

    @Test
    void readsTheRecords() throws IOException
    {
        // Arrange: one vertex and one node, little endian
        final byte[] vertex = { 0x40, 0x00, (byte)0xe0, (byte)0xff };
        final byte[] node = { 0x10, 0x00, 0x20, 0x00, 0x00, 0x00, 0x40, 0x00, // partition
                              0x40, 0x00, 0x00, 0x00, 0x10, 0x00, 0x30, 0x00, // right: top, bottom, left, right
                              0x40, 0x00, 0x00, 0x00, (byte)0xf0, (byte)0xff, 0x10, 0x00, // left
                              0x03, 0x00, 0x05, (byte)0x80 };                 // children
        FilePersistenceElement vertexIn = FilePersistenceElement.ofBytes(vertex);
        FilePersistenceElement nodeIn = FilePersistenceElement.ofBytes(node);

        // Action
        final ArrayList<Vector2Di> vertices = DoomMapPersistence.importVertices(vertexIn, 4);
        final ArrayList<DoomBspNode> nodes = DoomMapPersistence.importNodes(nodeIn, 28);

        // Assert
        expectEq(vertices.size(), 1);
        expectEq(vertices.get(0), new Vector2Di(64, -32));
        expectEq(nodes.size(), 1);
        expectEq(nodes.get(0).getPartitionOrigin(), new Vector2Di(16, 32));
        expectEq(nodes.get(0).getPartitionDirection(), new Vector2Di(0, 64));
        expectEq(nodes.get(0).getRightBounds(), new Bounds2Di(new Vector2Di(16, 0), new Vector2Di(48, 64)));
        expectEq(nodes.get(0).getLeftBounds(), new Bounds2Di(new Vector2Di(-16, 0), new Vector2Di(16, 64)));
        expectEq(nodes.get(0).getRightChild(), 3);
        expectTrue(DoomBspNode.isLeaf(nodes.get(0).getLeftChild()));
        expectEq(DoomBspNode.indexOf(nodes.get(0).getLeftChild()), 5);
    }

    @Test
    void readsAndWritesTheThingsOfAMap() throws IOException
    {
        // Arrange
        FilePersistenceElement in = openWad("doom.wad");
        if ( in == null ) {
            Assumptions.abort(DoomTestWads.notFound("doom.wad"));
        }
        final WadDirectory directory = WadArchivePersistence.importDirectory(in);
        final int marker = directory.findLump("E1M1");
        final WadLump lump = directory.getLump(marker + DoomMapPersistence.THINGS_LUMP);
        final ArrayList<Integer> original = WadArchivePersistence.importLump(in, lump);

        // Action
        final ArrayList<DoomMapThing> things = DoomMapPersistence.importMapThings(in, directory, marker);
        in.close();
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        FilePersistenceElement out = new FilePersistenceElement(bytes);
        DoomMapPersistence.exportThings(out, things);

        // Assert: the first player starts at (1056, -3616), facing +y
        expectEq(lump.getSize() / DoomMapPersistence.THING_SIZE, things.size());
        int starts = 0;
        for ( int i = 0; i < things.size(); i++ ) {
            if ( things.get(i).getThingType() == DoomMapThingType.PLAYER_1_START ) {
                starts++;
                expectEq(1056, things.get(i).getPosition().x());
                expectEq(-3616, things.get(i).getPosition().y());
                expectEq(90, things.get(i).getAngle());
            }
        }
        expectEq(1, starts);
        expectEq(original.size(), (long)bytes.size());
        expectEq(0, compareBytes(new TestLump("", original).getData(), 0, bytes.toByteArray(), original.size()));
    }

    private static byte[] wordBytes(short[] words, int extraBytes)
    {
        byte[] data = new byte[words.length * 2 + extraBytes];
        for ( int i = 0; i < words.length; i++ ) {
            data[2 * i] = (byte)(words[i] & 0xFF);
            data[2 * i + 1] = (byte)((words[i] >> 8) & 0xFF);
        }
        return data;
    }

    @Test
    void given_blockMapLump_when_imported_then_itsHeaderOffsetsAndListsAreItsWords() throws IOException
    {
        // Arrange: 2 x 1 blocks, two lists, the last one without its end, and an odd byte
        final short[] words = { -776, -4872, 2, 1, 6, 10, 0, 0, 1, -1, 0, 1 };
        final byte[] data = wordBytes(words, 1);
        FilePersistenceElement in = FilePersistenceElement.ofBytes(data);

        // Action
        final DoomLineBlockGrid grid = DoomMapPersistence.importBlockMap(in, data.length);

        // Assert
        expectEq(grid.getWords().size(), words.length);
        for ( int i = 0; i < words.length; i++ ) {
            expectEq((int)grid.getWords().get(i), (int)words[i]);
        }
        expectEq(grid.getOrigin(), new Vector2Di(-776, -4872));
        expectEq(grid.getListStarts().size(), 2);
    }

    @Test
    void given_lumpShorterThanAHeader_when_imported_then_itsWordsAreKept() throws IOException
    {
        // Arrange
        final short[] words = { 5, -1, 7 };
        final byte[] data = wordBytes(words, 0);

        // Action
        final DoomLineBlockGrid grid =
            DoomMapPersistence.importBlockMap(FilePersistenceElement.ofBytes(data), data.length);

        // Assert
        expectFalse(grid.hasHeader());
        expectEq(grid.getWords().size(), 3);
        expectEq((int)grid.getWords().get(1), -1);
    }
}
