#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/String.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"
#include "vsdk/toolkit/io/image/doom/DoomTextureLumpPersistence.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"
#include "vsdk/toolkit/media/doom/DoomTextureLump.h"

/**
The tests of DoomTextureLumpPersistence, over doom.wad, with their helpers.

C++ counterpart of Java's `DoomTextureLumpPersistenceTest`. C++ port note:
the readers report their problems (the IOException of the cpp port).
*/
class DoomTextureLumpPersistenceTest
{
  protected:
    /**
    The texture of a lump of doom.wad, owned by the caller; NULL with no
    problem when the file is not there, and NULL with the problem when it can
    not be read
    */
    static DoomTextureLump *importTexture(const char *lumpName, String *outProblem);

    static BOOLEAN isThere();
};

DoomTextureLump *DoomTextureLumpPersistenceTest::importTexture(const char *lumpName, String *outProblem)
{
    const String path = DoomTestWads::pathOf("doom.wad");
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    WadDirectory directory;
    DoomTextureLump *texture = NULL;

    *outProblem = "";
    if ( in == NULL ) {
        return NULL;
    }
    if ( WadArchivePersistence::importDirectory(*in, &directory, outProblem) ) {
        texture = DoomTextureLumpPersistence::importTextureLump(*in, directory, directory.findLump(lumpName),
                                                                outProblem);
    }
    in->close();
    delete in;
    return texture;
}

BOOLEAN DoomTextureLumpPersistenceTest::isThere()
{
    const String path = DoomTestWads::pathOf("doom.wad");
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);

    if ( in == NULL ) {
        return FALSE;
    }
    in->close();
    delete in;
    return TRUE;
}

TEST_F(DoomTextureLumpPersistenceTest, AnAnimatedFlatHasTheFramesOfItsAnimation)
{
    // Arrange and action
    String problem;
    DoomTextureLump *texture = importTexture("NUKAGE2", &problem);
    if ( texture == NULL && problem.isEmpty() ) {
        VITRAL_SKIP(DoomTestWads::notFound("doom.wad").c_str());
    }

    // Assert
    ASSERT_TRUE(texture != NULL);
    EXPECT_EQ(DoomTextureLump::FLAT, texture->getKind());
    EXPECT_TRUE(texture->isAnimated());
    EXPECT_STREQ("NUKAGE", texture->getAnimationName().c_str());
    EXPECT_EQ(3, texture->getFrameCount());
    EXPECT_EQ(1, texture->getOwnFrame());
    EXPECT_STREQ("NUKAGE3", texture->getFrameName(2).c_str());
    EXPECT_EQ(64, texture->getWidth());
    EXPECT_EQ(64, texture->getHeight());
    EXPECT_EQ(4096, texture->getByteSize());
    delete texture;
}

TEST_F(DoomTextureLumpPersistenceTest, AnAnimatedPatchHasThePatchesOfTheTexturesOfItsAnimation)
{
    // Arrange and action
    String problem;
    DoomTextureLump *texture = importTexture("WALL57_3", &problem);
    if ( texture == NULL && problem.isEmpty() ) {
        VITRAL_SKIP(DoomTestWads::notFound("doom.wad").c_str());
    }

    // Assert: SLADRIP1, 2 and 3 are made of WALL57_2, 3 and 4
    ASSERT_TRUE(texture != NULL);
    EXPECT_EQ(DoomTextureLump::WALL_PATCH, texture->getKind());
    EXPECT_TRUE(texture->isAnimated());
    EXPECT_STREQ("SLADRIP", texture->getAnimationName().c_str());
    EXPECT_EQ(3, texture->getFrameCount());
    EXPECT_EQ(1, texture->getOwnFrame());
    EXPECT_STREQ("SLADRIP2", texture->getFrameTexture(1).c_str());
    EXPECT_STREQ("WALL57_2", texture->getFrameName(0).c_str());
    EXPECT_STREQ("WALL57_4", texture->getFrameName(2).c_str());
    EXPECT_FALSE(texture->getFrame(2).isEmpty());
    delete texture;
}

TEST_F(DoomTextureLumpPersistenceTest, AStillFlatHasOnlyItself)
{
    // Arrange and action
    String problem;
    DoomTextureLump *texture = importTexture("FLOOR4_8", &problem);
    if ( texture == NULL && problem.isEmpty() ) {
        VITRAL_SKIP(DoomTestWads::notFound("doom.wad").c_str());
    }

    // Assert
    ASSERT_TRUE(texture != NULL);
    EXPECT_FALSE(texture->isAnimated());
    EXPECT_EQ(1, texture->getFrameCount());
    EXPECT_STREQ("FLOOR4_8", texture->getFrameName(0).c_str());
    delete texture;
}

TEST_F(DoomTextureLumpPersistenceTest, ALumpThatIsNotATextureIsRefused)
{
    // Arrange
    String problem;
    if ( !isThere() ) {
        VITRAL_SKIP(DoomTestWads::notFound("doom.wad").c_str());
    }

    // Action
    DoomTextureLump *texture = importTexture("PLAYPAL", &problem);

    // Assert
    EXPECT_TRUE(texture == NULL);
    EXPECT_FALSE(problem.isEmpty());
    delete texture;
}

VITRAL_TEST_MAIN()
