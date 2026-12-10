#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/image/doom/DoomPicturePersistence.h"

/**
The tests of DoomPicturePersistence, with their helpers.
*/
class DoomPicturePersistenceTest
{
  protected:
    /**
    The picture of the bytes
    */
    static DoomPicture importPicture(const ArrayList<unsigned char> &bytes, String *outProblem);

    static void addShort(ArrayList<unsigned char> &bytes, long value);

    static void addInt(ArrayList<unsigned char> &bytes, long value);

    static void addBytes(ArrayList<unsigned char> &bytes, const long *values, long count);
};

/**
C++ port note: the problem of the reader (the IOException of the cpp port)
goes to outProblem
*/
DoomPicture DoomPicturePersistenceTest::importPicture(const ArrayList<unsigned char> &bytes, String *outProblem)
{
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), ((int)(bytes.size())));
    DoomPicture picture;
    DoomPicturePersistence::importPicture(*in, ((long)(bytes.size())), &picture, outProblem);
    delete in;
    return picture;
}

void DoomPicturePersistenceTest::addShort(ArrayList<unsigned char> &bytes, long value)
{
    bytes.add(((unsigned char)(value & 0xff)));
    bytes.add(((unsigned char)((value >> 8) & 0xff)));
}

void DoomPicturePersistenceTest::addInt(ArrayList<unsigned char> &bytes, long value)
{
    addShort(bytes, value & 0xffff);
    addShort(bytes, (value >> 16) & 0xffff);
}

void DoomPicturePersistenceTest::addBytes(ArrayList<unsigned char> &bytes, const long *values, long count)
{
    for (long i = 0; i < count; i++)
    {
        bytes.add(((unsigned char)(values[i])));
    }
}

TEST_F(DoomPicturePersistenceTest, ReadsAPictureByColumnsOfPosts)
{
    // Arrange: 3 x 4 texels, offsets (1, 2); the column 0 has a post of 2
    // texels at the row 1, the column 1 none, the column 2 a texel at the
    // rows 0 and 3
    ArrayList<unsigned char> bytes;
    addShort(bytes, 3);
    addShort(bytes, 4);
    addShort(bytes, 1);
    addShort(bytes, 2);
    addInt(bytes, 20);
    addInt(bytes, 27);
    addInt(bytes, 28);
    const long columns[] = { 1, 2, 0, 5, 6, 0, 255, 255, 0, 1, 0, 7, 0, 3, 1, 0, 8, 0, 255 };
    addBytes(bytes, columns, 19);

    // Action
    String problem;
    const DoomPicture picture = importPicture(bytes, &problem);

    // Assert
    EXPECT_EQ(3, picture.getWidth());
    EXPECT_EQ(4, picture.getHeight());
    EXPECT_EQ(1, picture.getLeftOffset());
    EXPECT_EQ(2, picture.getTopOffset());
    EXPECT_FALSE(picture.isOpaque(0, 0));
    EXPECT_EQ(5, picture.getIndex(0, 1));
    EXPECT_EQ(6, picture.getIndex(0, 2));
    EXPECT_FALSE(picture.isOpaque(0, 3));
    for (long y = 0; y < 4; y++)
    {
        EXPECT_FALSE(picture.isOpaque(1, y));
    }
    EXPECT_EQ(7, picture.getIndex(2, 0));
    EXPECT_FALSE(picture.isOpaque(2, 1));
    EXPECT_EQ(8, picture.getIndex(2, 3));
}

TEST_F(DoomPicturePersistenceTest, APictureWithoutWidthIsNotRead)
{
    // Arrange
    ArrayList<unsigned char> bytes;
    for (long i = 0; i < 4; i++)
    {
        addShort(bytes, 0);
    }

    // Action
    String message;
    importPicture(bytes, &message);

    // Assert
    EXPECT_STREQ("DoomPicturePersistence: the size of the picture is not valid", message.c_str());
}

TEST_F(DoomPicturePersistenceTest, APostPastTheEndOfTheLumpIsNotRead)
{
    // Arrange: a column whose post is longer than the lump
    ArrayList<unsigned char> bytes;
    addShort(bytes, 1);
    addShort(bytes, 8);
    addShort(bytes, 0);
    addShort(bytes, 0);
    addInt(bytes, 12);
    const long column[] = { 0, 8, 0, 1, 2 };
    addBytes(bytes, column, 5);

    // Action
    String message;
    importPicture(bytes, &message);

    // Assert
    EXPECT_STREQ("DoomPicturePersistence: read past the end of the lump", message.c_str());
}

TEST_F(DoomPicturePersistenceTest, ReadsAFlatByRowsOf64Texels)
{
    // Arrange
    ArrayList<unsigned char> bytes;
    for (long i = 0; i < 64 * 64; i++)
    {
        bytes.add(((unsigned char)(i / 64)));
    }
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), ((int)(bytes.size())));

    // Action
    String problem;
    DoomPicture flat;
    DoomPicturePersistence::importFlat(*in, ((long)(bytes.size())), &flat, &problem);
    delete in;

    // Assert
    EXPECT_EQ(64, flat.getWidth());
    EXPECT_EQ(64, flat.getHeight());
    EXPECT_EQ(0, flat.getIndex(63, 0));
    EXPECT_EQ(17, flat.getIndex(5, 17));
    EXPECT_FALSE(flat.hasTransparency());
}

VITRAL_TEST_MAIN()
