#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include <string.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomTextureDefinitionPersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"

/**
The tests of DoomTextureDefinitionPersistence, with their helpers.
*/
class DoomTextureDefinitionPersistenceTest
{
  protected:
    static void addShort(ArrayList<unsigned char> &bytes, long value);

    static void addInt(ArrayList<unsigned char> &bytes, long value);

    static void addName(ArrayList<unsigned char> &bytes, const char *name);

    /**
    A TEXTURE1 of Doom with the texture WALL of 16 x 8 and a patch at (-2, 1),
    the patch of the index of PNAMES
    */
    static ArrayList<unsigned char> oneTexture(long patch);

    static ArrayList<DoomTextureDefinition> importDefinitions(const ArrayList<unsigned char> &bytes, String *outProblem,
                                                                    const ArrayList<String> &patchNames);

    /**
    The definition of the name in TEXTURE1 of a WAD file of the tests; its name is empty when the file is not there
    */
    static DoomTextureDefinition findDefinition(const char *fileName, const char *name);
};

void DoomTextureDefinitionPersistenceTest::addShort(ArrayList<unsigned char> &bytes, long value)
{
    bytes.add(((unsigned char)(value & 0xff)));
    bytes.add(((unsigned char)((value >> 8) & 0xff)));
}

void DoomTextureDefinitionPersistenceTest::addInt(ArrayList<unsigned char> &bytes, long value)
{
    addShort(bytes, value & 0xffff);
    addShort(bytes, (value >> 16) & 0xffff);
}

void DoomTextureDefinitionPersistenceTest::addName(ArrayList<unsigned char> &bytes, const char *name)
{
    for (long i = 0; i < 8; i++)
    {
        bytes.add(((unsigned char)(i < ((long)(strlen(name))) ? name[i] : 0)));
    }
}

ArrayList<unsigned char> DoomTextureDefinitionPersistenceTest::oneTexture(long patch)
{
    ArrayList<unsigned char> bytes;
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

ArrayList<DoomTextureDefinition>
DoomTextureDefinitionPersistenceTest::importDefinitions(const ArrayList<unsigned char> &bytes, String *outProblem,
                                                         const ArrayList<String> &patchNames)
{
    // C++ port note: the problem of the reader (the IOException of the cpp
    // port) goes to outProblem
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), ((int)(bytes.size())));
    ArrayList<DoomTextureDefinition> definitions;
    DoomTextureDefinitionPersistence::importTextureDefinitions(*in, ((long)(bytes.size())), patchNames, &definitions,
                                                               outProblem);
    delete in;
    return definitions;
}

DoomTextureDefinition DoomTextureDefinitionPersistenceTest::findDefinition(const char *fileName, const char *name)
{
    const String path = DoomTestWads::pathOf(fileName);
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == NULL)
    {
        return DoomTextureDefinition();
    }
    String problem;
    WadDirectory directory;
    ArrayList<String> names;
    ArrayList<DoomTextureDefinition> definitions;
    if (WadArchivePersistence::importDirectory(*in, &directory, &problem))
    {
        const WadLump &pnames = directory.getLump(directory.findLump("PNAMES"));
        in->seek(pnames.getPosition());
        DoomTextureDefinitionPersistence::importPatchNames(*in, pnames.getSize(), &names, &problem);
        const WadLump &texture1 = directory.getLump(directory.findLump("TEXTURE1"));
        in->seek(texture1.getPosition());
        DoomTextureDefinitionPersistence::importTextureDefinitions(*in, texture1.getSize(), names, &definitions,
                                                                   &problem);
    }
    in->close();
    delete in;
    for (long i = 0; i < definitions.size(); i++)
    {
        if (definitions.get(i).getName().equals(name))
        {
            return definitions.get(i);
        }
    }
    return DoomTextureDefinition(String("not found"), 0, 0, ArrayList<DoomPatchPlacement>());
}

TEST_F(DoomTextureDefinitionPersistenceTest, ReadsTheNamesOfThePatches)
{
    // Arrange
    ArrayList<unsigned char> bytes;
    addInt(bytes, 2);
    addName(bytes, "WALL00_1");
    addName(bytes, "DOOR2");
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), ((int)(bytes.size())));

    // Action
    String problem;
    ArrayList<String> names;
    DoomTextureDefinitionPersistence::importPatchNames(*in, ((long)(bytes.size())), &names, &problem);
    delete in;

    // Assert
    ASSERT_EQ(2, names.size());
    EXPECT_STREQ("WALL00_1", names.get(0).c_str());
    EXPECT_STREQ("DOOR2", names.get(1).c_str());
}

TEST_F(DoomTextureDefinitionPersistenceTest, ReadsATextureAndItsPatches)
{
    // Arrange
    ArrayList<String> patchNames;
    patchNames.add("FIRST");
    patchNames.add("SECOND");

    // Action
    String problem;
    const ArrayList<DoomTextureDefinition> definitions = importDefinitions(oneTexture(1), &problem, patchNames);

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
    ArrayList<String> patchNames;
    patchNames.add("FIRST");

    // Action
    String message;
    importDefinitions(oneTexture(5), &message, patchNames);

    // Assert
    EXPECT_STREQ("DoomTextureDefinitionPersistence: a texture refers to a patch that PNAMES has not", message.c_str());
}

TEST_F(DoomTextureDefinitionPersistenceTest, ReadsATextureOfDoom)
{
    // Arrange and action
    const DoomTextureDefinition doom = findDefinition("doom.wad", "STARTAN3");
    if (doom.getName().isEmpty())
    {
        VITRAL_SKIP(DoomTestWads::notFound("doom.wad").c_str());
    }

    // Assert
    EXPECT_EQ(128, doom.getWidth());
    EXPECT_EQ(128, doom.getHeight());
    EXPECT_EQ(2, doom.getPatches().size());
}

VITRAL_TEST_MAIN()
