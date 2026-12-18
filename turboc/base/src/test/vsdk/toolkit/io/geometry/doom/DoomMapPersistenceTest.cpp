#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include <string.h>

#include "java/io/ByteArrayOutputStream.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspTree.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThingType.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/geometry/doom/DoomMapPersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"

/**
The tests of DoomMapPersistence, with their helpers.
*/
class DoomMapPersistenceTest
{
  public:
    /**
    A lump of a WAD file: its name and its bytes
    */
    class TestLump
    {
      private:
        String name;
        ArrayList<unsigned char> bytes;

      public:
        // Only used by ArrayList
        TestLump();
        TestLump(const String &inName, const ArrayList<unsigned char> &inBytes);
        const String &getName() const;
        const ArrayList<unsigned char> &getBytes() const;
        long getLength() const;
        const unsigned char *getData() const;
    };

    /**
    Every lump of a WAD file of the tests, read with the directory of the file
    */
    static ArrayList<TestLump> readWad(const char *fileName);

    static BOOLEAN isMap(const ArrayList<TestLump> &lumps, long i);

    static void expectRejectRoundTrip(const TestLump &lump, long sectorCount, const String &where);

    /**
    The lump with zeros after the end of the texture names of each record (at nameOffsets, 8 bytes each): a name
    ends at its first null character, and some side definitions of E4M7 of The Ultimate Doom have bytes of the
    memory of the editor after it
    */
    static TestLump withCleanNames(const TestLump &lump, long recordSize, const long *nameOffsets, long nameCount);

    static BOOLEAN blockMapExport(PersistenceElement &out, const DoomLineBlockGrid &blockMap, String *outProblem);

    /**
    Every map of a WAD: each geometry lump is written back as it was read
    */
    static long expectMapsRoundTrip(const char *fileName);

    /**
    The element of a WAD file of the tests, or null when it is not there
    */
    static FilePersistenceElement *openWad(const char *fileName);
};

inline DoomMapPersistenceTest::TestLump::TestLump()
    : name(), bytes()
{
}

inline DoomMapPersistenceTest::TestLump::TestLump(const String &inName,
                                                   const ArrayList<unsigned char> &inBytes)
    : name(inName), bytes(inBytes)
{
}

inline const String &DoomMapPersistenceTest::TestLump::getName() const
{
    return name;
}

inline const ArrayList<unsigned char> &DoomMapPersistenceTest::TestLump::getBytes() const
{
    return bytes;
}

inline long DoomMapPersistenceTest::TestLump::getLength() const
{
    return ((long)(bytes.size()));
}

inline const unsigned char *DoomMapPersistenceTest::TestLump::getData() const
{
    return bytes.size() > 0 ? &bytes.get(0) : NULL;
}

ArrayList<DoomMapPersistenceTest::TestLump> DoomMapPersistenceTest::readWad(const char *fileName)
{
    ArrayList<TestLump> lumps;
    const String path = DoomTestWads::pathOf(fileName);
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == NULL)
    {
        return lumps;
    }
    String problem;
    WadDirectory directory;
    if (WadArchivePersistence::importDirectory(*in, &directory, &problem))
    {
        for (long i = 0; i < directory.getLumpCount(); i++)
        {
            const WadLump &lump = directory.getLump(i);
            ArrayList<unsigned char> bytes;
            WadArchivePersistence::importLump(*in, lump, &bytes, &problem);
            lumps.add(TestLump(lump.getName(), bytes));
        }
    }
    in->close();
    delete in;
    return lumps;
}

BOOLEAN DoomMapPersistenceTest::isMap(const ArrayList<TestLump> &lumps, long i)
{
    return i + 10 < lumps.size() && lumps.get(i + DoomMapPersistence::THINGS_LUMP).getName().equals("THINGS");
}

/**
Reads a lump with `import`, writes it back with `write` and compares the bytes

C++ port note: a function template of the file, not a member template of the
fixture (Turbo C++ 3.0 has no member templates); the readers and the writers
report their problems instead of throwing
*/
template <class T>
static void expectRoundTrip(const DoomMapPersistenceTest::TestLump &lump,
                            BOOLEAN (*import)(PersistenceElement &, long, T *, String *),
                            BOOLEAN (*write)(PersistenceElement &, const T &, String *), long recordSize,
                            const String &where)
{
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(lump.getData(), (int)lump.getLength());
    String problem;
    T model;
    import(*in, lump.getLength(), &model, &problem);
    delete in;
    ByteArrayOutputStream bytes;
    FilePersistenceElement out(&bytes);
    write(out, model, &problem);
    const long length = lump.getLength() - lump.getLength() % recordSize;
    if (!EXPECT_EQ(bytes.size(), length))
    {
        printf("%s\n", where.c_str());
        return;
    }
    if (!EXPECT_EQ(0, memcmp(bytes.toByteArray(), lump.getData(), length)))
    {
        printf("%s\n", where.c_str());
    }
}

void DoomMapPersistenceTest::expectRejectRoundTrip(const TestLump &lump, long sectorCount, const String &where)
{
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(lump.getData(), (int)lump.getLength());
    String problem;
    DoomSectorReachRejectionTable reject;
    DoomMapPersistence::importReject(*in, lump.getLength(), sectorCount, &reject, &problem);
    delete in;
    ByteArrayOutputStream bytes;
    FilePersistenceElement out(&bytes);
    DoomMapPersistence::exportReject(out, reject, &problem);
    if (!EXPECT_EQ(bytes.size(), lump.getLength()))
    {
        printf("%s\n", where.c_str());
        return;
    }
    if (!EXPECT_EQ(0, memcmp(bytes.toByteArray(), lump.getData(), lump.getLength())))
    {
        printf("%s\n", where.c_str());
    }
}

BOOLEAN DoomMapPersistenceTest::blockMapExport(PersistenceElement &out, const DoomLineBlockGrid &blockMap,
                                               String *outProblem)
{
    return DoomMapPersistence::exportBlockMap(out, blockMap, outProblem);
}

DoomMapPersistenceTest::TestLump DoomMapPersistenceTest::withCleanNames(const TestLump &lump, long recordSize,
                                                                          const long *nameOffsets, long nameCount)
{
    ArrayList<unsigned char> bytes = lump.getBytes();
    for (long record = 0; record + recordSize <= lump.getLength(); record += recordSize)
    {
        for (long n = 0; n < nameCount; n++)
        {
            BOOLEAN ended = FALSE;
            for (long k = 0; k < 8; k++)
            {
                unsigned char &c = bytes.get(record + nameOffsets[n] + k);
                ended = ended || c == 0;
                c = ended ? 0 : c;
            }
        }
    }
    return TestLump(lump.getName(), bytes);
}

long DoomMapPersistenceTest::expectMapsRoundTrip(const char *fileName)
{
    const ArrayList<TestLump> lumps = readWad(fileName);
    long maps = 0;
    for (long i = 0; i < lumps.size(); i++)
    {
        if (!isMap(lumps, i))
        {
            continue;
        }
        maps++;
        String where = fileName;
        where += " ";
        where += lumps.get(i).getName();
        expectRoundTrip(lumps.get(i + DoomMapPersistence::LINE_DEFS_LUMP), &DoomMapPersistence::importLineDefs,
                        &DoomMapPersistence::exportLineDefs, DoomMapPersistence::LINE_DEF_SIZE, where);
        const long sideDefNames[3] = { 4, 12, 20 };
        expectRoundTrip(withCleanNames(lumps.get(i + DoomMapPersistence::SIDE_DEFS_LUMP),
                                       DoomMapPersistence::SIDE_DEF_SIZE, sideDefNames, 3),
                        &DoomMapPersistence::importSideDefs,
                        &DoomMapPersistence::exportSideDefs, DoomMapPersistence::SIDE_DEF_SIZE, where);
        expectRoundTrip(lumps.get(i + DoomMapPersistence::VERTEXES_LUMP), &DoomMapPersistence::importVertices,
                        &DoomMapPersistence::exportVertices, DoomMapPersistence::VERTEX_SIZE, where);
        expectRoundTrip(lumps.get(i + DoomMapPersistence::SEGS_LUMP), &DoomMapPersistence::importSegs,
                        &DoomMapPersistence::exportSegs, DoomMapPersistence::SEG_SIZE, where);
        expectRoundTrip(lumps.get(i + DoomMapPersistence::SUB_SECTORS_LUMP), &DoomMapPersistence::importSubSectors,
                        &DoomMapPersistence::exportSubSectors, DoomMapPersistence::SUB_SECTOR_SIZE, where);
        expectRoundTrip(lumps.get(i + DoomMapPersistence::NODES_LUMP), &DoomMapPersistence::importNodes,
                        &DoomMapPersistence::exportNodes, DoomMapPersistence::NODE_SIZE, where);
        const long sectorNames[2] = { 4, 12 };
        expectRoundTrip(withCleanNames(lumps.get(i + DoomMapPersistence::SECTORS_LUMP),
                                       DoomMapPersistence::SECTOR_SIZE, sectorNames, 2),
                        &DoomMapPersistence::importSectors,
                        &DoomMapPersistence::exportSectors, DoomMapPersistence::SECTOR_SIZE, where);
        expectRoundTrip(lumps.get(i + DoomMapPersistence::BLOCK_MAP_LUMP), &DoomMapPersistence::importBlockMap,
                        &blockMapExport, 2, where);
        expectRejectRoundTrip(
            lumps.get(i + DoomMapPersistence::REJECT_LUMP),
            lumps.get(i + DoomMapPersistence::SECTORS_LUMP).getLength() / DoomMapPersistence::SECTOR_SIZE, where);
    }
    return maps;
}

FilePersistenceElement *DoomMapPersistenceTest::openWad(const char *fileName)
{
    const String path = DoomTestWads::pathOf(fileName);
    return FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
}

TEST_F(DoomMapPersistenceTest, DoomMapsRoundTrip)
{
    const long maps = expectMapsRoundTrip("doom.wad");
    if (maps == 0)
    {
        VITRAL_SKIP(DoomTestWads::notFound("doom.wad").c_str());
    }
    EXPECT_EQ(maps, 36);
}

TEST_F(DoomMapPersistenceTest, SharewareMapsRoundTrip)
{
    const long maps = expectMapsRoundTrip("doomShareware.wad");
    if (maps == 0)
    {
        VITRAL_SKIP(DoomTestWads::notFound("doomShareware.wad").c_str());
    }
    EXPECT_EQ(maps, 36);
}

TEST_F(DoomMapPersistenceTest, ReadsAMapOfAWadFile)
{
    // Arrange
    const String path = DoomTestWads::pathOf("doom.wad");
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == NULL)
    {
        VITRAL_SKIP(DoomTestWads::notFound("doom.wad").c_str());
    }
    String problem;
    WadDirectory directory;
    ASSERT_TRUE(WadArchivePersistence::importDirectory(*in, &directory, &problem));
    const long marker = directory.findLump("E1M1");

    // Action
    const ArrayList<long> maps = DoomMapPersistence::findMaps(directory);
    DoomMap map;
    const BOOLEAN read =
        DoomMapPersistence::importMap(*in, directory, marker, DoomSkyBackground("F_SKY1", "SKY1"), &map, &problem);
    in->close();
    delete in;

    // Assert
    ASSERT_TRUE(read);
    ASSERT_EQ(36, maps.size());
    EXPECT_EQ(marker, maps.get(0));
    EXPECT_FALSE(DoomMapPersistence::isMapMarker(directory, marker + 1));
    EXPECT_TRUE(map.getName().equals("E1M1"));
    EXPECT_TRUE(map.getSkyBackground().getTexture().equals("SKY1"));
    EXPECT_EQ(directory.getLump(marker + DoomMapPersistence::VERTEXES_LUMP).getSize() / DoomMapPersistence::VERTEX_SIZE,
              map.getVertices().size());
    EXPECT_EQ(directory.getLump(marker + DoomMapPersistence::SECTORS_LUMP).getSize() / DoomMapPersistence::SECTOR_SIZE,
              map.getSectors().size());
    EXPECT_EQ(directory.getLump(marker + DoomMapPersistence::LINE_DEFS_LUMP).getSize() /
                  DoomMapPersistence::LINE_DEF_SIZE,
              map.getLines().size());
    EXPECT_EQ(directory.getLump(marker + DoomMapPersistence::NODES_LUMP).getSize() / DoomMapPersistence::NODE_SIZE,
              map.getNodes().size());
    EXPECT_EQ(directory.getLump(marker + DoomMapPersistence::REJECT_LUMP).getSize(),
              map.getSectorReachRejectionTable().getBytes().size());
}

TEST_F(DoomMapPersistenceTest, TheNodesOfEveryMapAreATreeWithTheLastNodeAsRoot)
{
    // Arrange
    FilePersistenceElement *in = openWad("doom.wad");
    if (in == NULL)
    {
        VITRAL_SKIP(DoomTestWads::notFound("doom.wad").c_str());
    }
    String problem;
    WadDirectory directory;
    ASSERT_TRUE(WadArchivePersistence::importDirectory(*in, &directory, &problem));
    const ArrayList<long> maps = DoomMapPersistence::findMaps(directory);
    long m;
    long i;
    long side;

    for (m = 0; m < maps.size(); m++)
    {
        // Action
        DoomMap map;
        ASSERT_TRUE(DoomMapPersistence::importMap(*in, directory, maps.get(m), DoomSkyBackground("F_SKY1", "SKY1"),
                                                  &map, &problem));
        const DoomBspTree tree(map.getNodes());

        // Assert: the root is the last node, and every node hangs from it, named by one parent only
        EXPECT_EQ(tree.getRoot(), map.getNodes().size() - 1);
        long namedChildren = 0;
        for (i = 0; i < tree.getNumberOfNodes(); i++)
        {
            EXPECT_TRUE(tree.getDepth(i) >= 0);
            for (side = 0; side < 2; side++)
            {
                if (tree.getChildNode(i, side) != DoomBspTree::NO_NODE)
                {
                    namedChildren++;
                }
            }
        }
        EXPECT_EQ(namedChildren, tree.getNumberOfNodes() - 1);
    }
    in->close();
    delete in;
}

TEST_F(DoomMapPersistenceTest, AMapWhoseSegsReferToNoLineIsNotRead)
{
    long i;
    // Arrange: a WAD with the lumps of E1M1 of doom.wad, whose first seg
    // refers to the line 0x7fff
    FilePersistenceElement *in = openWad("doom.wad");
    if (in == NULL)
    {
        VITRAL_SKIP(DoomTestWads::notFound("doom.wad").c_str());
    }
    String problem;
    WadDirectory original;
    ASSERT_TRUE(WadArchivePersistence::importDirectory(*in, &original, &problem));
    const long marker = original.findLump("E1M1");
    ArrayList<WadLump> lumps;
    ArrayList<ArrayList<unsigned char> > contents;
    long position = WadArchivePersistence::HEADER_SIZE;
    for (i = 0; i <= DoomMapPersistence::BLOCK_MAP_LUMP; i++)
    {
        const WadLump &lump = original.getLump(marker + i);
        ArrayList<unsigned char> bytes;
        WadArchivePersistence::importLump(*in, lump, &bytes, &problem);
        if (i == DoomMapPersistence::SEGS_LUMP)
        {
            // The line of a seg is its fourth short
            bytes.set(6, 0xff);
            bytes.set(7, 0x7f);
        }
        lumps.add(WadLump(lump.getName(), position, lump.getSize()));
        contents.add(bytes);
        position += lump.getSize();
    }
    in->close();
    delete in;
    const WadDirectory directory(String("PWAD"), lumps);
    ByteArrayOutputStream bytes;
    FilePersistenceElement out(&bytes);
    WadArchivePersistence::exportHeader(out, directory, position, &problem);
    for (i = 0; i < contents.size(); i++)
    {
        if (contents.get(i).size() > 0)
        {
            out.writeBytes(&contents.get(i).get(0), 0, ((int)(contents.get(i).size())));
        }
    }
    WadArchivePersistence::exportDirectory(out, directory, &problem);
    FilePersistenceElement *wad = FilePersistenceElement::ofBytes(bytes.toByteArray(), (int)bytes.size());

    // Action: the message of the IOException of the cpp port is the problem reported
    String message;
    DoomMap map;
    DoomMapPersistence::importMap(*wad, directory, 0, DoomSkyBackground("F_SKY1", "SKY1"), &map, &message);
    delete wad;

    // Assert
    EXPECT_STREQ("DoomMapPersistence: seg 0 refers to 32767 of 486", message.c_str());
}

TEST_F(DoomMapPersistenceTest, ReadsTheRecords)
{
    // Arrange: one vertex and one node, little endian
    const unsigned char vertex[] = { 0x40, 0x00, 0xe0, 0xff };
    const unsigned char node[] = { 0x10, 0x00, 0x20, 0x00, 0x00, 0x00, 0x40, 0x00, // partition
                                   0x40, 0x00, 0x00, 0x00, 0x10, 0x00, 0x30, 0x00, // right: top, bottom, left, right
                                   0x40, 0x00, 0x00, 0x00, 0xf0, 0xff, 0x10, 0x00, // left
                                   0x03, 0x00, 0x05, 0x80 };                       // children
    FilePersistenceElement *vertexIn = FilePersistenceElement::ofBytes(vertex, 4);
    FilePersistenceElement *nodeIn = FilePersistenceElement::ofBytes(node, 28);

    // Action
    String problem;
    ArrayList<Vector2Di> vertices;
    ArrayList<DoomBspNode> nodes;
    DoomMapPersistence::importVertices(*vertexIn, 4, &vertices, &problem);
    DoomMapPersistence::importNodes(*nodeIn, 28, &nodes, &problem);
    delete vertexIn;
    delete nodeIn;

    // Assert
    ASSERT_EQ(vertices.size(), 1);
    EXPECT_EQ(vertices.get(0), Vector2Di(64, -32));
    ASSERT_EQ(nodes.size(), 1);
    EXPECT_EQ(nodes.get(0).getPartitionOrigin(), Vector2Di(16, 32));
    EXPECT_EQ(nodes.get(0).getPartitionDirection(), Vector2Di(0, 64));
    EXPECT_EQ(nodes.get(0).getRightBounds(), Bounds2Di(Vector2Di(16, 0), Vector2Di(48, 64)));
    EXPECT_EQ(nodes.get(0).getLeftBounds(), Bounds2Di(Vector2Di(-16, 0), Vector2Di(16, 64)));
    EXPECT_EQ(nodes.get(0).getRightChild(), 3);
    EXPECT_TRUE(DoomBspNode::isLeaf(nodes.get(0).getLeftChild()));
    EXPECT_EQ(DoomBspNode::indexOf(nodes.get(0).getLeftChild()), 5);
}

TEST_F(DoomMapPersistenceTest, ReadsAndWritesTheThingsOfAMap)
{
    // Arrange
    FilePersistenceElement *in = openWad("doom.wad");
    if (in == NULL)
    {
        VITRAL_SKIP(DoomTestWads::notFound("doom.wad").c_str());
    }
    String problem;
    WadDirectory directory;
    ASSERT_TRUE(WadArchivePersistence::importDirectory(*in, &directory, &problem));
    const long marker = directory.findLump("E1M1");
    const WadLump &lump = directory.getLump(marker + DoomMapPersistence::THINGS_LUMP);
    ArrayList<unsigned char> original;
    ASSERT_TRUE(WadArchivePersistence::importLump(*in, lump, &original, &problem));

    // Action
    ArrayList<DoomMapThing> things;
    DoomMapPersistence::importMapThings(*in, directory, marker, &things, &problem);
    in->close();
    delete in;
    ByteArrayOutputStream bytes;
    FilePersistenceElement out(&bytes);
    DoomMapPersistence::exportThings(out, things, &problem);

    // Assert: the first player starts at (1056, -3616), facing +y
    ASSERT_EQ(lump.getSize() / DoomMapPersistence::THING_SIZE, things.size());
    long starts = 0;
    for (long i = 0; i < things.size(); i++)
    {
        if (things.get(i).getThingType() == DoomMapThingType::PLAYER_1_START)
        {
            starts++;
            EXPECT_EQ(1056, things.get(i).getPosition().x());
            EXPECT_EQ(-3616, things.get(i).getPosition().y());
            EXPECT_EQ(90, things.get(i).getAngle());
        }
    }
    EXPECT_EQ(1, starts);
    ASSERT_EQ(original.size(), ((long)(bytes.size())));
    EXPECT_EQ(0, memcmp(&original.get(0), bytes.toByteArray(), original.size()));
}

static ArrayList<unsigned char> wordBytes(const short *words, long count, long extraBytes)
{
    ArrayList<unsigned char> data;
    long i;

    for (i = 0; i < count; i++)
    {
        data.add((unsigned char)(words[i] & 0xFF));
        data.add((unsigned char)((words[i] >> 8) & 0xFF));
    }
    for (i = 0; i < extraBytes; i++)
    {
        data.add(0);
    }
    return data;
}

TEST_F(DoomMapPersistenceTest, given_blockMapLump_when_imported_then_itsHeaderOffsetsAndListsAreItsWords)
{
    // Arrange: 2 x 1 blocks, two lists, the last one without its end, and an odd byte
    const short words[] = { -776, -4872, 2, 1, 6, 10, 0, 0, 1, -1, 0, 1 };
    const long count = 12;
    const ArrayList<unsigned char> data = wordBytes(words, count, 1);
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&data.get(0), (int)data.size());

    // Action
    String problem;
    DoomLineBlockGrid grid;
    const BOOLEAN imported = DoomMapPersistence::importBlockMap(*in, data.size(), &grid, &problem);
    delete in;

    // Assert
    ASSERT_TRUE(imported);
    ASSERT_EQ(grid.getWords().size(), count);
    for (long i = 0; i < count; i++)
    {
        EXPECT_EQ((long)grid.getWords().get(i), (long)words[i]);
    }
    EXPECT_EQ(grid.getOrigin(), Vector2Di(-776, -4872));
    EXPECT_EQ(grid.getListStarts().size(), 2);
}

TEST_F(DoomMapPersistenceTest, given_lumpShorterThanAHeader_when_imported_then_itsWordsAreKept)
{
    // Arrange
    const short words[] = { 5, -1, 7 };
    const ArrayList<unsigned char> data = wordBytes(words, 3, 0);
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&data.get(0), (int)data.size());

    // Action
    String problem;
    DoomLineBlockGrid grid;
    const BOOLEAN imported = DoomMapPersistence::importBlockMap(*in, data.size(), &grid, &problem);
    delete in;

    // Assert
    ASSERT_TRUE(imported);
    EXPECT_FALSE(grid.hasHeader());
    EXPECT_EQ(grid.getWords().size(), 3);
    EXPECT_EQ((long)grid.getWords().get(1), -1);
}

VITRAL_TEST_MAIN()
