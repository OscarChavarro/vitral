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

TEST_F(DoomTextureLumpPersistenceTest, APictureOfTheHudHasOnlyItselfAndItsOffsets)
{
    // Arrange and action: the face of the player with all the health, looking ahead
    String problem;
    DoomTextureLump *texture = importTexture("STFST01", &problem);
    if ( texture == NULL && problem.isEmpty() ) {
        VITRAL_SKIP(DoomTestWads::notFound("doom.wad").c_str());
    }

    // Assert
    ASSERT_TRUE(texture != NULL);
    EXPECT_EQ(DoomTextureLump::HUD, texture->getKind());
    EXPECT_FALSE(texture->isAnimated());
    EXPECT_EQ(1, texture->getFrameCount());
    EXPECT_STREQ("STFST01", texture->getFrameName(0).c_str());
    EXPECT_EQ(24, texture->getWidth());
    EXPECT_EQ(29, texture->getHeight());
    EXPECT_EQ(-5, texture->getPicture().getLeftOffset());
    EXPECT_EQ(-2, texture->getPicture().getTopOffset());
    delete texture;
}

TEST_F(DoomTextureLumpPersistenceTest, ASpriteHasTheFramesOfItsSpriteSeenFromItsAngle)
{
    // Arrange and action
    String problem;
    DoomTextureLump *sprite = importTexture("TROOA2A8", &problem);
    DoomTextureLump *death = importTexture("TROOI0", &problem);
    if ( sprite == NULL && problem.isEmpty() ) {
        VITRAL_SKIP(DoomTestWads::notFound("doom.wad").c_str());
    }

    // Assert: the frames A to H from the angle 2 and I to U, of every angle; I0 is seen from the front
    ASSERT_TRUE(sprite != NULL && death != NULL);
    EXPECT_EQ(DoomTextureLump::SPRITE, sprite->getKind());
    EXPECT_TRUE(sprite->isAnimated());
    EXPECT_STREQ("TROO", sprite->getAnimationName().c_str());
    EXPECT_EQ(2, sprite->getAngle());
    ASSERT_EQ(21, sprite->getFrameCount());
    EXPECT_EQ(0, sprite->getOwnFrame());
    EXPECT_STREQ("TROOB2B8", sprite->getFrameName(1).c_str());
    EXPECT_STREQ("TROOI0", sprite->getFrameName(8).c_str());
    EXPECT_STREQ("U", sprite->getFrameLetter(20).c_str());
    EXPECT_EQ(40, sprite->getWidth());
    EXPECT_EQ(55, sprite->getHeight());
    EXPECT_EQ(17, sprite->getPicture().getLeftOffset());
    EXPECT_EQ(50, sprite->getPicture().getTopOffset());
    EXPECT_EQ(1564, sprite->getByteSize());
    EXPECT_EQ(1, death->getAngle());
    EXPECT_EQ(8, death->getOwnFrame());
    EXPECT_STREQ("TROOA1", death->getFrameName(0).c_str());
    delete sprite;
    delete death;
}

TEST_F(DoomTextureLumpPersistenceTest, ASpriteFromTheSecondAngleOfANameHasItsPictureMirrored)
{
    // Arrange and action: SARGE8, whose frames A to D are the second pictures of SARGA2A8 to SARGD2D8
    String problem;
    DoomTextureLump *sprite = importTexture("SARGE8", &problem);
    DoomTextureLump *front = importTexture("SARGA2A8", &problem);
    if ( sprite == NULL && problem.isEmpty() ) {
        VITRAL_SKIP(DoomTestWads::notFound("doom.wad").c_str());
    }

    // Assert: the picture of 59 texels with its origin at 29 is mirrored with its origin at 59 - 29
    ASSERT_TRUE(sprite != NULL && front != NULL);
    EXPECT_EQ(8, sprite->getAngle());
    ASSERT_EQ(14, sprite->getFrameCount());
    EXPECT_EQ(4, sprite->getOwnFrame());
    EXPECT_STREQ("SARGA2A8", sprite->getFrameName(0).c_str());
    EXPECT_STREQ("A", sprite->getFrameLetter(0).c_str());
    EXPECT_TRUE(sprite->isFrameMirrored(0));
    EXPECT_FALSE(sprite->isFrameMirrored(4));
    EXPECT_EQ(30, sprite->getFrame(0).getLeftOffset());
    const int y = (int)(front->getHeight() / 2);
    int x;
    for ( x = 0; x < front->getWidth(); x++ ) {
        EXPECT_EQ(front->getPicture().isOpaque(x, y), sprite->getFrame(0).isOpaque(front->getWidth() - 1 - x, y));
    }
    delete sprite;
    delete front;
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
