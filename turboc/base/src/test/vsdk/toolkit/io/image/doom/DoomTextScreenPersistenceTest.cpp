#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/image/doom/DoomTextScreenPersistence.h"
#include "vsdk/toolkit/media/doom/DoomTextScreen.h"

/**
The tests of DoomTextScreenPersistence, with their helpers.
*/
class DoomTextScreenPersistenceTest
{
  protected:
    /**
    A lump of size bytes, all spaces with a white character on black, but the cell of the column x and the row y
    */
    static ArrayList<unsigned char> lumpOf(long size, long x, long y, long character, long attribute);

    static DoomTextScreen *read(const ArrayList<unsigned char> &bytes);
};

ArrayList<unsigned char> DoomTextScreenPersistenceTest::lumpOf(long size, long x, long y, long character,
                                                                      long attribute)
{
    ArrayList<unsigned char> bytes;
    for (long i = 0; i < size; i++)
    {
        bytes.add(((unsigned char)(i % 2 == 0 ? ' ' : 0x07)));
    }
    const long cell = 2 * (y * DoomTextScreen::WIDTH + x);
    if (cell + 1 < size)
    {
        bytes.get(cell) = ((unsigned char)(character));
        bytes.get(cell + 1) = ((unsigned char)(attribute));
    }
    return bytes;
}

DoomTextScreen *DoomTextScreenPersistenceTest::read(const ArrayList<unsigned char> &bytes)
{
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), ((int)(bytes.size())));
    // C++ port note: a reader that fails reports the problem (the IOException of the cpp port)
    String problem;
    DoomTextScreen *screen = DoomTextScreenPersistence::importTextScreen(*in, ((long)(bytes.size())), &problem);
    delete in;
    return screen;
}

TEST_F(DoomTextScreenPersistenceTest, ReadsTheCharacterAndTheColorsOfEachCell)
{
    // Arrange: a blinking yellow 'D' on blue at the column 79 of the row 24
    const ArrayList<unsigned char> bytes = lumpOf(DoomTextScreenPersistence::SIZE, 79, 24, 'D', 0x9E);

    // Action
    DoomTextScreen *screen = read(bytes);

    // Assert
    ASSERT_NE(NULL, screen);
    EXPECT_EQ('D', screen->getCharacter(79, 24));
    EXPECT_EQ(0x0E, screen->getForeground(79, 24));
    EXPECT_EQ(1, screen->getBackground(79, 24));
    EXPECT_TRUE(screen->isBlinking(79, 24));
    EXPECT_EQ(' ', screen->getCharacter(0, 0));
    EXPECT_FALSE(screen->isBlinking(0, 0));
    delete screen;
}

TEST_F(DoomTextScreenPersistenceTest, ALumpShorterThanAScreenIsNotRead)
{
    // Arrange
    const ArrayList<unsigned char> bytes = lumpOf(DoomTextScreenPersistence::SIZE - 1, 0, 0, ' ', 0x07);

    // Action
    DoomTextScreen *screen = read(bytes);

    // Assert
    EXPECT_EQ(NULL, screen);
}

VITRAL_TEST_MAIN()
