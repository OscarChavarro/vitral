#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/geometry/doom/DoomMapPersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomMapMediaPersistence.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"

/**
The tests of DoomMapMediaPersistence, with their helpers.
*/
class DoomMapMediaPersistenceTest
{
  protected:
    /**
    The media of a map of a WAD file of the tests, or null when the file is not there
    */
    static DoomMapMedia *importMedia(const char *fileName, const char *mapName, const DoomSkyBackground &sky);

    /**
    The count of names whose picture is empty
    */
    static long countEmpty(const DoomMapMedia &media, BOOLEAN textures);
};

DoomMapMedia *DoomMapMediaPersistenceTest::importMedia(const char *fileName, const char *mapName,
                                                        const DoomSkyBackground &sky)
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
    DoomMap map;
    DoomMapMedia *media = NULL;
    if (WadArchivePersistence::importDirectory(*in, &directory, &problem) &&
        DoomMapPersistence::importMap(*in, directory, directory.findLump(mapName), sky, &map, &problem))
    {
        media = DoomMapMediaPersistence::importMedia(*in, directory, map, &problem);
    }
    in->close();
    delete in;
    return media;
}

long DoomMapMediaPersistenceTest::countEmpty(const DoomMapMedia &media, BOOLEAN textures)
{
    const ArrayList<String> &names = textures ? media.getTextureNames() : media.getFlatNames();
    long count = 0;
    for (long i = 0; i < names.size(); i++)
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
    if (media == NULL)
    {
        VITRAL_SKIP(DoomTestWads::notFound("doom.wad").c_str());
    }

    // Assert: every texture and flat is there, without the flat of the sky;
    // the bars of BRNBIGL show what is behind them; names are found without case
    EXPECT_EQ(34, media->getTextureNames().size());
    EXPECT_EQ(0, countEmpty(*media, TRUE));
    EXPECT_EQ(0, countEmpty(*media, FALSE));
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

TEST_F(DoomMapMediaPersistenceTest, ReadsAllTheFramesOfTheAnimationsOfAMap)
{
    // Arrange and action: E1M1 names only NUKAGE3, and E1M2 only SLADRIP2
    DoomMapMedia *first = importMedia("doom.wad", "E1M1", DoomSkyBackground("F_SKY1", "SKY1"));
    DoomMapMedia *second = importMedia("doom.wad", "E1M2", DoomSkyBackground("F_SKY1", "SKY1"));
    if (first == NULL || second == NULL)
    {
        delete first;
        delete second;
        VITRAL_SKIP(DoomTestWads::notFound("doom.wad").c_str());
    }

    // Assert
    EXPECT_EQ(1, first->getAnimations().size());
    const DoomPictureAnimation *nukage = first->findAnimation("NUKAGE3", TRUE);
    const DoomPictureAnimation *drips = second->findAnimation("SLADRIP2", FALSE);
    ASSERT_TRUE(nukage != NULL);
    ASSERT_TRUE(drips != NULL);
    EXPECT_EQ(3, nukage->getNames().size());
    EXPECT_STREQ("NUKAGE1", nukage->getNameAt("NUKAGE3", 8).c_str());
    EXPECT_FALSE(first->getFlat("NUKAGE1").isEmpty());
    EXPECT_FALSE(first->getFlat("NUKAGE2").isEmpty());
    EXPECT_TRUE(first->findAnimation("NUKAGE3", FALSE) == NULL);
    EXPECT_TRUE(first->findAnimation("STARTAN3", FALSE) == NULL);
    EXPECT_STREQ("SLADRIP3", drips->getNameAt("SLADRIP2", 8).c_str());
    EXPECT_FALSE(second->getTexture("SLADRIP1").isEmpty());
    delete first;
    delete second;
}

VITRAL_TEST_MAIN()
