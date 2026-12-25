#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include <string.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/MonitoredPersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomTextureDefinitionPersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"

/// Writes each label with its name, its type or its text, and each read with its size and its place
class ReadLog : public PersistenceEventSink
{
  private:
    BOOLEAN types;

  public:
    String read;

    explicit ReadLog(BOOLEAN inTypes) : types(inTypes), read()
    {
    }

    virtual void accept(const PersistenceEvent &e)
    {
        // C++ port note: one String temporary per statement (gcc 2.7.2)
        if (e.getOperation() == PERSISTENCE_OP_LABEL_START)
        {
            read += e.getLabelName();
            if (types)
            {
                read += ":";
                read += e.getLabelType();
                read += "@";
                read += String::valueOf(e.getOffset());
                read += " ";
            }
            else
            {
                read += "( ";
            }
        }
        else if (e.getOperation() == PERSISTENCE_OP_LABEL_END)
        {
            if (!types)
            {
                if (!e.getValue().isEmpty())
                {
                    read += "'";
                    read += e.getValue();
                    read += "' ";
                }
                read += ") ";
            }
        }
        else if (e.getOperation() == PERSISTENCE_OP_READ)
        {
            read += String::valueOf(e.getLength());
            read += "@";
            read += String::valueOf(e.getOffset());
            read += " ";
        }
        else
        {
            read += PersistenceEvent::operationName(e.getOperation());
            read += " ";
        }
    }
};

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

    /**
    A TEXTURE1 of Strife with a texture of one patch and another of two: its records have no unused fields
    */
    static ArrayList<unsigned char> texturesOfStrife();

    static ArrayList<DoomTextureDefinition> importDefinitions(const ArrayList<unsigned char> &bytes, String *outProblem,
                                                                    const DoomPatchNames &patchNames);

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

ArrayList<unsigned char> DoomTextureDefinitionPersistenceTest::texturesOfStrife()
{
    ArrayList<unsigned char> bytes;
    long i;
    long p;

    addInt(bytes, 2);
    addInt(bytes, 12);
    addInt(bytes, 36);
    for (i = 1; i <= 2; i++)
    {
        addName(bytes, i == 1 ? "BRKGRY01" : "BRKGRY02");
        addInt(bytes, 0);
        addShort(bytes, 64);
        addShort(bytes, 128);
        addShort(bytes, i);
        for (p = 0; p < i; p++)
        {
            addShort(bytes, 8 * p);
            addShort(bytes, 0);
            addShort(bytes, p);
        }
    }
    return bytes;
}

ArrayList<DoomTextureDefinition>
DoomTextureDefinitionPersistenceTest::importDefinitions(const ArrayList<unsigned char> &bytes, String *outProblem,
                                                         const DoomPatchNames &patchNames)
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
    DoomPatchNames names;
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
    DoomPatchNames names;
    DoomTextureDefinitionPersistence::importPatchNames(*in, ((long)(bytes.size())), &names, &problem);
    delete in;

    // Assert
    ASSERT_EQ(2, names.getCount());
    EXPECT_STREQ("WALL00_1", names.getName(0).c_str());
    EXPECT_STREQ("DOOR2", names.getName(1).c_str());
}

TEST_F(DoomTextureDefinitionPersistenceTest, LabelsTheCountAndTheNamesOfThePatches)
{
    // Arrange
    ArrayList<unsigned char> bytes;
    addInt(bytes, 2);
    addName(bytes, "WALL00_1");
    addName(bytes, "DOOR2");
    FilePersistenceElement *file = FilePersistenceElement::ofBytes(&bytes.get(0), ((int)(bytes.size())));
    ReadLog log(TRUE);
    MonitoredPersistenceElement in(file, &log);

    // Action
    String problem;
    DoomPatchNames names;
    DoomTextureDefinitionPersistence::importPatchNames(in, ((long)(bytes.size())), &names, &problem);
    delete file;

    // Assert: the count alone, and then one read for each name
    EXPECT_STREQ("patchNames:vsdk.toolkit.media.doom.DoomPatchNames@0 4@0 names:java.lang.String[]@4 8@4 8@12 ",
                 log.read.c_str());
}

TEST_F(DoomTextureDefinitionPersistenceTest, ATableWithoutTheNamesThatItCountsIsNotRead)
{
    // Arrange: three names counted and one there, and a count that is no signed integer
    const long counts[] = { 3, -1 };
    int i;

    for (i = 0; i < 2; i++)
    {
        ArrayList<unsigned char> bytes;
        addInt(bytes, counts[i]);
        addName(bytes, "WALL00_1");
        FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), ((int)(bytes.size())));

        // Action
        String message;
        DoomPatchNames names;
        const BOOLEAN read =
            DoomTextureDefinitionPersistence::importPatchNames(*in, ((long)(bytes.size())), &names, &message);
        delete in;

        // Assert
        EXPECT_FALSE(read);
        EXPECT_STREQ("DoomTextureDefinitionPersistence: the count of patch names is not valid", message.c_str());
    }
}

TEST_F(DoomTextureDefinitionPersistenceTest, ReadsATextureAndItsPatches)
{
    // Arrange
    DoomPatchNames patchNames;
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
    EXPECT_EQ(1, wall.getPatches().get(0).getPatchIndex());
    EXPECT_EQ(-2, wall.getPatches().get(0).getOriginX());
    EXPECT_EQ(1, wall.getPatches().get(0).getOriginY());
}

TEST_F(DoomTextureDefinitionPersistenceTest, LabelsEachFieldAndTellsTheNameOfTheIndexOfAPatch)
{
    // Arrange
    DoomPatchNames patchNames;
    patchNames.add("FIRST");
    patchNames.add("SECOND");
    const ArrayList<unsigned char> bytes = oneTexture(1);
    FilePersistenceElement *file = FilePersistenceElement::ofBytes(&bytes.get(0), ((int)(bytes.size())));
    ReadLog log(FALSE);
    MonitoredPersistenceElement in(file, &log);

    // Action
    String problem;
    ArrayList<DoomTextureDefinition> definitions;
    DoomTextureDefinitionPersistence::importTextureDefinitions(in, ((long)(bytes.size())), patchNames, &definitions,
                                                               &problem);
    delete file;

    // Assert: every field is one read, and nothing is sought
    EXPECT_STREQ("textureDefinitions( 4@0 offsets( 4@4 ) textures( texture( 8@8 4@16 2@20 2@22 4@24 2@28 "
                 "patches( patch( 2@30 2@32 patchIndex( 2@34 '1: SECOND' ) 2@36 2@38 'SECOND at (-2, 1)' ) ) ) ) ) ",
                 log.read.c_str());
}

TEST_F(DoomTextureDefinitionPersistenceTest, ReadsTheTexturesOfStrife)
{
    // Arrange
    DoomPatchNames patchNames;
    patchNames.add("FIRST");
    patchNames.add("SECOND");

    // Action
    String problem;
    const ArrayList<DoomTextureDefinition> definitions = importDefinitions(texturesOfStrife(), &problem, patchNames);

    // Assert
    ASSERT_EQ(2, definitions.size());
    EXPECT_STREQ("BRKGRY02", definitions.get(1).getName().c_str());
    EXPECT_EQ(128, definitions.get(1).getHeight());
    ASSERT_EQ(2, definitions.get(1).getPatches().size());
    EXPECT_EQ(8, definitions.get(1).getPatches().get(1).getOriginX());
    EXPECT_STREQ("SECOND", definitions.get(1).getPatches().get(1).getPatchName().c_str());
}

TEST_F(DoomTextureDefinitionPersistenceTest, ATextureOrAPatchOutOfTheLumpIsNotRead)
{
    // Arrange: a texture after the end, and a texture with more patches than the lump
    ArrayList<unsigned char> farTexture = oneTexture(0);
    ArrayList<unsigned char> manyPatches = oneTexture(0);
    farTexture.set(4, 40);
    manyPatches.set(28, 2);
    DoomPatchNames patchNames;
    patchNames.add("FIRST");

    // Action
    String farMessage;
    String manyMessage;
    importDefinitions(farTexture, &farMessage, patchNames);
    importDefinitions(manyPatches, &manyMessage, patchNames);

    // Assert
    EXPECT_STREQ("DoomTextureDefinitionPersistence: a texture is out of the lump", farMessage.c_str());
    EXPECT_STREQ("DoomTextureDefinitionPersistence: a texture has patches out of the lump", manyMessage.c_str());
}

TEST_F(DoomTextureDefinitionPersistenceTest, ATextureWhosePatchIsNotInPnamesIsNotRead)
{
    // Arrange
    DoomPatchNames patchNames;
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
