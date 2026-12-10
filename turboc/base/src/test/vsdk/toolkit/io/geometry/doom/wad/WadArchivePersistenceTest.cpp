#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include <string.h>

#include "java/io/ByteArrayOutputStream.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"

/**
The tests of WadArchivePersistence, with their helpers.
*/
class WadArchivePersistenceTest
{
  protected:
    /**
    A WAD of two lumps: the header, the bytes of the lumps and the directory
    */
    static ByteArrayOutputStream *writeSmallWad();

    /**
    The header and the directory of a WAD file of the tests, written as they were
    */
    static void expectTheDirectoryWrittenAsItWas(const char *fileName);
};

ByteArrayOutputStream *WadArchivePersistenceTest::writeSmallWad()
{
    ArrayList<WadLump> lumps;
    lumps.add(WadLump("FIRST", WadArchivePersistence::HEADER_SIZE, 3));
    lumps.add(WadLump("SECOND", WadArchivePersistence::HEADER_SIZE + 3, 0));
    const WadDirectory directory("PWAD", lumps);
    const unsigned char data[] = { 7, 8, 9 };
    ByteArrayOutputStream *bytes = new ByteArrayOutputStream();
    FilePersistenceElement out(bytes);
    String problem;
    WadArchivePersistence::exportHeader(out, directory, WadArchivePersistence::HEADER_SIZE + 3, &problem);
    out.writeBytes(data, 0, 3);
    WadArchivePersistence::exportDirectory(out, directory, &problem);
    return bytes;
}

TEST_F(WadArchivePersistenceTest, ReadsWhatItWrites)
{
    // Arrange
    ByteArrayOutputStream *bytes = writeSmallWad();
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(bytes->toByteArray(), (int)bytes->size());
    String problem;
    WadDirectory directory;
    ArrayList<unsigned char> first;
    ArrayList<unsigned char> second;

    // Action
    const BOOLEAN read = WadArchivePersistence::importDirectory(*in, &directory, &problem) &&
                         WadArchivePersistence::importLump(*in, directory.getLump(0), &first, &problem) &&
                         WadArchivePersistence::importLump(*in, directory.getLump(1), &second, &problem);
    delete in;

    // Assert
    ASSERT_TRUE(read);
    EXPECT_EQ(WadArchivePersistence::HEADER_SIZE + 3 + 2 * WadArchivePersistence::ENTRY_SIZE, bytes->size());
    EXPECT_TRUE(directory.getIdentification().equals("PWAD"));
    ASSERT_EQ(2, directory.getLumpCount());
    EXPECT_TRUE(directory.getLump(1).getName().equals("SECOND"));
    EXPECT_EQ(1, directory.findLump("second"));
    EXPECT_EQ(-1, directory.findLump("THIRD"));
    ASSERT_EQ(3, first.size());
    EXPECT_EQ(9, first.get(2));
    EXPECT_EQ(0, second.size());
    delete bytes;
}

TEST_F(WadArchivePersistenceTest, AShortFileIsNotAWad)
{
    const unsigned char bytes[] = { 'I', 'W', 'A', 'D', 1, 0 };
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(bytes, 6);
    String problem;
    WadDirectory directory;

    // C++ port note: the IOException of the cpp port is the problem reported
    EXPECT_FALSE(WadArchivePersistence::importDirectory(*in, &directory, &problem));
    EXPECT_FALSE(problem.isEmpty());
    delete in;
}

void WadArchivePersistenceTest::expectTheDirectoryWrittenAsItWas(const char *fileName)
{
    // Arrange
    const String path = DoomTestWads::pathOf(fileName);
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == NULL)
    {
        VITRAL_SKIP(DoomTestWads::notFound(fileName).c_str());
    }
    String problem;
    WadDirectory directory;
    ArrayList<unsigned char> header;
    ArrayList<unsigned char> entries;
    ASSERT_TRUE(WadArchivePersistence::importDirectory(*in, &directory, &problem));
    ASSERT_TRUE(WadArchivePersistence::importLump(*in, WadLump("", 0, WadArchivePersistence::HEADER_SIZE), &header,
                                                  &problem));
    const long directoryPosition = ((long)header.get(8)) | (((long)header.get(9)) << 8) |
                                   (((long)header.get(10)) << 16) | (((long)header.get(11)) << 24);
    ASSERT_TRUE(WadArchivePersistence::importLump(
        *in, WadLump("", directoryPosition, directory.getLumpCount() * WadArchivePersistence::ENTRY_SIZE), &entries,
        &problem));
    in->close();
    delete in;

    // Action
    ByteArrayOutputStream bytes;
    FilePersistenceElement out(&bytes);
    WadArchivePersistence::exportHeader(out, directory, directoryPosition, &problem);
    WadArchivePersistence::exportDirectory(out, directory, &problem);

    // Assert
    EXPECT_TRUE(directory.getIdentification().equals("IWAD"));
    EXPECT_GE(directory.findLump("E1M1"), 0);
    ASSERT_EQ(header.size() + entries.size(), bytes.size());
    EXPECT_EQ(0, memcmp(bytes.toByteArray(), &header.get(0), header.size()));
    EXPECT_EQ(0, memcmp(bytes.toByteArray() + header.size(), &entries.get(0), entries.size()));
}
TEST_F(WadArchivePersistenceTest, WritesTheDirectoryOfDoomAsItWas)
{
    expectTheDirectoryWrittenAsItWas("doom.wad");
}

TEST_F(WadArchivePersistenceTest, WritesTheDirectoryOfTheSharewareWadAsItWas)
{
    expectTheDirectoryWrittenAsItWas("doomShareware.wad");
}

VITRAL_TEST_MAIN()
