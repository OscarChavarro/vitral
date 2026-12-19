#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/String.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"
#include "vsdk/toolkit/io/image/doom/DoomTextureCompositionPersistence.h"
#include "vsdk/toolkit/media/doom/DoomTextureComposition.h"

/**
The tests of DoomTextureCompositionPersistence, over doom.wad, with their
helpers.

C++ counterpart of Java's `DoomTextureCompositionPersistenceTest`. C++ port
note: the readers report their problems (the IOException of the cpp port).
*/
class DoomTextureCompositionPersistenceTest
{
  protected:
    /**
    A wall texture of doom.wad, owned by the caller; NULL with no problem
    when the file is not there, and NULL with the problem when it can not be
    read
    */
    static DoomTextureComposition *importComposition(const char *lump, long texture, String *outProblem);
};

DoomTextureComposition *DoomTextureCompositionPersistenceTest::importComposition(const char *lump, long texture,
                                                                                 String *outProblem)
{
    const String path = DoomTestWads::pathOf("doom.wad");
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    WadDirectory directory;
    DoomTextureComposition *composition = NULL;

    *outProblem = "";
    if ( in == NULL ) {
        return NULL;
    }
    if ( WadArchivePersistence::importDirectory(*in, &directory, outProblem) ) {
        composition = DoomTextureCompositionPersistence::importComposition(*in, directory, lump, texture, outProblem);
    }
    in->close();
    delete in;
    return composition;
}

TEST_F(DoomTextureCompositionPersistenceTest, ReadsATextureWithThePictureOfEachOfItsPatches)
{
    // Action
    String problem;
    DoomTextureComposition *door = importComposition("TEXTURE1", 1, &problem);
    if ( door == NULL && problem.isEmpty() ) {
        VITRAL_SKIP(DoomTestWads::notFound("doom.wad").c_str());
    }

    // Assert: W13_1 is there four times
    ASSERT_TRUE(door != NULL);
    EXPECT_STREQ("BIGDOOR1", door->getDefinition().getName().c_str());
    EXPECT_EQ(1, door->getIndex());
    EXPECT_EQ(128, door->getTexture().getWidth());
    EXPECT_EQ(96, door->getTexture().getHeight());
    EXPECT_EQ(5, door->getPatchCount());
    EXPECT_STREQ("DOOR2_1", door->getPlacement(2).getPatchName().c_str());
    EXPECT_EQ(2, door->getPlacement(2).getPatchIndex());
    EXPECT_EQ(17, door->getPlacement(2).getOriginX());
    EXPECT_EQ(96, door->getPatchPicture(2).getWidth());
    EXPECT_FALSE(door->getPatchPicture(4).isEmpty());
    EXPECT_EQ(door->getPatchPicture(0).getWidth(), door->getPatchPicture(4).getWidth());
    delete door;
}

TEST_F(DoomTextureCompositionPersistenceTest, ATextureThatTheLumpHasNotIsNotRead)
{
    // Action
    String problem;
    DoomTextureComposition *texture = importComposition("TEXTURE1", 125, &problem);
    if ( problem.isEmpty() ) {
        VITRAL_SKIP(DoomTestWads::notFound("doom.wad").c_str());
    }

    // Assert
    EXPECT_TRUE(texture == NULL);
    EXPECT_STREQ("DoomTextureCompositionPersistence: TEXTURE1 has no texture 125", problem.c_str());
}

VITRAL_TEST_MAIN()
