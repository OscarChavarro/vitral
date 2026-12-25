#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include <string.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/MonitoredPersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/DoomWadPersistence.h"

/*
C++ counterpart of Java's `DoomWadPersistenceTest`.
*/
static const long HEADER_SIZE = 12;
static const long LUMP_SIZE = 4;

static void addInt(ArrayList<unsigned char> &bytes, long value)
{
    int i;

    for (i = 0; i < 4; i++)
    {
        bytes.add((unsigned char)((value >> (8 * i)) & 0xff));
    }
}

static void addText(ArrayList<unsigned char> &bytes, const char *text, int size)
{
    const int length = (int)strlen(text);
    int i;

    for (i = 0; i < size; i++)
    {
        bytes.add((unsigned char)(i < length ? text[i] : 0));
    }
}

/**
A WAD whose lumps are one integer 0: a table that counts no elements
*/
static ArrayList<unsigned char> wadOf(const char *const *names, long count)
{
    ArrayList<unsigned char> bytes;
    long i;

    addText(bytes, "PWAD", 4);
    addInt(bytes, count);
    addInt(bytes, HEADER_SIZE + LUMP_SIZE * count);
    for (i = 0; i < count; i++)
    {
        addInt(bytes, 0);
    }
    for (i = 0; i < count; i++)
    {
        addInt(bytes, HEADER_SIZE + LUMP_SIZE * i);
        addInt(bytes, LUMP_SIZE);
        addText(bytes, names[i], 8);
    }
    return bytes;
}

/**
Writes the folders and the lumps of contents, in the order in which they are read, each one after the > of its depth
*/
class ContentsLog : public PersistenceEventSink
{
  private:
    // The labels of contents and of its folders, with their depths
    ArrayList<int> labels;
    ArrayList<int> depths;

  public:
    String contents;

    virtual void accept(const PersistenceEvent &e)
    {
        if (e.getOperation() != PERSISTENCE_OP_LABEL_START)
        {
            return;
        }
        const long parent = labels.indexOf(e.getParentLabelId());
        if (e.getLabelName().equals("contents"))
        {
            labels.add(e.getLabelId());
            depths.add(0);
        }
        else if (parent >= 0 && depths.get(parent) < 2)
        {
            const int depth = depths.get(parent) + 1;
            labels.add(e.getLabelId());
            depths.add(depth);
            // C++ port note: one String temporary per statement (gcc 2.7.2)
            contents += depth == 1 ? ">" : ">>";
            contents += e.getLabelName();
            contents += ":";
            contents += e.getLabelType();
            contents += " ";
        }
    }
};

TEST(DoomWadPersistenceTest, PutsTheTablesOfThePatchesInAFolderAndReadsTheirNamesFirst)
{
    // Arrange
    const char *const names[] = { "TEXTURE1", "TEXTURE2", "PNAMES" };
    const ArrayList<unsigned char> wad = wadOf(names, 3);
    FilePersistenceElement *file = FilePersistenceElement::ofBytes(&wad.get(0), (int)wad.size());
    ContentsLog log;
    MonitoredPersistenceElement in(file, &log);

    // Action
    WadDirectory directory;
    String problem;
    const BOOLEAN read = DoomWadPersistence::importWad(in, &directory, &problem);
    delete file;

    // Assert
    EXPECT_TRUE(read);
    EXPECT_STREQ(">Patches:patchTables >>PNAMES:vsdk.toolkit.media.doom.DoomPatchNames "
                 ">>TEXTURE1:vsdk.toolkit.media.doom.DoomTextureDefinition[] "
                 ">>TEXTURE2:vsdk.toolkit.media.doom.DoomTextureDefinition[] ",
                 log.contents.c_str());
}

VITRAL_TEST_MAIN()
