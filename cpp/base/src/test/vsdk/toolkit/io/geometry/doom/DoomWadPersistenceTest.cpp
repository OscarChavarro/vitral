#include <gtest/gtest.h>

#include <cstring>

#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/MonitoredPersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/DoomWadPersistence.h"

/*
C++ counterpart of Java's `DoomWadPersistenceTest`.
*/
namespace
{

const int HEADER_SIZE = 12;
const int LUMP_SIZE = 4;

void addInt(java::ArrayList<unsigned char> &bytes, int value)
{
    for (int i = 0; i < 4; i++)
    {
        bytes.add(static_cast<unsigned char>((value >> (8 * i)) & 0xff));
    }
}

void addText(java::ArrayList<unsigned char> &bytes, const char *text, int size)
{
    const int length = static_cast<int>(strlen(text));
    for (int i = 0; i < size; i++)
    {
        bytes.add(static_cast<unsigned char>(i < length ? text[i] : 0));
    }
}

/**
A WAD whose lumps are one integer 0: a table that counts no elements
*/
java::ArrayList<unsigned char> wadOf(const char *const *names, int count)
{
    java::ArrayList<unsigned char> bytes;
    addText(bytes, "PWAD", 4);
    addInt(bytes, count);
    addInt(bytes, HEADER_SIZE + LUMP_SIZE * count);
    for (int i = 0; i < count; i++)
    {
        addInt(bytes, 0);
    }
    for (int i = 0; i < count; i++)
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
    java::ArrayList<int> labels;
    java::ArrayList<int> depths;

  public:
    java::String contents;

    void accept(const PersistenceEvent &e) override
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
            contents = contents + (depth == 1 ? ">" : ">>") + e.getLabelName() + ":" + e.getLabelType() + " ";
        }
    }
};

}

TEST(DoomWadPersistenceTest, PutsTheTablesOfThePatchesInAFolderAndReadsTheirNamesFirst)
{
    // Arrange
    const char *const names[] = { "TEXTURE1", "TEXTURE2", "PNAMES" };
    const java::ArrayList<unsigned char> wad = wadOf(names, 3);
    FilePersistenceElement *file = FilePersistenceElement::ofBytes(&wad.get(0), static_cast<int>(wad.size()));
    ContentsLog log;
    MonitoredPersistenceElement in(file, &log);

    // Action
    DoomWadPersistence::importWad(in);
    delete file;

    // Assert
    EXPECT_STREQ(">Patches:patchTables >>PNAMES:vsdk.toolkit.media.doom.DoomPatchNames "
                 ">>TEXTURE1:vsdk.toolkit.media.doom.DoomTextureDefinition[] "
                 ">>TEXTURE2:vsdk.toolkit.media.doom.DoomTextureDefinition[] ",
                 log.contents.c_str());
}

namespace
{

/**
Counts the bytes read, and writes the names of the labels inside the maps
*/
class MapsLog : public PersistenceEventSink
{
  private:
    java::ArrayList<int> maps;

  public:
    long bytesRead = 0;
    java::String labels;

    void accept(const PersistenceEvent &e) override
    {
        if (e.getOperation() == PERSISTENCE_OP_READ)
        {
            bytesRead += e.getLength();
        }
        if (e.getOperation() != PERSISTENCE_OP_LABEL_START)
        {
            return;
        }
        if (e.getLabelType().equals("map"))
        {
            maps.add(e.getLabelId());
        }
        else if (maps.indexOf(e.getParentLabelId()) >= 0 &&
                 (e.getLabelName().equals(DoomWadPersistence::GEOMETRY) || e.getLabelName().equals(DoomWadPersistence::BSP_2D)))
        {
            labels = labels + e.getLabelName() + " ";
        }
    }
};

}

TEST(DoomWadPersistenceTest, given_aLumpOfEachKind_when_reading_then_putsThemInTheFoldersOfTheirKinds)
{
    // Arrange
    const char *const names[] = {
        "PLAYPAL", "COLORMAP", "ENDOOM", "DEMO1", "E1M1", "THINGS", "LINEDEFS", "SIDEDEFS",
        "VERTEXES", "SEGS", "SSECTORS", "NODES", "SECTORS", "REJECT", "BLOCKMAP", "TEXTURE1",
        "GENMIDI", "DMXGUS", "D_E1M1", "DSPISTOL", "DPPISTOL", "TITLEPIC", "STBAR", "STCFN033",
        "S_START", "TROOA1", "S_END", "P_START", "WALL00", "P_END", "F_START", "FLOOR0", "F_END",
        "AASHITTY" };
    const java::ArrayList<unsigned char> wad = wadOf(names, sizeof(names) / sizeof(names[0]));
    FilePersistenceElement *file = FilePersistenceElement::ofBytes(&wad.get(0), static_cast<int>(wad.size()));
    ContentsLog log;
    MonitoredPersistenceElement in(file, &log);

    // Action
    const WadDirectory directory = DoomWadPersistence::importWad(in);
    delete file;

    // Assert
    EXPECT_EQ(34, directory.getLumpCount());
    EXPECT_STREQ(">PLAYPAL:vsdk.toolkit.media.palette.RGBColorPalette[] "
                 ">COLORMAP:vsdk.toolkit.media.doom.DoomColorMaps "
                 ">GUI:guiPictures >>ENDOOM:vsdk.toolkit.media.doom.DoomTextScreen >>TITLEPIC:guiPicture "
                 ">Demos:demos >>DEMO1:vsdk.toolkit.physics.doom.DoomDemo "
                 ">Levels:maps >>E1M1:map "
                 ">Patches:patchTables >>TEXTURE1:vsdk.toolkit.media.doom.DoomTextureDefinition[] "
                 ">GENMIDI:vsdk.toolkit.media.music.synthesis.FmInstrumentBank "
                 ">DMXGUS:gusPatches >>patches:vsdk.toolkit.media.music.synthesis.SampledInstrumentMap "
                 ">MIDI:songs >>D_E1M1:vsdk.toolkit.media.music.MidiSequence "
                 ">Sounds:sounds >>DSPISTOL:sound >>DPPISTOL:pcSpeakerSound "
                 ">HUD:hudPictures >>STBAR:hudPicture "
                 ">FONT:fontPictures >>STCFN033:fontPicture "
                 ">Sprites:sprites >>TROOA1:sprite "
                 ">WallTextures:wallPatches >>WALL00:wallPatch "
                 ">FlatTextures:flats >>FLOOR0:flat "
                 ">AASHITTY:picture >>picture:vsdk.toolkit.media.doom.DoomPicture ",
                 log.contents.c_str());
}

TEST(DoomWadPersistenceTest, given_mapsOfOtherFormats_when_reading_then_onlyTheOnesOfDoomHaveGeometryAndBsp)
{
    // Arrange: a map of Doom, one of Hexen (it ends with BEHAVIOR) and a marker without its lumps
    const char *const names[] = {
        "E1M1", "THINGS", "LINEDEFS", "SIDEDEFS", "VERTEXES", "SEGS", "SSECTORS", "NODES", "SECTORS",
        "REJECT", "BLOCKMAP",
        "MAP01", "THINGS", "LINEDEFS", "SIDEDEFS", "VERTEXES", "SEGS", "SSECTORS", "NODES", "SECTORS",
        "REJECT", "BLOCKMAP",
        "BEHAVIOR", "MAP02" };
    const java::ArrayList<unsigned char> wad = wadOf(names, sizeof(names) / sizeof(names[0]));
    FilePersistenceElement *file = FilePersistenceElement::ofBytes(&wad.get(0), static_cast<int>(wad.size()));
    MapsLog log;
    MonitoredPersistenceElement in(file, &log);

    // Action
    DoomWadPersistence::importWad(in);
    delete file;

    // Assert
    EXPECT_STREQ("Geometry Bsp2D ", log.labels.c_str());
}

TEST(DoomWadPersistenceTest, given_aPalette_when_reading_then_readsAllOfItsBytes)
{
    // Arrange: a palette of 256 colors of 3 bytes
    const int paletteSize = 768;
    java::ArrayList<unsigned char> wad;
    addText(wad, "PWAD", 4);
    addInt(wad, 1);
    addInt(wad, HEADER_SIZE + paletteSize);
    for (int i = 0; i < paletteSize; i++)
    {
        wad.add(static_cast<unsigned char>(i & 0xff));
    }
    addInt(wad, HEADER_SIZE);
    addInt(wad, paletteSize);
    addText(wad, "PLAYPAL", 8);
    FilePersistenceElement *file = FilePersistenceElement::ofBytes(&wad.get(0), static_cast<int>(wad.size()));
    MapsLog log;
    MonitoredPersistenceElement in(file, &log);

    // Action
    DoomWadPersistence::importWad(in);
    delete file;

    // Assert
    EXPECT_EQ(wad.size(), log.bytesRead);
}

TEST(DoomWadPersistenceTest, given_aDirectoryAfterTheEndOfTheFile_when_reading_then_fails)
{
    // Arrange
    java::ArrayList<unsigned char> wad;
    addText(wad, "PWAD", 4);
    addInt(wad, 1);
    addInt(wad, 1000);
    FilePersistenceElement *file = FilePersistenceElement::ofBytes(&wad.get(0), static_cast<int>(wad.size()));

    // Action / Assert
    EXPECT_THROW(DoomWadPersistence::importWad(*file), java::IOException);
    delete file;
}
