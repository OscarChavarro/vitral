#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/image/doom/DoomColorMapPersistence.h"
#include "vsdk/toolkit/media/doom/DoomColorMaps.h"

/**
The tests of DoomColorMapPersistence, with their helpers.
*/
class DoomColorMapPersistenceTest
{
  protected:
    /**
    A lump of size bytes: the byte i is the map (i / 256) plus the color (i % 256), modulo 256
    */
    static ArrayList<unsigned char> lumpOf(long size);

    static DoomColorMaps *read(const ArrayList<unsigned char> &bytes);
};

ArrayList<unsigned char> DoomColorMapPersistenceTest::lumpOf(long size)
{
    ArrayList<unsigned char> bytes;
    for (long i = 0; i < size; i++)
    {
        bytes.add(((unsigned char)((i / 256 + i % 256) & 0xFF)));
    }
    return bytes;
}

DoomColorMaps *DoomColorMapPersistenceTest::read(const ArrayList<unsigned char> &bytes)
{
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), ((int)(bytes.size())));
    // C++ port note: a reader that fails reports the problem (the IOException of the cpp port)
    String problem;
    DoomColorMaps *maps = DoomColorMapPersistence::importColorMaps(*in, ((long)(bytes.size())), &problem);
    delete in;
    return maps;
}

TEST_F(DoomColorMapPersistenceTest, ReadsTheWholeMaps)
{
    // Arrange: 34 maps, as Doom has, and part of another one
    const ArrayList<unsigned char> bytes = lumpOf(34 * 256 + 100);

    // Action
    DoomColorMaps *maps = read(bytes);

    // Assert
    ASSERT_NE(NULL, maps);
    EXPECT_EQ(34, maps->getCount());
    EXPECT_EQ(7, maps->getIndex(0, 7));
    EXPECT_EQ(40, maps->getIndex(33, 7));
    delete maps;
}

TEST_F(DoomColorMapPersistenceTest, ALumpWithoutAWholeMapIsNotRead)
{
    // Arrange
    const ArrayList<unsigned char> bytes = lumpOf(255);

    // Action
    DoomColorMaps *maps = read(bytes);

    // Assert
    EXPECT_EQ(NULL, maps);
}

VITRAL_TEST_MAIN()
