#include <gtest/gtest.h>

#include "java/io/IOException.h"
#include "java/io/File.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"
#include "vsdk/toolkit/io/image/doom/DoomTextureLumpPersistence.h"
#include "vsdk/toolkit/media/doom/DoomTextureLump.h"

/*
C++ counterpart of Java's `DoomTextureLumpPersistenceTest`, over doom.wad. C++ port note: the textures are deleted
after their checks.
*/
namespace {

/// The texture of a lump of doom.wad, owned by the caller, or null when the file is not there
DoomTextureLump *importTexture(const char *lumpName)
{
    const java::String path = DoomTestWads::pathOf("doom.wad");
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == nullptr)
    {
        return nullptr;
    }
    DoomTextureLump *texture = nullptr;
    try
    {
        const WadDirectory directory = WadArchivePersistence::importDirectory(*in);
        texture = DoomTextureLumpPersistence::importTextureLump(*in, directory, directory.findLump(lumpName));
    }
    catch (...)
    {
        in->close();
        delete in;
        throw;
    }
    in->close();
    delete in;
    return texture;
}

bool hasDoomWad()
{
    return java::File(DoomTestWads::pathOf("doom.wad")).isFile();
}

}

TEST(DoomTextureLumpPersistenceTest, AnAnimatedFlatHasTheFramesOfItsAnimation)
{
    // Arrange and action
    DoomTextureLump *texture = importTexture("NUKAGE2");
    if (texture == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }

    // Assert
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

TEST(DoomTextureLumpPersistenceTest, AnAnimatedPatchHasThePatchesOfTheTexturesOfItsAnimation)
{
    // Arrange and action
    DoomTextureLump *texture = importTexture("WALL57_3");
    if (texture == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }

    // Assert: SLADRIP1, 2 and 3 are made of WALL57_2, 3 and 4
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

TEST(DoomTextureLumpPersistenceTest, AStillFlatHasOnlyItself)
{
    // Arrange and action
    DoomTextureLump *texture = importTexture("FLOOR4_8");
    if (texture == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }

    // Assert
    EXPECT_FALSE(texture->isAnimated());
    EXPECT_EQ(1, texture->getFrameCount());
    EXPECT_STREQ("FLOOR4_8", texture->getFrameName(0).c_str());
    delete texture;
}

TEST(DoomTextureLumpPersistenceTest, ALumpThatIsNotATextureIsRefused)
{
    // Arrange
    if (!hasDoomWad())
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }

    // Action and assert
    bool refused = false;
    try
    {
        delete importTexture("PLAYPAL");
    }
    catch (const java::IOException &)
    {
        refused = true;
    }
    EXPECT_TRUE(refused);
}
