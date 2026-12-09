#include <gtest/gtest.h>
#include <cstring>

#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomTextureDefinitionPersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"

/**
The tests of DoomTextureDefinitionPersistence, with their helpers.
*/
class DoomTextureDefinitionPersistenceTest : public ::testing::Test
{
  protected:
    static void addShort(java::ArrayList<unsigned char> &bytes, int value);

    static void addInt(java::ArrayList<unsigned char> &bytes, int value);

    static void addName(java::ArrayList<unsigned char> &bytes, const char *name);

    /**
    A TEXTURE1 of Doom with the texture WALL of 16 x 8 and a patch at (-2, 1),
    the patch of the index of PNAMES
    */
    static java::ArrayList<unsigned char> oneTexture(int patch);

    static java::ArrayList<DoomTextureDefinition> importDefinitions(const java::ArrayList<unsigned char> &bytes,
                                                                    const java::ArrayList<java::String> &patchNames);

    /**
    The definition of the name in TEXTURE1 of a WAD file of the tests; its name is empty when the file is not there
    */
    static DoomTextureDefinition findDefinition(const char *fileName, const char *name);
};

void DoomTextureDefinitionPersistenceTest::addShort(java::ArrayList<unsigned char> &bytes, int value)
{
    bytes.add(static_cast<unsigned char>(value & 0xff));
    bytes.add(static_cast<unsigned char>((value >> 8) & 0xff));
}

void DoomTextureDefinitionPersistenceTest::addInt(java::ArrayList<unsigned char> &bytes, int value)
{
    addShort(bytes, value & 0xffff);
    addShort(bytes, (value >> 16) & 0xffff);
}

void DoomTextureDefinitionPersistenceTest::addName(java::ArrayList<unsigned char> &bytes, const char *name)
{
    for (int i = 0; i < 8; i++)
    {
        bytes.add(static_cast<unsigned char>(i < static_cast<int>(strlen(name)) ? name[i] : 0));
    }
}

java::ArrayList<unsigned char> DoomTextureDefinitionPersistenceTest::oneTexture(int patch)
{
    java::ArrayList<unsigned char> bytes;
    addInt(bytes, 1);
    addInt(bytes, 8);
    addName(bytes, "WALL");
    addInt(bytes, 0);
    addShort(bytes, 16);
    addShort(bytes, 8);
    addInt(bytes, 0);
    addShort(bytes, 1);
    addShort(bytes, -2);
    addShort(bytes, 1);
    addShort(bytes, patch);
    addShort(bytes, 1);
    addShort(bytes, 0);
    return bytes;
}

java::ArrayList<DoomTextureDefinition>
DoomTextureDefinitionPersistenceTest::importDefinitions(const java::ArrayList<unsigned char> &bytes,
                                                         const java::ArrayList<java::String> &patchNames)
{
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), static_cast<int>(bytes.size()));
    try
    {
        const java::ArrayList<DoomTextureDefinition> definitions =
            DoomTextureDefinitionPersistence::importTextureDefinitions(*in, static_cast<int>(bytes.size()), patchNames);
        delete in;
        return definitions;
    }
    catch (...)
    {
        delete in;
        throw;
    }
}

DoomTextureDefinition DoomTextureDefinitionPersistenceTest::findDefinition(const char *fileName, const char *name)
{
    const java::String path = DoomTestWads::pathOf(fileName);
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == nullptr)
    {
        return DoomTextureDefinition();
    }
    const WadDirectory directory = WadArchivePersistence::importDirectory(*in);
    const WadLump &pnames = directory.getLump(directory.findLump("PNAMES"));
    in->seek(pnames.getPosition());
    const java::ArrayList<java::String> names =
        DoomTextureDefinitionPersistence::importPatchNames(*in, pnames.getSize());
    const WadLump &texture1 = directory.getLump(directory.findLump("TEXTURE1"));
    in->seek(texture1.getPosition());
    const java::ArrayList<DoomTextureDefinition> definitions =
        DoomTextureDefinitionPersistence::importTextureDefinitions(*in, texture1.getSize(), names);
    in->close();
    delete in;
    for (int i = 0; i < definitions.size(); i++)
    {
        if (definitions.get(i).getName().equals(name))
        {
            return definitions.get(i);
        }
    }
    return DoomTextureDefinition(java::String("not found"), 0, 0, java::ArrayList<DoomPatchPlacement>());
}

TEST_F(DoomTextureDefinitionPersistenceTest, ReadsTheNamesOfThePatches)
{
    // Arrange
    java::ArrayList<unsigned char> bytes;
    addInt(bytes, 2);
    addName(bytes, "WALL00_1");
    addName(bytes, "DOOR2");
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), static_cast<int>(bytes.size()));

    // Action
    const java::ArrayList<java::String> names =
        DoomTextureDefinitionPersistence::importPatchNames(*in, static_cast<int>(bytes.size()));
    delete in;

    // Assert
    ASSERT_EQ(2, names.size());
    EXPECT_STREQ("WALL00_1", names.get(0).c_str());
    EXPECT_STREQ("DOOR2", names.get(1).c_str());
}

TEST_F(DoomTextureDefinitionPersistenceTest, ReadsATextureAndItsPatches)
{
    // Arrange
    java::ArrayList<java::String> patchNames;
    patchNames.add("FIRST");
    patchNames.add("SECOND");

    // Action
    const java::ArrayList<DoomTextureDefinition> definitions = importDefinitions(oneTexture(1), patchNames);

    // Assert
    ASSERT_EQ(1, definitions.size());
    const DoomTextureDefinition &wall = definitions.get(0);
    EXPECT_STREQ("WALL", wall.getName().c_str());
    EXPECT_EQ(16, wall.getWidth());
    EXPECT_EQ(8, wall.getHeight());
    ASSERT_EQ(1, wall.getPatches().size());
    EXPECT_STREQ("SECOND", wall.getPatches().get(0).getPatchName().c_str());
    EXPECT_EQ(-2, wall.getPatches().get(0).getOriginX());
    EXPECT_EQ(1, wall.getPatches().get(0).getOriginY());
}

TEST_F(DoomTextureDefinitionPersistenceTest, ATextureWhosePatchIsNotInPnamesIsNotRead)
{
    // Arrange
    java::ArrayList<java::String> patchNames;
    patchNames.add("FIRST");

    // Action
    java::String message;
    try
    {
        importDefinitions(oneTexture(5), patchNames);
    }
    catch (const java::IOException &e)
    {
        message = e.getMessage();
    }

    // Assert
    EXPECT_STREQ("DoomTextureDefinitionPersistence: a texture refers to a patch that PNAMES has not", message.c_str());
}

TEST_F(DoomTextureDefinitionPersistenceTest, ReadsATextureOfDoom)
{
    // Arrange and action
    const DoomTextureDefinition doom = findDefinition("doom.wad", "STARTAN3");
    if (doom.getName().isEmpty())
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }

    // Assert
    EXPECT_EQ(128, doom.getWidth());
    EXPECT_EQ(128, doom.getHeight());
    EXPECT_EQ(2, doom.getPatches().size());
}
