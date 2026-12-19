#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/String.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerElementPath.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerBlockGridSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerColorMapSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerDemoSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerInstrumentSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerMusicSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPaletteSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerThingSelection.h"

/*
C++ counterpart of Java's `DoomViewerElementPathTest`: the element paths of
the palettes of a WAD (`doc/assetViewerContract.md`). C++ port note: the
selections are owned by the caller, and the lumps that Java gives as null
are empty.
*/

/// The lump, palette and color of the selection of a path, or "null"
static String parse(const char* elementName, const char* type)
{
    DoomViewerPaletteSelection* selection = DoomViewerElementPath::paletteOf(elementName, type);
    String text("null");
    if ( selection != NULL ) {
        text = selection->getLump();
        text += " ";
        text += String::valueOf(selection->getPalette());
        text += " ";
        text += String::valueOf(selection->getColor());
        delete selection;
    }
    return text;
}

TEST(DoomViewerElementPathTest, given_lumpOfPalettes_when_parsed_then_itsFirstPalette)
{
    // 1. Arrange
    const char* elementName = "wad.contents.PLAYPAL";

    // Action
    String selection = parse(elementName, "RGBColorPalette[]");
    String otherLump = parse("wad.contents.COLORMAP", "DoomColorMaps");

    // Assert
    EXPECT_STREQ(selection.c_str(), "PLAYPAL 0 -1");
    EXPECT_STREQ(otherLump.c_str(), "null");
}

TEST(DoomViewerElementPathTest, given_paletteAndColor_when_parsed_then_theirIndexes)
{
    // 1. Arrange
    const char* palette = "wad.contents.PLAYPAL.palette[3]";
    const char* color = "wad.contents.PLAYPAL.palette[3].color[12]";
    const char* component = "wad.contents.PLAYPAL.palette[3].color[12].red";

    // Action
    DoomViewerPaletteSelection* selection = DoomViewerElementPath::paletteOf(palette, "RGBColorPalette");

    // Assert
    ASSERT_TRUE(selection != NULL);
    EXPECT_STREQ(selection->getPaletteName().c_str(), "palette[3]");
    delete selection;
    EXPECT_STREQ(parse(palette, "RGBColorPalette").c_str(), "PLAYPAL 3 -1");
    EXPECT_STREQ(parse(color, "RGBPixel").c_str(), "PLAYPAL 3 12");
    EXPECT_STREQ(parse(component, "UINT8").c_str(), "PLAYPAL 3 12");
}

TEST(DoomViewerElementPathTest, given_otherPaths_when_parsed_then_nothing)
{
    // 1. Arrange
    const char* paths[] = {
        "wad", "wad.header", "md2.contents.PLAYPAL.palette[0]", "wad.contents.Levels.E1M1.things[3]",
        "wad.contents.PLAYPAL.palette[x]", "wad.contents.PLAYPAL.palette[0].pixel[1]",
        "wad.contents.PLAYPAL.palette[99999999999]"
    };
    int i;

    // Action and assert
    for ( i = 0; i < 7; i++ ) {
        EXPECT_STREQ(parse(paths[i], "RGBColorPalette").c_str(), "null");
    }
}

TEST(DoomViewerElementPathTest, given_lumpOfLightMapsAndMap_when_parsed_then_theirMaps)
{
    // 1. Arrange
    const char* lump = "wad.contents.COLORMAP";
    const char* map = "wad.contents.COLORMAP.colorMap[32]";

    // Action
    DoomViewerColorMapSelection* first = DoomViewerElementPath::colorMapOf(lump, "DoomColorMaps");
    DoomViewerColorMapSelection* selected = DoomViewerElementPath::colorMapOf(map, "DoomColorMap");

    // Assert
    ASSERT_TRUE(first != NULL);
    ASSERT_TRUE(selected != NULL);
    EXPECT_STREQ(first->getLump().c_str(), "COLORMAP");
    EXPECT_EQ(first->getMap(), 0);
    EXPECT_EQ(selected->getMap(), 32);
    EXPECT_STREQ(selected->getMapName().c_str(), "colorMap[32]");
    delete first;
    delete selected;
    EXPECT_TRUE(DoomViewerElementPath::colorMapOf(lump, "RGBColorPalette[]") == NULL);
    EXPECT_TRUE(DoomViewerElementPath::colorMapOf("wad.contents.PLAYPAL.palette[0]", "RGBColorPalette") == NULL);
    EXPECT_TRUE(DoomViewerElementPath::colorMapOf("wad.contents.COLORMAP.colorMap[x]", "DoomColorMap") == NULL);
    EXPECT_STREQ(parse(map, "DoomColorMap").c_str(), "null");
}

TEST(DoomViewerElementPathTest, given_lumpOfTextScreen_when_parsed_then_itsLump)
{
    // Arrange
    const char* lump = "wad.contents.GUI.ENDOOM";

    // Action
    const String screen = DoomViewerElementPath::textScreenOf(lump, "DoomTextScreen");

    // Assert
    EXPECT_STREQ(screen.c_str(), "ENDOOM");
    EXPECT_TRUE(DoomViewerElementPath::textScreenOf(lump, "textScreen").isEmpty());
    EXPECT_TRUE(DoomViewerElementPath::textScreenOf("wad.contents.GUI.ENDOOM.cell[0]", "DoomTextScreen").isEmpty());
    EXPECT_TRUE(DoomViewerElementPath::textScreenOf("map.contents.GUI.ENDOOM", "DoomTextScreen").isEmpty());
    EXPECT_TRUE(DoomViewerElementPath::textScreenOf("wad.contents.ENDOOM", "DoomTextScreen").isEmpty());
    EXPECT_STREQ(DoomViewerElementPath::lumpOf("wad.contents.GUI.ENDOOM").c_str(), "ENDOOM");
    EXPECT_STREQ(DoomViewerElementPath::lumpOf("wad.contents.HUD.STFST01.column[3]").c_str(), "STFST01");
    EXPECT_STREQ(DoomViewerElementPath::lumpOf("wad.contents.FONT.STCFN065").c_str(), "STCFN065");
    EXPECT_TRUE(DoomViewerElementPath::lumpOf("wad.contents.GUI").isEmpty());
    EXPECT_TRUE(DoomViewerElementPath::colorMapOf(lump, "DoomTextScreen") == NULL);
}

TEST(DoomViewerElementPathTest, given_demoAndItsCommands_when_parsed_then_theDemoFromTheCommand)
{
    // Arrange
    const char* lump = "wad.contents.Demos.DEMO1";
    const char* field = "wad.contents.Demos.DEMO1.commands.command[42].forwardMove";

    // Action
    DoomViewerDemoSelection* whole = DoomViewerElementPath::demoOf(lump, "DoomDemo");
    DoomViewerDemoSelection* command = DoomViewerElementPath::demoOf(field, "int8");

    // Assert
    ASSERT_TRUE(whole != NULL);
    ASSERT_TRUE(command != NULL);
    EXPECT_STREQ(whole->getLump().c_str(), "DEMO1");
    EXPECT_EQ(whole->getCommand(), -1);
    EXPECT_STREQ(command->getLump().c_str(), "DEMO1");
    EXPECT_EQ(command->getCommand(), 42);
    delete whole;
    delete command;
    EXPECT_TRUE(DoomViewerElementPath::demoOf(lump, "bytes") == NULL);
    EXPECT_TRUE(DoomViewerElementPath::demoOf("wad.contents.Demos.DEMO1.skill", "uint8") == NULL);
    EXPECT_STREQ(DoomViewerElementPath::lumpOf("wad.contents.Demos.DEMO1.skill").c_str(), "DEMO1");
    EXPECT_TRUE(DoomViewerElementPath::lumpOf("wad.header").isEmpty());
}

TEST(DoomViewerElementPathTest, given_commandsArray_when_parsed_then_theDemoPlaying)
{
    // Arrange
    const char* commands = "wad.contents.Demos.DEMO1.commands";

    // Action
    DoomViewerDemoSelection* selection = DoomViewerElementPath::demoOf(commands, "DoomTicCommand[]");

    // Assert
    ASSERT_TRUE(selection != NULL);
    EXPECT_STREQ(selection->getLump().c_str(), "DEMO1");
    EXPECT_EQ(selection->getCommand(), -1);
    delete selection;
    EXPECT_TRUE(DoomViewerElementPath::demoOf(commands, "bytes") == NULL);
    EXPECT_TRUE(DoomViewerElementPath::demoOf("wad.contents.Demos.DEMO1.endMarker", "DoomTicCommand[]") == NULL);
}

TEST(DoomViewerElementPathTest, given_thingsOfAMap_when_parsed_then_allTheThingsOrOne)
{
    // Arrange
    const char* things = "wad.contents.Levels.E1M1.things";
    const char* field = "wad.contents.Levels.E1M1.things.thing[7].angle";

    // Action
    DoomViewerThingSelection* all = DoomViewerElementPath::thingOf(things, "DoomMapThing[]");
    DoomViewerThingSelection* one = DoomViewerElementPath::thingOf(field, "int16");

    // Assert
    ASSERT_TRUE(all != NULL);
    ASSERT_TRUE(one != NULL);
    EXPECT_STREQ(all->getLump().c_str(), "E1M1");
    EXPECT_EQ(all->getThing(), -1);
    EXPECT_STREQ(one->getLump().c_str(), "E1M1");
    EXPECT_EQ(one->getThing(), 7);
    delete all;
    delete one;
    EXPECT_TRUE(DoomViewerElementPath::thingOf(things, "DoomMap") == NULL);
    EXPECT_TRUE(DoomViewerElementPath::thingOf("wad.contents.Levels.E1M1", "DoomMapThing[]") == NULL);
    EXPECT_TRUE(DoomViewerElementPath::thingOf("wad.contents.Levels.E1M1.Geometry.vertices.vertex[7]",
                                               "Vector2Di") == NULL);
    EXPECT_STREQ(DoomViewerElementPath::lumpOf(field).c_str(), "E1M1");
}

TEST(DoomViewerElementPathTest, given_verticesOfAMap_when_parsed_then_allTheVerticesOrOne)
{
    // Arrange
    const char* vertices = "wad.contents.Levels.E1M1.Geometry.vertices";
    const char* field = "wad.contents.Levels.E1M1.Geometry.vertices.vertex[7].x";

    // Action
    DoomViewerVertexSelection* all = DoomViewerElementPath::vertexOf(vertices, "Vector2Di[]");
    DoomViewerVertexSelection* one = DoomViewerElementPath::vertexOf(field, "int16");

    // Assert
    ASSERT_TRUE(all != NULL);
    ASSERT_TRUE(one != NULL);
    EXPECT_STREQ(all->getLump().c_str(), "E1M1");
    EXPECT_EQ(all->getVertex(), -1);
    EXPECT_STREQ(one->getLump().c_str(), "E1M1");
    EXPECT_EQ(one->getVertex(), 7);
    delete all;
    delete one;
    EXPECT_TRUE(DoomViewerElementPath::vertexOf(vertices, "DoomMap") == NULL);
    EXPECT_TRUE(DoomViewerElementPath::vertexOf("wad.contents.Levels.E1M1", "Vector2Di[]") == NULL);
    EXPECT_TRUE(DoomViewerElementPath::vertexOf("wad.contents.Levels.E1M1.things.thing[7]", "DoomMapThing") == NULL);
    EXPECT_TRUE(DoomViewerElementPath::vertexOf("wad.contents.Levels.E1M1.vertices.vertex[7]", "Vector2Di") == NULL);
    EXPECT_TRUE(DoomViewerElementPath::vertexOf("wad.contents.Levels.E1M1.Bsp2D.vertices.vertex[7]",
                                                "Vector2Di") == NULL);
}

TEST(DoomViewerElementPathTest, given_linePaths_when_parsed_then_mapAndLine)
{
    // Arrange
    const char* lines = "wad.contents.Levels.E1M1.Geometry.lineDefs";
    const char* field = "wad.contents.Levels.E1M1.Geometry.lineDefs.lineDef[7].flags";

    // Action
    DoomViewerLineSelection* all = DoomViewerElementPath::lineOf(lines, "DoomLine[]");
    DoomViewerLineSelection* one = DoomViewerElementPath::lineOf(field, "int16");

    // Assert
    ASSERT_TRUE(all != NULL);
    ASSERT_TRUE(one != NULL);
    EXPECT_STREQ(all->getLump().c_str(), "E1M1");
    EXPECT_EQ(all->getLine(), -1);
    EXPECT_STREQ(one->getLump().c_str(), "E1M1");
    EXPECT_EQ(one->getLine(), 7);
    delete all;
    delete one;
    EXPECT_TRUE(DoomViewerElementPath::lineOf(lines, "DoomMap") == NULL);
    EXPECT_TRUE(DoomViewerElementPath::lineOf("wad.contents.Levels.E1M1.Geometry.vertices.vertex[7]",
                                              "Vector2Di") == NULL);
    EXPECT_TRUE(DoomViewerElementPath::vertexOf(field, "int16") == NULL);
}

TEST(DoomViewerElementPathTest, given_line_when_pathMade_then_lineOfGivesItBack)
{
    // Action
    const String path = DoomViewerElementPath::pathOfLine("E1M1", 7);
    DoomViewerLineSelection* selection = DoomViewerElementPath::lineOf(path, DoomViewerElementPath::LINE_TYPE);

    // Assert
    EXPECT_STREQ(path.c_str(), "wad.contents.Levels.E1M1.Geometry.lineDefs.lineDef[7]");
    ASSERT_TRUE(selection != NULL);
    EXPECT_EQ(selection->getLine(), 7);
    delete selection;
}

TEST(DoomViewerElementPathTest, given_vertex_when_pathMade_then_vertexOfGivesItBack)
{
    // Action
    const String path = DoomViewerElementPath::pathOfVertex("E1M1", 7);
    DoomViewerVertexSelection* selection =
        DoomViewerElementPath::vertexOf(path, DoomViewerElementPath::VERTEX_TYPE);

    // Assert
    EXPECT_STREQ(path.c_str(), "wad.contents.Levels.E1M1.Geometry.vertices.vertex[7]");
    ASSERT_TRUE(selection != NULL);
    EXPECT_STREQ(selection->getLump().c_str(), "E1M1");
    EXPECT_EQ(selection->getVertex(), 7);
    delete selection;
}

TEST(DoomViewerElementPathTest, given_lineSidePaths_when_parsed_then_mapAndSide)
{
    // Arrange
    const char* sides = "wad.contents.Levels.E1M1.Geometry.sideDefs";
    const char* field = "wad.contents.Levels.E1M1.Geometry.sideDefs.sideDef[7].sector";

    // Action
    DoomViewerLineSideSelection* all = DoomViewerElementPath::lineSideOf(sides, "DoomLineSide[]");
    DoomViewerLineSideSelection* one = DoomViewerElementPath::lineSideOf(field, "int16");

    // Assert
    ASSERT_TRUE(all != NULL);
    ASSERT_TRUE(one != NULL);
    EXPECT_STREQ(all->getLump().c_str(), "E1M1");
    EXPECT_EQ(all->getLineSide(), -1);
    EXPECT_STREQ(one->getLump().c_str(), "E1M1");
    EXPECT_EQ(one->getLineSide(), 7);
    delete all;
    delete one;
    EXPECT_TRUE(DoomViewerElementPath::lineSideOf(sides, "DoomMap") == NULL);
    EXPECT_TRUE(DoomViewerElementPath::lineSideOf("wad.contents.Levels.E1M1.Geometry.lineDefs.lineDef[7]",
                                                  "DoomLine") == NULL);
    EXPECT_TRUE(DoomViewerElementPath::lineOf(field, "int16") == NULL);
}

TEST(DoomViewerElementPathTest, given_lineSide_when_pathMade_then_lineSideOfGivesItBack)
{
    // Action
    const String path = DoomViewerElementPath::pathOfLineSide("E1M1", 7);
    DoomViewerLineSideSelection* selection =
        DoomViewerElementPath::lineSideOf(path, DoomViewerElementPath::LINE_SIDE_TYPE);

    // Assert
    EXPECT_STREQ(path.c_str(), "wad.contents.Levels.E1M1.Geometry.sideDefs.sideDef[7]");
    ASSERT_TRUE(selection != NULL);
    EXPECT_EQ(selection->getLineSide(), 7);
    delete selection;
}

TEST(DoomViewerElementPathTest, given_sectorPaths_when_parsed_then_mapAndSector)
{
    // Arrange
    const char* sectors = "wad.contents.Levels.E1M1.Geometry.sectors";
    const char* field = "wad.contents.Levels.E1M1.Geometry.sectors.sector[12].floorFlat";

    // Action
    DoomViewerSectorSelection* all = DoomViewerElementPath::sectorOf(sectors, "DoomSector[]");
    DoomViewerSectorSelection* one = DoomViewerElementPath::sectorOf(field, "string");

    // Assert
    ASSERT_TRUE(all != NULL);
    ASSERT_TRUE(one != NULL);
    EXPECT_STREQ(all->getLump().c_str(), "E1M1");
    EXPECT_EQ(all->getSector(), -1);
    EXPECT_STREQ(one->getLump().c_str(), "E1M1");
    EXPECT_EQ(one->getSector(), 12);
    delete all;
    delete one;
    EXPECT_TRUE(DoomViewerElementPath::sectorOf(sectors, "DoomMap") == NULL);
    EXPECT_TRUE(DoomViewerElementPath::sectorOf("wad.contents.Levels.E1M1.Geometry.sideDefs.sideDef[12]",
                                                "DoomLineSide") == NULL);
    EXPECT_TRUE(DoomViewerElementPath::lineSideOf(field, "string") == NULL);
}

TEST(DoomViewerElementPathTest, given_sector_when_pathMade_then_sectorOfGivesItBack)
{
    // Action
    const String path = DoomViewerElementPath::pathOfSector("E1M1", 12);
    DoomViewerSectorSelection* selection =
        DoomViewerElementPath::sectorOf(path, DoomViewerElementPath::SECTOR_TYPE);

    // Assert
    EXPECT_STREQ(path.c_str(), "wad.contents.Levels.E1M1.Geometry.sectors.sector[12]");
    ASSERT_TRUE(selection != NULL);
    EXPECT_EQ(selection->getSector(), 12);
    delete selection;
}

TEST(DoomViewerElementPathTest, given_nodePaths_when_parsed_then_mapAndNode)
{
    // Arrange
    const char* nodes = "wad.contents.Levels.E1M1.Bsp2D.nodes";
    const char* field = "wad.contents.Levels.E1M1.Bsp2D.nodes.node[237].partitionOrigin.x";

    // Action
    DoomViewerNodeSelection* all = DoomViewerElementPath::nodeOf(nodes, "DoomBspNode[]");
    DoomViewerNodeSelection* one = DoomViewerElementPath::nodeOf(field, "int16");

    // Assert
    ASSERT_TRUE(all != NULL);
    ASSERT_TRUE(one != NULL);
    EXPECT_STREQ(all->getLump().c_str(), "E1M1");
    EXPECT_EQ(all->getNode(), -1);
    EXPECT_STREQ(one->getLump().c_str(), "E1M1");
    EXPECT_EQ(one->getNode(), 237);
    delete all;
    delete one;
    EXPECT_TRUE(DoomViewerElementPath::nodeOf(nodes, "DoomMap") == NULL);
    EXPECT_TRUE(DoomViewerElementPath::nodeOf("wad.contents.Levels.E1M1.Geometry.sectors.sector[12]",
                                              "DoomSector") == NULL);
    EXPECT_TRUE(DoomViewerElementPath::nodeOf("wad.contents.Levels.E1M1.nodes.node[56]", "DoomBspNode") == NULL);
    EXPECT_TRUE(DoomViewerElementPath::sectorOf(field, "int16") == NULL);
}

TEST(DoomViewerElementPathTest, given_node_when_pathMade_then_nodeOfGivesItBack)
{
    // Action
    const String path = DoomViewerElementPath::pathOfNode("E1M1", 237);
    DoomViewerNodeSelection* selection =
        DoomViewerElementPath::nodeOf(path, DoomViewerElementPath::NODE_TYPE);

    // Assert
    EXPECT_STREQ(path.c_str(), "wad.contents.Levels.E1M1.Bsp2D.nodes.node[237]");
    ASSERT_TRUE(selection != NULL);
    EXPECT_EQ(selection->getNode(), 237);
    delete selection;
}

TEST(DoomViewerElementPathTest, given_rejectPaths_when_parsed_then_onlyTheMatrixItselfNamesItsMap)
{
    // Arrange
    const char* reject = "wad.contents.Levels.E1M1.reject";

    // Action
    const String lump = DoomViewerElementPath::sectorReachRejectionOf(reject, "DoomSectorReachRejectionTable");

    // Assert
    EXPECT_STREQ(lump.c_str(), "E1M1");
    EXPECT_TRUE(DoomViewerElementPath::sectorReachRejectionOf(reject, "bytes").isEmpty());
    EXPECT_TRUE(DoomViewerElementPath::sectorReachRejectionOf("wad.contents.Levels.E1M1.reject.bits",
        "DoomSectorReachRejectionTable").isEmpty());
    EXPECT_TRUE(DoomViewerElementPath::sectorReachRejectionOf("wad.contents.Levels.E1M1.Geometry.reject",
        "DoomSectorReachRejectionTable").isEmpty());
    EXPECT_TRUE(DoomViewerElementPath::sectorOf(reject, "DoomSectorReachRejectionTable") == NULL);
}

/// The lump, block, list and word of the BLOCKMAP selection of a path, or "null"
static String blockGridOf(const char* elementName, const char* type)
{
    DoomViewerBlockGridSelection* selection = DoomViewerElementPath::blockGridOf(elementName, type);
    String text("null");
    if ( selection != NULL ) {
        text = selection->getLump();
        text += " ";
        text += String::valueOf(selection->getBlock());
        text += " ";
        text += String::valueOf(selection->getList());
        text += " ";
        text += String::valueOf(selection->getWord());
        delete selection;
    }
    return text;
}

TEST(DoomViewerElementPathTest, given_blockMapPaths_when_parsed_then_theGridABlockOrAListIsFound)
{
    // Assert: the lump, its parts and the header (deeper too) are the whole grid
    EXPECT_STREQ(blockGridOf("wad.contents.Levels.E1M1.blockMap", "DoomLineBlockGrid").c_str(), "E1M1 -1 -1 -1");
    EXPECT_STREQ(blockGridOf("wad.contents.Levels.E1M1.blockMap", "bytes").c_str(), "null");
    EXPECT_STREQ(blockGridOf("wad.contents.Levels.E1M1.blockMap.header", "blockMapHeader").c_str(), "E1M1 -1 -1 -1");
    EXPECT_STREQ(blockGridOf("wad.contents.Levels.E1M1.blockMap.header.origin.x", "").c_str(), "E1M1 -1 -1 -1");
    EXPECT_STREQ(blockGridOf("wad.contents.Levels.E1M1.blockMap.offsets", "blockMapOffsets").c_str(), "E1M1 -1 -1 -1");
    EXPECT_STREQ(blockGridOf("wad.contents.Levels.E1M1.blockMap.lists", "blockMapLists").c_str(), "E1M1 -1 -1 -1");
    // An offset is its block; a list is the list, and a word of it the list with the word
    EXPECT_STREQ(blockGridOf("wad.contents.Levels.E1M1.blockMap.offsets.offset[37]", "").c_str(), "E1M1 37 -1 -1");
    EXPECT_STREQ(blockGridOf("wad.contents.Levels.E1M1.blockMap.lists.list[5]", "blockMapList").c_str(),
                 "E1M1 -1 5 -1");
    EXPECT_STREQ(blockGridOf("wad.contents.Levels.E1M1.blockMap.lists.list[5].line[2]", "").c_str(), "E1M1 -1 5 2");
    // Anything else of the lump is nothing
    EXPECT_STREQ(blockGridOf("wad.contents.Levels.E1M1.blockMap.offsets.list[5]", "").c_str(), "null");
    EXPECT_STREQ(blockGridOf("wad.contents.Levels.E1M1.blockMap.lists.offset[5]", "").c_str(), "null");
    EXPECT_STREQ(blockGridOf("wad.contents.Levels.E1M1.blockMap.lists.list[5].word[2]", "").c_str(), "null");
    EXPECT_STREQ(blockGridOf("wad.contents.Levels.E1M1.blockMap.words", "").c_str(), "null");
    EXPECT_STREQ(blockGridOf("wad.contents.Levels.E1M1.reject", "DoomSectorReachRejectionTable").c_str(), "null");
}

TEST(DoomViewerElementPathTest, given_leafPaths_when_parsed_then_lumpAndLeafAreFound)
{
    // Arrange
    const char* leaves = "wad.contents.Levels.E1M1.Bsp2D.subSectors";
    const char* field = "wad.contents.Levels.E1M1.Bsp2D.subSectors.subSector[59].firstSeg";

    // Action
    DoomViewerLeafSelection* all = DoomViewerElementPath::leafOf(leaves, "DoomBspLeaf[]");
    DoomViewerLeafSelection* one = DoomViewerElementPath::leafOf(field, "int16");

    // Assert
    ASSERT_TRUE(all != NULL);
    ASSERT_TRUE(one != NULL);
    EXPECT_STREQ(all->getLump().c_str(), "E1M1");
    EXPECT_EQ(all->getLeaf(), -1);
    EXPECT_STREQ(one->getLump().c_str(), "E1M1");
    EXPECT_EQ(one->getLeaf(), 59);
    delete all;
    delete one;
    EXPECT_TRUE(DoomViewerElementPath::leafOf(leaves, "DoomMap") == NULL);
    EXPECT_TRUE(DoomViewerElementPath::leafOf("wad.contents.Levels.E1M1.Bsp2D.nodes.node[56]", "DoomBspNode") == NULL);
    EXPECT_TRUE(DoomViewerElementPath::nodeOf(field, "int16") == NULL);
}

TEST(DoomViewerElementPathTest, given_lineSegmentPaths_when_parsed_then_lumpAndLineSegmentAreFound)
{
    // Arrange
    const char* segs = "wad.contents.Levels.E1M1.Bsp2D.segs";
    const char* field = "wad.contents.Levels.E1M1.Bsp2D.segs.seg[202].offset";

    // Action
    DoomViewerLineSegmentSelection* all = DoomViewerElementPath::lineSegmentOf(segs, "DoomBspLineSegment[]");
    DoomViewerLineSegmentSelection* one = DoomViewerElementPath::lineSegmentOf(field, "int16");

    // Assert
    ASSERT_TRUE(all != NULL);
    ASSERT_TRUE(one != NULL);
    EXPECT_STREQ(all->getLump().c_str(), "E1M1");
    EXPECT_EQ(all->getLineSegment(), -1);
    EXPECT_STREQ(one->getLump().c_str(), "E1M1");
    EXPECT_EQ(one->getLineSegment(), 202);
    delete all;
    delete one;
    EXPECT_TRUE(DoomViewerElementPath::lineSegmentOf(segs, "DoomMap") == NULL);
    EXPECT_TRUE(DoomViewerElementPath::lineSegmentOf("wad.contents.Levels.E1M1.segs.seg[202]", "DoomBspLineSegment") ==
                NULL);
    EXPECT_TRUE(DoomViewerElementPath::lineSegmentOf("wad.contents.Levels.E1M1.Bsp2D.subSectors.subSector[2]",
                                                     "DoomBspLeaf") == NULL);
}

TEST(DoomViewerElementPathTest, given_lineSegment_when_pathMade_then_lineSegmentOfGivesItBack)
{
    // Action
    const String path = DoomViewerElementPath::pathOfLineSegment("E1M1", 202);
    DoomViewerLineSegmentSelection* selection =
        DoomViewerElementPath::lineSegmentOf(path, DoomViewerElementPath::LINE_SEGMENT_TYPE);

    // Assert
    EXPECT_STREQ(path.c_str(), "wad.contents.Levels.E1M1.Bsp2D.segs.seg[202]");
    ASSERT_TRUE(selection != NULL);
    EXPECT_STREQ(selection->getLump().c_str(), "E1M1");
    EXPECT_EQ(selection->getLineSegment(), 202);
    delete selection;
}

TEST(DoomViewerElementPathTest, given_leaf_when_pathMade_then_leafOfGivesItBack)
{
    // Action
    const String path = DoomViewerElementPath::pathOfLeaf("E1M1", 59);
    DoomViewerLeafSelection* selection =
        DoomViewerElementPath::leafOf(path, DoomViewerElementPath::LEAF_TYPE);

    // Assert
    EXPECT_STREQ(path.c_str(), "wad.contents.Levels.E1M1.Bsp2D.subSectors.subSector[59]");
    ASSERT_TRUE(selection != NULL);
    EXPECT_EQ(selection->getLeaf(), 59);
    delete selection;
}


TEST(DoomViewerElementPathTest, given_pathsInFolders_when_parsed_then_theirLumpsWithoutTheFolder)
{
    // Arrange
    const char* map = "wad.contents.Levels.E1M3";
    const char* flat = "wad.contents.FlatTextures.FLOOR4_8";
    const char* wallPatch = "wad.contents.WallTextures.DOOR2_1";

    // Action
    const String mapLump = DoomViewerElementPath::lumpOf(map);
    const String flatLump = DoomViewerElementPath::lumpOf(flat);
    const String wallPatchLump = DoomViewerElementPath::lumpOf(wallPatch);

    // Assert
    EXPECT_STREQ(mapLump.c_str(), "E1M3");
    EXPECT_STREQ(flatLump.c_str(), "FLOOR4_8");
    EXPECT_STREQ(wallPatchLump.c_str(), "DOOR2_1");
    EXPECT_TRUE(DoomViewerElementPath::lumpOf("wad.contents.Levels").isEmpty());
    EXPECT_TRUE(DoomViewerElementPath::thingOf("wad.contents.E1M1.things", "DoomMapThing[]") == NULL);
    EXPECT_TRUE(DoomViewerElementPath::vertexOf("wad.contents.E1M1.Geometry.vertices", "Vector2Di[]") == NULL);
    EXPECT_TRUE(DoomViewerElementPath::thingOf("wad.contents.FlatTextures.E1M1.things", "DoomMapThing[]") == NULL);
}

TEST(DoomViewerElementPathTest, given_pathsOfTextures_when_parsed_then_theLumpOfTheTexture)
{
    // Action and assert: a flat, a patch of the walls, a sprite, a picture of the HUD or the GUI, a character of
    // the font, or anything inside them; nothing else
    EXPECT_STREQ(DoomViewerElementPath::textureLumpOf("wad.contents.FlatTextures.NUKAGE2").c_str(), "NUKAGE2");
    EXPECT_STREQ(DoomViewerElementPath::textureLumpOf("wad.contents.WallTextures.WALL57_3.column[4]").c_str(),
                 "WALL57_3");
    EXPECT_STREQ(DoomViewerElementPath::textureLumpOf("wad.contents.Sprites.TROOA2A8").c_str(), "TROOA2A8");
    EXPECT_STREQ(DoomViewerElementPath::lumpOf("wad.contents.Sprites.TROOA2A8.column[3]").c_str(), "TROOA2A8");
    EXPECT_TRUE(DoomViewerElementPath::textureLumpOf("wad.contents.FlatTextures").isEmpty());
    EXPECT_STREQ(DoomViewerElementPath::textureLumpOf("wad.contents.HUD.STFST01.column[3]").c_str(), "STFST01");
    EXPECT_STREQ(DoomViewerElementPath::textureLumpOf("wad.contents.GUI.WIMAP0").c_str(), "WIMAP0");
    EXPECT_STREQ(DoomViewerElementPath::textureLumpOf("wad.contents.FONT.STCFN065").c_str(), "STCFN065");
    EXPECT_TRUE(DoomViewerElementPath::textureLumpOf("wad.contents.Sprites").isEmpty());
    EXPECT_TRUE(DoomViewerElementPath::textureLumpOf("wad.contents.HUD").isEmpty());
    EXPECT_TRUE(DoomViewerElementPath::textureLumpOf("wad.contents.PLAYPAL").isEmpty());
    EXPECT_TRUE(DoomViewerElementPath::textureLumpOf("wad.contents.Levels.E1M1").isEmpty());
}

TEST(DoomViewerElementPathTest, given_pathsOfWallTextures_when_parsed_then_theLumpTheTextureAndThePatch)
{
    // Arrange
    const char* const paths[] = { "wad.contents.Patches.TEXTURE2", "wad.contents.Patches.TEXTURE2.textures",
        "wad.contents.Patches.TEXTURE2.offsets", "wad.contents.Patches.TEXTURE2.textureCount",
        "wad.contents.Patches.TEXTURE2.offsets.offset[7]", "wad.contents.Patches.TEXTURE2.textures.texture[7]",
        "wad.contents.Patches.TEXTURE2.textures.texture[7].width",
        "wad.contents.Patches.TEXTURE2.textures.texture[7].patches",
        "wad.contents.Patches.TEXTURE2.textures.texture[7].patches.patch[3]",
        "wad.contents.Patches.TEXTURE2.textures.texture[7].patches.patch[3].patchIndex" };
    const int textures[] = { 0, 0, 0, 0, 7, 7, 7, 7, 7, 7 };
    const int patches[] = { -1, -1, -1, -1, -1, -1, -1, -1, 3, 3 };

    int i;

    for ( i = 0; i < 10; i++ ) {
        // Action
        DoomViewerTextureSelection* selection = DoomViewerElementPath::textureOf(paths[i]);

        // Assert
        ASSERT_TRUE(selection != NULL);
        EXPECT_STREQ(selection->getLump().c_str(), "TEXTURE2");
        EXPECT_EQ(selection->getTexture(), textures[i]);
        EXPECT_EQ(selection->getPatch(), patches[i]);
        delete selection;
    }
    EXPECT_TRUE(DoomViewerElementPath::textureOf("wad.contents.Patches.PNAMES.names.patchName[3]") == NULL);
    EXPECT_TRUE(DoomViewerElementPath::textureOf("wad.contents.Patches") == NULL);
    EXPECT_TRUE(DoomViewerElementPath::textureOf("wad.contents.WallTextures.WALL00_3") == NULL);
    EXPECT_STREQ(DoomViewerElementPath::lumpOf(paths[5]).c_str(), "TEXTURE2");
    EXPECT_TRUE(DoomViewerElementPath::lumpOf("wad.contents.Patches").isEmpty());
}

TEST(DoomViewerElementPathTest, given_pathsOfSounds_when_parsed_then_theLumpOfTheSound)
{
    // Action and assert: a digitized sound, one of the PC speaker or anything inside them; nothing else
    EXPECT_STREQ(DoomViewerElementPath::soundOf("wad.contents.Sounds.DSPISTOL").c_str(), "DSPISTOL");
    EXPECT_STREQ(DoomViewerElementPath::soundOf("wad.contents.Sounds.DSPISTOL[1]").c_str(), "DSPISTOL");
    EXPECT_STREQ(DoomViewerElementPath::soundOf("wad.contents.Sounds.DSPISTOL[1].samples").c_str(), "DSPISTOL");
    EXPECT_STREQ(DoomViewerElementPath::soundOf("wad.contents.Sounds.DPPISTOL").c_str(), "DPPISTOL");
    EXPECT_STREQ(DoomViewerElementPath::soundOf("wad.contents.Sounds.DSPISTOL.sound.samples").c_str(), "DSPISTOL");
    EXPECT_STREQ(DoomViewerElementPath::lumpOf("wad.contents.Sounds.DSPISTOL.sound.sampleRate").c_str(),
                 "DSPISTOL");
    EXPECT_TRUE(DoomViewerElementPath::lumpOf("wad.contents.Sounds").isEmpty());
    EXPECT_TRUE(DoomViewerElementPath::soundOf("wad.contents.Sounds").isEmpty());
    EXPECT_TRUE(DoomViewerElementPath::soundOf("wad.contents.DSPISTOL").isEmpty());
    EXPECT_TRUE(DoomViewerElementPath::soundOf("wad.contents.Sprites.TROOA2A8").isEmpty());
    EXPECT_TRUE(DoomViewerElementPath::textureLumpOf("wad.contents.Sounds.DSPISTOL").isEmpty());
}

TEST(DoomViewerElementPathTest, given_pathsOfInstruments_when_parsed_then_theInstrumentAndItsPart)
{
    // Arrange
    const char* const wholePaths[4] = {"wad.contents.GENMIDI", "wad.contents.GENMIDI.header",
                                       "wad.contents.GENMIDI.instruments", "wad.contents.GENMIDI.names"};
    const char* const partPaths[6] = {
        "wad.contents.GENMIDI.instruments.instrument[130]",
        "wad.contents.GENMIDI.instruments.instrument[130].voices.voice[1]",
        "wad.contents.GENMIDI.instruments.instrument[130].voices.voice[1].modulator",
        "wad.contents.GENMIDI.instruments.instrument[130].voices.voice[1].carrier.waveform",
        "wad.contents.GENMIDI.instruments.instrument[130].voices.voice[1].feedback",
        "wad.contents.GENMIDI.instruments.instrument[130].voices.voice[1].noteOffset"};
    int i;

    // Assert
    for ( i = 0; i < 4; i++ ) {
        DoomViewerInstrumentSelection* selection = DoomViewerElementPath::instrumentOf(wholePaths[i]);
        ASSERT_TRUE(selection != NULL);
        EXPECT_EQ(selection->getInstrument(), -1);
        delete selection;
    }
    for ( i = 0; i < 6; i++ ) {
        DoomViewerInstrumentSelection* selection = DoomViewerElementPath::instrumentOf(partPaths[i]);
        ASSERT_TRUE(selection != NULL);
        EXPECT_STREQ(selection->getLump().c_str(), "GENMIDI");
        EXPECT_EQ(selection->getInstrument(), 130);
        EXPECT_STREQ(DoomViewerElementPath::pathOfInstrument("GENMIDI", 130, selection->getPart()).c_str(),
                     partPaths[i]);
        delete selection;
    }
    DoomViewerInstrumentSelection* named =
        DoomViewerElementPath::instrumentOf("wad.contents.GENMIDI.names.instrumentName[7]");
    DoomViewerInstrumentSelection* flags =
        DoomViewerElementPath::instrumentOf("wad.contents.GENMIDI.instruments.instrument[130].flags");
    ASSERT_TRUE(named != NULL);
    ASSERT_TRUE(flags != NULL);
    EXPECT_EQ(named->getInstrument(), 7);
    EXPECT_EQ(flags->getInstrument(), 130);
    EXPECT_TRUE(DoomViewerElementPath::instrumentOf("wad.contents.MIDI.D_E1M1") == NULL);
    EXPECT_TRUE(DoomViewerElementPath::instrumentOf("wad.contents.PLAYPAL") == NULL);
    delete named;
    delete flags;
}

TEST(DoomViewerElementPathTest, given_pathsOfMusics_when_parsed_then_theLumpAndTheEvent)
{
    // Action
    DoomViewerMusicSelection* whole = DoomViewerElementPath::musicOf("wad.contents.MIDI.D_E1M1");
    DoomViewerMusicSelection* event =
        DoomViewerElementPath::musicOf("wad.contents.MIDI.D_E1M1[1].track.event[12].key");
    DoomViewerMusicSelection* header =
        DoomViewerElementPath::musicOf("wad.contents.MIDI.D_E1M1.header.instruments");

    // Assert
    ASSERT_TRUE(whole != NULL);
    ASSERT_TRUE(event != NULL);
    ASSERT_TRUE(header != NULL);
    EXPECT_STREQ(whole->getLump().c_str(), "D_E1M1");
    EXPECT_EQ(whole->getEvent(), -1);
    EXPECT_STREQ(event->getLump().c_str(), "D_E1M1");
    EXPECT_EQ(event->getEvent(), 12);
    EXPECT_STREQ(DoomViewerElementPath::pathOfMusicEvent(event->getPath(), 12).c_str(),
                 "wad.contents.MIDI.D_E1M1[1].track.event[12]");
    EXPECT_EQ(header->getEvent(), -1);
    delete whole;
    delete event;
    delete header;
    EXPECT_STREQ(DoomViewerElementPath::lumpOf("wad.contents.MIDI.D_E1M1.track").c_str(), "D_E1M1");
    EXPECT_TRUE(DoomViewerElementPath::lumpOf("wad.contents.MIDI").isEmpty());
    EXPECT_TRUE(DoomViewerElementPath::musicOf("wad.contents.MIDI") == NULL);
    EXPECT_TRUE(DoomViewerElementPath::musicOf("wad.contents.Sounds.DSPISTOL") == NULL);
}

VITRAL_TEST_MAIN()
