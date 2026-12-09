#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/geometry/doom/DoomMapPersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomMapMediaPersistence.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"

/**
The tests of DoomMapMediaPersistence, with their helpers.
*/
class DoomMapMediaPersistenceTest : public ::testing::Test
{
  protected:
    /**
    The media of a map of a WAD file of the tests, or null when the file is not there
    */
    static DoomMapMedia *importMedia(const char *fileName, const char *mapName, const DoomSkyBackground &sky);

    /**
    The count of names whose picture is empty
    */
    static int countEmpty(const DoomMapMedia &media, bool textures);
};

DoomMapMedia *DoomMapMediaPersistenceTest::importMedia(const char *fileName, const char *mapName,
                                                        const DoomSkyBackground &sky)
{
    const java::String path = DoomTestWads::pathOf(fileName);
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == nullptr)
    {
        return nullptr;
    }
    const WadDirectory directory = WadArchivePersistence::importDirectory(*in);
    const DoomMap map = DoomMapPersistence::importMap(*in, directory, directory.findLump(mapName), sky);
    DoomMapMedia *media = DoomMapMediaPersistence::importMedia(*in, directory, map);
    in->close();
    delete in;
    return media;
}

int DoomMapMediaPersistenceTest::countEmpty(const DoomMapMedia &media, bool textures)
{
    const java::ArrayList<java::String> &names = textures ? media.getTextureNames() : media.getFlatNames();
    int count = 0;
    for (int i = 0; i < names.size(); i++)
    {
        if ((textures ? media.getTexture(names.get(i)) : media.getFlat(names.get(i))).isEmpty())
        {
            count++;
        }
    }
    return count;
}

TEST_F(DoomMapMediaPersistenceTest, ReadsTheTexturesTheFlatsAndTheSkyOfAMap)
{
    // Arrange and action
    DoomMapMedia *media = importMedia("doom.wad", "E1M1", DoomSkyBackground("F_SKY1", "SKY1"));
    if (media == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }

    // Assert: every texture and flat is there, without the flat of the sky;
    // the bars of BRNBIGL show what is behind them; names are found without case
    EXPECT_EQ(34, media->getTextureNames().size());
    EXPECT_EQ(0, countEmpty(*media, true));
    EXPECT_EQ(0, countEmpty(*media, false));
    EXPECT_TRUE(media->getFlat("F_SKY1").isEmpty());
    EXPECT_EQ(64, media->getFlat("nukage3").getWidth());
    EXPECT_EQ(128, media->getTexture("STARTAN3").getWidth());
    EXPECT_FALSE(media->getTexture("STARTAN3").hasTransparency());
    EXPECT_TRUE(media->getTexture("BRNBIGL").hasTransparency());
    EXPECT_TRUE(media->getTexture("-").isEmpty());
    EXPECT_EQ(256, media->getSky().getWidth());
    EXPECT_EQ(128, media->getSky().getHeight());
    EXPECT_EQ(256, media->getPalette().size());
    delete media;
}
