#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomSpriteFramesPersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"

/**
The tests of DoomSpriteFramesPersistence, with their helpers.
*/
class DoomSpriteFramesPersistenceTest
{
  protected:
    /**
    The frames of the sprites of a WAD file of the tests, or null when the file is not there
    */
    static DoomSpriteFrames *importFrames(const char *fileName, const ArrayList<String> &sprites);
};

DoomSpriteFrames *DoomSpriteFramesPersistenceTest::importFrames(const char *fileName,
                                                                 const ArrayList<String> &sprites)
{
    const String path = DoomTestWads::pathOf(fileName);
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == NULL)
    {
        return NULL;
    }
    // C++ port note: the readers report their problems (the IOException of the cpp port)
    String problem;
    WadDirectory directory;
    DoomSpriteFrames *frames = NULL;
    if (WadArchivePersistence::importDirectory(*in, &directory, &problem))
    {
        frames = DoomSpriteFramesPersistence::importSpriteFrames(*in, directory, sprites, &problem);
    }
    in->close();
    delete in;
    return frames;
}

TEST_F(DoomSpriteFramesPersistenceTest, ReadsTheFramesOfTheSpritesOfTheWeapons)
{
    // Arrange
    ArrayList<String> sprites;
    sprites.add(String("PISG"));
    sprites.add(String("PISF"));
    sprites.add(String("SHT2"));

    // Action
    DoomSpriteFrames *frames = importFrames("doom.wad", sprites);
    if (frames == NULL)
    {
        VITRAL_SKIP(DoomTestWads::notFound("doom.wad").c_str());
    }

    // Assert: the 5 frames of the pistol and its flash, and no super shotgun in Doom; found without case; the
    // weapons hang under their position (a negative top offset)
    EXPECT_EQ(6, frames->getCount());
    const long ready = frames->find(String("pisga0"));
    ASSERT_GE(ready, 0);
    EXPECT_FALSE(frames->getPicture(ready).isEmpty());
    EXPECT_LT(frames->getPicture(ready).getTopOffset(), 0);
    EXPECT_GE(frames->find(String("PISFA0")), 0);
    EXPECT_LT(frames->find(String("SHT2A0")), 0);
    delete frames;
}

VITRAL_TEST_MAIN()
