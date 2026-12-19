package vsdk.toolkit.gui.viewer.doom;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

/**
The element paths of the palettes of a WAD (`doc/assetViewerContract.md`).
*/
class DoomViewerElementPathTest
{
    /** The lump, palette and color of the selection of a path, or "null". */
    private static String parse(String elementName, String type)
    {
        DoomViewerPaletteSelection selection = DoomViewerElementPath.paletteOf(elementName, type);
        if ( selection == null ) {
            return "null";
        }
        return selection.getLump() + " " + selection.getPalette() + " " + selection.getColor();
    }

    @Test
    void given_lumpOfPalettes_when_parsed_then_itsFirstPalette()
    {
        // 1. Arrange
        String elementName = "wad.contents.PLAYPAL";

        // Action
        String selection = parse(elementName, "RGBColorPalette[]");
        String otherLump = parse("wad.contents.COLORMAP", "DoomColorMaps");

        // Assert
        assertThat(selection).isEqualTo("PLAYPAL 0 -1");
        assertThat(otherLump).isEqualTo("null");
    }

    @Test
    void given_paletteAndColor_when_parsed_then_theirIndexes()
    {
        // 1. Arrange
        String palette = "wad.contents.PLAYPAL.palette[3]";
        String color = "wad.contents.PLAYPAL.palette[3].color[12]";
        String component = "wad.contents.PLAYPAL.palette[3].color[12].red";

        // Action
        DoomViewerPaletteSelection selection = DoomViewerElementPath.paletteOf(palette, "RGBColorPalette");

        // Assert
        assertThat(selection.getPaletteName()).isEqualTo("palette[3]");
        assertThat(parse(palette, "RGBColorPalette")).isEqualTo("PLAYPAL 3 -1");
        assertThat(parse(color, "RGBPixel")).isEqualTo("PLAYPAL 3 12");
        assertThat(parse(component, "UINT8")).isEqualTo("PLAYPAL 3 12");
    }

    @Test
    void given_otherPaths_when_parsed_then_nothing()
    {
        // 1. Arrange
        String[] paths = {
            "wad", "wad.header", "md2.contents.PLAYPAL.palette[0]", "wad.contents.Levels.E1M1.things[3]",
            "wad.contents.PLAYPAL.palette[x]", "wad.contents.PLAYPAL.palette[0].pixel[1]",
            "wad.contents.PLAYPAL.palette[99999999999]"
        };

        // Action and assert
        for ( String path : paths ) {
            assertThat(parse(path, "RGBColorPalette")).as(path).isEqualTo("null");
        }
    }

    @Test
    void given_lumpOfLightMapsAndMap_when_parsed_then_theirMaps()
    {
        // 1. Arrange
        String lump = "wad.contents.COLORMAP";
        String map = "wad.contents.COLORMAP.colorMap[32]";

        // Action
        DoomViewerColorMapSelection first = DoomViewerElementPath.colorMapOf(lump, "DoomColorMaps");
        DoomViewerColorMapSelection selected = DoomViewerElementPath.colorMapOf(map, "DoomColorMap");

        // Assert
        assertThat(first.getLump()).isEqualTo("COLORMAP");
        assertThat(first.getMap()).isEqualTo(0);
        assertThat(selected.getMap()).isEqualTo(32);
        assertThat(selected.getMapName()).isEqualTo("colorMap[32]");
        assertThat(DoomViewerElementPath.colorMapOf(lump, "RGBColorPalette[]")).isNull();
        assertThat(DoomViewerElementPath.colorMapOf("wad.contents.PLAYPAL.palette[0]", "RGBColorPalette")).isNull();
        assertThat(DoomViewerElementPath.colorMapOf("wad.contents.COLORMAP.colorMap[x]", "DoomColorMap")).isNull();
        assertThat(DoomViewerElementPath.paletteOf(map, "DoomColorMap")).isNull();
    }

    @Test
    void given_lumpOfTextScreen_when_parsed_then_itsLump()
    {
        // Arrange
        String lump = "wad.contents.GUI.ENDOOM";

        // Action
        String screen = DoomViewerElementPath.textScreenOf(lump, "DoomTextScreen");

        // Assert
        assertThat(screen).isEqualTo("ENDOOM");
        assertThat(DoomViewerElementPath.textScreenOf(lump, "textScreen")).isNull();
        assertThat(DoomViewerElementPath.textScreenOf("wad.contents.GUI.ENDOOM.cell[0]", "DoomTextScreen")).isNull();
        assertThat(DoomViewerElementPath.textScreenOf("map.contents.GUI.ENDOOM", "DoomTextScreen")).isNull();
        assertThat(DoomViewerElementPath.textScreenOf("wad.contents.ENDOOM", "DoomTextScreen")).isNull();
        assertThat(DoomViewerElementPath.lumpOf("wad.contents.GUI.ENDOOM")).isEqualTo("ENDOOM");
        assertThat(DoomViewerElementPath.lumpOf("wad.contents.HUD.STFST01.column[3]")).isEqualTo("STFST01");
        assertThat(DoomViewerElementPath.lumpOf("wad.contents.FONT.STCFN065")).isEqualTo("STCFN065");
        assertThat(DoomViewerElementPath.lumpOf("wad.contents.GUI")).isNull();
        assertThat(DoomViewerElementPath.colorMapOf(lump, "DoomTextScreen")).isNull();
    }

    @Test
    void given_demoAndItsCommands_when_parsed_then_theDemoFromTheCommand()
    {
        // Arrange
        String lump = "wad.contents.Demos.DEMO1";
        String field = "wad.contents.Demos.DEMO1.commands.command[42].forwardMove";

        // Action
        DoomViewerDemoSelection whole = DoomViewerElementPath.demoOf(lump, "DoomDemo");
        DoomViewerDemoSelection command = DoomViewerElementPath.demoOf(field, "int8");

        // Assert
        assertThat(whole.getLump()).isEqualTo("DEMO1");
        assertThat(whole.getCommand()).isEqualTo(-1);
        assertThat(command.getLump()).isEqualTo("DEMO1");
        assertThat(command.getCommand()).isEqualTo(42);
        assertThat(DoomViewerElementPath.demoOf(lump, "bytes")).isNull();
        assertThat(DoomViewerElementPath.demoOf("wad.contents.Demos.DEMO1.skill", "uint8")).isNull();
        assertThat(DoomViewerElementPath.demoOf("wad.contents.DEMO1", "DoomDemo")).isNull();
        assertThat(DoomViewerElementPath.demoOf("wad.contents.Demos", "demos")).isNull();
        assertThat(DoomViewerElementPath.lumpOf("wad.contents.Demos.DEMO1.skill")).isEqualTo("DEMO1");
        assertThat(DoomViewerElementPath.lumpOf("wad.contents.Demos")).isNull();
        assertThat(DoomViewerElementPath.lumpOf("wad.header")).isNull();
    }

    @Test
    void given_commandsArray_when_parsed_then_theDemoPlaying()
    {
        // Arrange
        String commands = "wad.contents.Demos.DEMO1.commands";

        // Action
        DoomViewerDemoSelection selection = DoomViewerElementPath.demoOf(commands, "DoomTicCommand[]");

        // Assert
        assertThat(selection.getLump()).isEqualTo("DEMO1");
        assertThat(selection.getCommand()).isEqualTo(-1);
        assertThat(DoomViewerElementPath.demoOf(commands, "bytes")).isNull();
        assertThat(DoomViewerElementPath.demoOf("wad.contents.Demos.DEMO1.endMarker", "DoomTicCommand[]")).isNull();
    }

    @Test
    void given_thingsOfAMap_when_parsed_then_allTheThingsOrOne()
    {
        // Arrange
        String things = "wad.contents.Levels.E1M1.things";
        String field = "wad.contents.Levels.E1M1.things.thing[7].angle";

        // Action
        DoomViewerThingSelection all = DoomViewerElementPath.thingOf(things, "DoomMapThing[]");
        DoomViewerThingSelection one = DoomViewerElementPath.thingOf(field, "int16");

        // Assert
        assertThat(all.getLump()).isEqualTo("E1M1");
        assertThat(all.getThing()).isEqualTo(-1);
        assertThat(one.getLump()).isEqualTo("E1M1");
        assertThat(one.getThing()).isEqualTo(7);
        assertThat(DoomViewerElementPath.thingOf(things, "DoomMap")).isNull();
        assertThat(DoomViewerElementPath.thingOf("wad.contents.Levels.E1M1", "DoomMapThing[]")).isNull();
        assertThat(DoomViewerElementPath.thingOf("wad.contents.Levels.E1M1.Geometry.vertices.vertex[7]", "Vector2Di")).isNull();
        assertThat(DoomViewerElementPath.lumpOf(field)).isEqualTo("E1M1");
    }

    @Test
    void given_verticesOfAMap_when_parsed_then_allTheVerticesOrOne()
    {
        // Arrange
        String vertices = "wad.contents.Levels.E1M1.Geometry.vertices";
        String field = "wad.contents.Levels.E1M1.Geometry.vertices.vertex[7].x";

        // Action
        DoomViewerVertexSelection all = DoomViewerElementPath.vertexOf(vertices, "Vector2Di[]");
        DoomViewerVertexSelection one = DoomViewerElementPath.vertexOf(field, "int16");

        // Assert
        assertThat(all.getLump()).isEqualTo("E1M1");
        assertThat(all.getVertex()).isEqualTo(-1);
        assertThat(one.getLump()).isEqualTo("E1M1");
        assertThat(one.getVertex()).isEqualTo(7);
        assertThat(DoomViewerElementPath.vertexOf(vertices, "DoomMap")).isNull();
        assertThat(DoomViewerElementPath.vertexOf("wad.contents.Levels.E1M1", "Vector2Di[]")).isNull();
        assertThat(DoomViewerElementPath.vertexOf("wad.contents.Levels.E1M1.things.thing[7]", "DoomMapThing")).isNull();
        assertThat(DoomViewerElementPath.vertexOf("wad.contents.Levels.E1M1.vertices.vertex[7]", "Vector2Di")).isNull();
        assertThat(DoomViewerElementPath.vertexOf("wad.contents.Levels.E1M1.Bsp2D.vertices.vertex[7]", "Vector2Di")).isNull();
    }

    @Test
    void given_linePaths_when_parsed_then_mapAndLine()
    {
        // Arrange
        String lines = "wad.contents.Levels.E1M1.Geometry.lineDefs";
        String field = "wad.contents.Levels.E1M1.Geometry.lineDefs.lineDef[7].flags";

        // Action
        DoomViewerLineSelection all = DoomViewerElementPath.lineOf(lines, "DoomLine[]");
        DoomViewerLineSelection one = DoomViewerElementPath.lineOf(field, "int16");

        // Assert
        assertThat(all.getLump()).isEqualTo("E1M1");
        assertThat(all.getLine()).isEqualTo(-1);
        assertThat(one.getLump()).isEqualTo("E1M1");
        assertThat(one.getLine()).isEqualTo(7);
        assertThat(DoomViewerElementPath.lineOf(lines, "DoomMap")).isNull();
        assertThat(DoomViewerElementPath.lineOf("wad.contents.Levels.E1M1.Geometry.vertices.vertex[7]", "Vector2Di")).isNull();
        assertThat(DoomViewerElementPath.vertexOf(field, "int16")).isNull();
    }

    @Test
    void given_line_when_pathMade_then_lineOfGivesItBack()
    {
        // Action
        String path = DoomViewerElementPath.pathOfLine("E1M1", 7);
        DoomViewerLineSelection selection = DoomViewerElementPath.lineOf(path, DoomViewerElementPath.LINE_TYPE);

        // Assert
        assertThat(path).isEqualTo("wad.contents.Levels.E1M1.Geometry.lineDefs.lineDef[7]");
        assertThat(selection.getLine()).isEqualTo(7);
    }

    @Test
    void given_vertex_when_pathMade_then_vertexOfGivesItBack()
    {
        // Action
        String path = DoomViewerElementPath.pathOfVertex("E1M1", 7);
        DoomViewerVertexSelection selection =
            DoomViewerElementPath.vertexOf(path, DoomViewerElementPath.VERTEX_TYPE);

        // Assert
        assertThat(path).isEqualTo("wad.contents.Levels.E1M1.Geometry.vertices.vertex[7]");
        assertThat(selection.getLump()).isEqualTo("E1M1");
        assertThat(selection.getVertex()).isEqualTo(7);
    }

    @Test
    void given_lineSidePaths_when_parsed_then_mapAndSide()
    {
        // Arrange
        String sides = "wad.contents.Levels.E1M1.Geometry.sideDefs";
        String field = "wad.contents.Levels.E1M1.Geometry.sideDefs.sideDef[7].sector";

        // Action
        DoomViewerLineSideSelection all = DoomViewerElementPath.lineSideOf(sides, "DoomLineSide[]");
        DoomViewerLineSideSelection one = DoomViewerElementPath.lineSideOf(field, "int16");

        // Assert
        assertThat(all.getLump()).isEqualTo("E1M1");
        assertThat(all.getLineSide()).isEqualTo(-1);
        assertThat(one.getLump()).isEqualTo("E1M1");
        assertThat(one.getLineSide()).isEqualTo(7);
        assertThat(DoomViewerElementPath.lineSideOf(sides, "DoomMap")).isNull();
        assertThat(DoomViewerElementPath.lineSideOf("wad.contents.Levels.E1M1.Geometry.lineDefs.lineDef[7]", "DoomLine")).isNull();
        assertThat(DoomViewerElementPath.lineOf(field, "int16")).isNull();
    }

    @Test
    void given_lineSide_when_pathMade_then_lineSideOfGivesItBack()
    {
        // Action
        String path = DoomViewerElementPath.pathOfLineSide("E1M1", 7);
        DoomViewerLineSideSelection selection =
            DoomViewerElementPath.lineSideOf(path, DoomViewerElementPath.LINE_SIDE_TYPE);

        // Assert
        assertThat(path).isEqualTo("wad.contents.Levels.E1M1.Geometry.sideDefs.sideDef[7]");
        assertThat(selection.getLineSide()).isEqualTo(7);
    }

    @Test
    void given_sectorPaths_when_parsed_then_mapAndSector()
    {
        // Arrange
        String sectors = "wad.contents.Levels.E1M1.Geometry.sectors";
        String field = "wad.contents.Levels.E1M1.Geometry.sectors.sector[12].floorFlat";

        // Action
        DoomViewerSectorSelection all = DoomViewerElementPath.sectorOf(sectors, "DoomSector[]");
        DoomViewerSectorSelection one = DoomViewerElementPath.sectorOf(field, "string");

        // Assert
        assertThat(all.getLump()).isEqualTo("E1M1");
        assertThat(all.getSector()).isEqualTo(-1);
        assertThat(one.getLump()).isEqualTo("E1M1");
        assertThat(one.getSector()).isEqualTo(12);
        assertThat(DoomViewerElementPath.sectorOf(sectors, "DoomMap")).isNull();
        assertThat(DoomViewerElementPath.sectorOf("wad.contents.Levels.E1M1.Geometry.sideDefs.sideDef[12]", "DoomLineSide")).isNull();
        assertThat(DoomViewerElementPath.lineSideOf(field, "string")).isNull();
    }

    @Test
    void given_sector_when_pathMade_then_sectorOfGivesItBack()
    {
        // Action
        String path = DoomViewerElementPath.pathOfSector("E1M1", 12);
        DoomViewerSectorSelection selection = DoomViewerElementPath.sectorOf(path, DoomViewerElementPath.SECTOR_TYPE);

        // Assert
        assertThat(path).isEqualTo("wad.contents.Levels.E1M1.Geometry.sectors.sector[12]");
        assertThat(selection.getSector()).isEqualTo(12);
    }

    @Test
    void given_nodePaths_when_parsed_then_mapAndNode()
    {
        // Arrange
        String nodes = "wad.contents.Levels.E1M1.Bsp2D.nodes";
        String field = "wad.contents.Levels.E1M1.Bsp2D.nodes.node[237].partitionOrigin.x";

        // Action
        DoomViewerNodeSelection all = DoomViewerElementPath.nodeOf(nodes, "DoomBspNode[]");
        DoomViewerNodeSelection one = DoomViewerElementPath.nodeOf(field, "int16");

        // Assert
        assertThat(all.getLump()).isEqualTo("E1M1");
        assertThat(all.getNode()).isEqualTo(-1);
        assertThat(one.getLump()).isEqualTo("E1M1");
        assertThat(one.getNode()).isEqualTo(237);
        assertThat(DoomViewerElementPath.nodeOf(nodes, "DoomMap")).isNull();
        assertThat(DoomViewerElementPath.nodeOf("wad.contents.Levels.E1M1.Geometry.sectors.sector[12]", "DoomSector")).isNull();
        assertThat(DoomViewerElementPath.nodeOf("wad.contents.Levels.E1M1.nodes.node[56]", "DoomBspNode")).isNull();
        assertThat(DoomViewerElementPath.sectorOf(field, "int16")).isNull();
    }

    @Test
    void given_node_when_pathMade_then_nodeOfGivesItBack()
    {
        // Action
        String path = DoomViewerElementPath.pathOfNode("E1M1", 237);
        DoomViewerNodeSelection selection = DoomViewerElementPath.nodeOf(path, DoomViewerElementPath.NODE_TYPE);

        // Assert
        assertThat(path).isEqualTo("wad.contents.Levels.E1M1.Bsp2D.nodes.node[237]");
        assertThat(selection.getNode()).isEqualTo(237);
    }

    @Test
    void given_rejectPaths_when_parsed_then_onlyTheMatrixItselfNamesItsMap()
    {
        // Arrange
        String reject = "wad.contents.Levels.E1M1.reject";

        // Action
        String lump = DoomViewerElementPath.sectorReachRejectionOf(reject, "DoomSectorReachRejectionTable");

        // Assert
        assertThat(lump).isEqualTo("E1M1");
        assertThat(DoomViewerElementPath.sectorReachRejectionOf(reject, "bytes")).isNull();
        assertThat(DoomViewerElementPath.sectorReachRejectionOf("wad.contents.Levels.E1M1.reject.bits",
            "DoomSectorReachRejectionTable")).isNull();
        assertThat(DoomViewerElementPath.sectorReachRejectionOf("wad.contents.Levels.E1M1.Geometry.reject",
            "DoomSectorReachRejectionTable")).isNull();
        assertThat(DoomViewerElementPath.sectorOf(reject, "DoomSectorReachRejectionTable")).isNull();
    }

    private static String blockGridOf(String path, String type)
    {
        final DoomViewerBlockGridSelection selection = DoomViewerElementPath.blockGridOf(path, type);
        return selection == null ? null : selection.getLump() + " " + selection.getBlock() + " " +
            selection.getList() + " " + selection.getWord();
    }

    @Test
    void given_blockMapPaths_when_parsed_then_theGridABlockOrAListIsFound()
    {
        // Arrange
        final String blockMap = "wad.contents.Levels.E1M1.blockMap";

        // Assert: the lump, its parts and the header (deeper too) are the whole grid
        assertThat(blockGridOf(blockMap, "DoomLineBlockGrid")).isEqualTo("E1M1 -1 -1 -1");
        assertThat(blockGridOf(blockMap, "bytes")).isNull();
        assertThat(blockGridOf(blockMap + ".header", "blockMapHeader")).isEqualTo("E1M1 -1 -1 -1");
        assertThat(blockGridOf(blockMap + ".header.origin.x", "")).isEqualTo("E1M1 -1 -1 -1");
        assertThat(blockGridOf(blockMap + ".offsets", "blockMapOffsets")).isEqualTo("E1M1 -1 -1 -1");
        assertThat(blockGridOf(blockMap + ".lists", "blockMapLists")).isEqualTo("E1M1 -1 -1 -1");
        // An offset is its block; a list is the list, and a word of it the list with the word
        assertThat(blockGridOf(blockMap + ".offsets.offset[37]", "")).isEqualTo("E1M1 37 -1 -1");
        assertThat(blockGridOf(blockMap + ".lists.list[5]", "blockMapList")).isEqualTo("E1M1 -1 5 -1");
        assertThat(blockGridOf(blockMap + ".lists.list[5].line[2]", "")).isEqualTo("E1M1 -1 5 2");
        // Anything else of the lump is nothing
        assertThat(blockGridOf(blockMap + ".offsets.list[5]", "")).isNull();
        assertThat(blockGridOf(blockMap + ".lists.offset[5]", "")).isNull();
        assertThat(blockGridOf(blockMap + ".lists.list[5].word[2]", "")).isNull();
        assertThat(blockGridOf(blockMap + ".words", "")).isNull();
        assertThat(blockGridOf("wad.contents.Levels.E1M1.reject", "DoomSectorReachRejectionTable")).isNull();
    }

    @Test
    void given_leafPaths_when_parsed_then_lumpAndLeafAreFound()
    {
        // Arrange
        String leaves = "wad.contents.Levels.E1M1.Bsp2D.subSectors";
        String field = "wad.contents.Levels.E1M1.Bsp2D.subSectors.subSector[59].firstSeg";

        // Action
        DoomViewerLeafSelection all = DoomViewerElementPath.leafOf(leaves, "DoomBspLeaf[]");
        DoomViewerLeafSelection one = DoomViewerElementPath.leafOf(field, "int16");

        // Assert
        assertThat(all.getLump()).isEqualTo("E1M1");
        assertThat(all.getLeaf()).isEqualTo(-1);
        assertThat(one.getLump()).isEqualTo("E1M1");
        assertThat(one.getLeaf()).isEqualTo(59);
        assertThat(DoomViewerElementPath.leafOf(leaves, "DoomMap")).isNull();
        assertThat(DoomViewerElementPath.leafOf("wad.contents.Levels.E1M1.Bsp2D.nodes.node[56]", "DoomBspNode")).isNull();
        assertThat(DoomViewerElementPath.nodeOf(field, "int16")).isNull();
    }

    @Test
    void given_lineSegmentPaths_when_parsed_then_lumpAndLineSegmentAreFound()
    {
        // Arrange
        String segs = "wad.contents.Levels.E1M1.Bsp2D.segs";
        String field = "wad.contents.Levels.E1M1.Bsp2D.segs.seg[202].offset";

        // Action
        DoomViewerLineSegmentSelection all = DoomViewerElementPath.lineSegmentOf(segs, "DoomBspLineSegment[]");
        DoomViewerLineSegmentSelection one = DoomViewerElementPath.lineSegmentOf(field, "int16");

        // Assert
        assertThat(all.getLump()).isEqualTo("E1M1");
        assertThat(all.getLineSegment()).isEqualTo(-1);
        assertThat(one.getLump()).isEqualTo("E1M1");
        assertThat(one.getLineSegment()).isEqualTo(202);
        assertThat(DoomViewerElementPath.lineSegmentOf(segs, "DoomMap")).isNull();
        assertThat(DoomViewerElementPath.lineSegmentOf("wad.contents.Levels.E1M1.segs.seg[202]", "DoomBspLineSegment"))
            .isNull();
        assertThat(DoomViewerElementPath.lineSegmentOf("wad.contents.Levels.E1M1.Bsp2D.subSectors.subSector[2]",
            "DoomBspLeaf")).isNull();
    }

    @Test
    void given_lineSegment_when_pathMade_then_lineSegmentOfGivesItBack()
    {
        // Action
        String path = DoomViewerElementPath.pathOfLineSegment("E1M1", 202);
        DoomViewerLineSegmentSelection selection =
            DoomViewerElementPath.lineSegmentOf(path, DoomViewerElementPath.LINE_SEGMENT_TYPE);

        // Assert
        assertThat(path).isEqualTo("wad.contents.Levels.E1M1.Bsp2D.segs.seg[202]");
        assertThat(selection.getLump()).isEqualTo("E1M1");
        assertThat(selection.getLineSegment()).isEqualTo(202);
    }

    @Test
    void given_leaf_when_pathMade_then_leafOfGivesItBack()
    {
        // Action
        String path = DoomViewerElementPath.pathOfLeaf("E1M1", 59);
        DoomViewerLeafSelection selection = DoomViewerElementPath.leafOf(path, DoomViewerElementPath.LEAF_TYPE);

        // Assert
        assertThat(path).isEqualTo("wad.contents.Levels.E1M1.Bsp2D.subSectors.subSector[59]");
        assertThat(selection.getLeaf()).isEqualTo(59);
    }

    @Test
    void given_pathsInFolders_when_parsed_then_theirLumpsWithoutTheFolder()
    {
        // Arrange
        final String map = "wad.contents.Levels.E1M3";
        final String flat = "wad.contents.FlatTextures.FLOOR4_8";
        final String wallPatch = "wad.contents.WallTextures.DOOR2_1";

        // Action
        final String mapLump = DoomViewerElementPath.lumpOf(map);
        final String flatLump = DoomViewerElementPath.lumpOf(flat);
        final String wallPatchLump = DoomViewerElementPath.lumpOf(wallPatch);

        // Assert
        assertThat(mapLump).isEqualTo("E1M3");
        assertThat(flatLump).isEqualTo("FLOOR4_8");
        assertThat(wallPatchLump).isEqualTo("DOOR2_1");
        assertThat(DoomViewerElementPath.lumpOf("wad.contents.Levels")).isNull();
        assertThat(DoomViewerElementPath.thingOf("wad.contents.E1M1.things", "DoomMapThing[]")).isNull();
        assertThat(DoomViewerElementPath.vertexOf("wad.contents.E1M1.Geometry.vertices", "Vector2Di[]")).isNull();
        assertThat(DoomViewerElementPath.thingOf("wad.contents.FlatTextures.E1M1.things", "DoomMapThing[]")).isNull();
    }

    @Test
    void given_pathsOfTextures_when_parsed_then_theLumpOfTheTexture()
    {
        // Action and assert: a flat, a patch of the walls, a sprite, a picture of the HUD or the GUI, a character of
        // the font, or anything inside them; nothing else
        assertThat(DoomViewerElementPath.textureLumpOf("wad.contents.FlatTextures.NUKAGE2")).isEqualTo("NUKAGE2");
        assertThat(DoomViewerElementPath.textureLumpOf("wad.contents.WallTextures.WALL57_3.column[4]"))
            .isEqualTo("WALL57_3");
        assertThat(DoomViewerElementPath.textureLumpOf("wad.contents.Sprites.TROOA2A8")).isEqualTo("TROOA2A8");
        assertThat(DoomViewerElementPath.lumpOf("wad.contents.Sprites.TROOA2A8.column[3]")).isEqualTo("TROOA2A8");
        assertThat(DoomViewerElementPath.textureLumpOf("wad.contents.FlatTextures")).isNull();
        assertThat(DoomViewerElementPath.textureLumpOf("wad.contents.HUD.STFST01.column[3]")).isEqualTo("STFST01");
        assertThat(DoomViewerElementPath.textureLumpOf("wad.contents.GUI.WIMAP0")).isEqualTo("WIMAP0");
        assertThat(DoomViewerElementPath.textureLumpOf("wad.contents.FONT.STCFN065")).isEqualTo("STCFN065");
        assertThat(DoomViewerElementPath.textureLumpOf("wad.contents.Sprites")).isNull();
        assertThat(DoomViewerElementPath.textureLumpOf("wad.contents.HUD")).isNull();
        assertThat(DoomViewerElementPath.textureLumpOf("wad.contents.PLAYPAL")).isNull();
        assertThat(DoomViewerElementPath.textureLumpOf("wad.contents.Levels.E1M1")).isNull();
    }

    @Test
    void given_pathsOfSounds_when_parsed_then_theLumpOfTheSound()
    {
        // Action and assert: a digitized sound, one of the PC speaker or anything inside them; nothing else
        assertThat(DoomViewerElementPath.soundOf("wad.contents.Sounds.DSPISTOL")).isEqualTo("DSPISTOL");
        assertThat(DoomViewerElementPath.soundOf("wad.contents.Sounds.DSPISTOL[1]")).isEqualTo("DSPISTOL");
        assertThat(DoomViewerElementPath.soundOf("wad.contents.Sounds.DSPISTOL[1].samples")).isEqualTo("DSPISTOL");
        assertThat(DoomViewerElementPath.soundOf("wad.contents.Sounds.DPPISTOL")).isEqualTo("DPPISTOL");
        assertThat(DoomViewerElementPath.soundOf("wad.contents.Sounds.DSPISTOL.sound.samples"))
            .isEqualTo("DSPISTOL");
        assertThat(DoomViewerElementPath.lumpOf("wad.contents.Sounds.DSPISTOL.sound.sampleRate"))
            .isEqualTo("DSPISTOL");
        assertThat(DoomViewerElementPath.lumpOf("wad.contents.Sounds")).isNull();
        assertThat(DoomViewerElementPath.soundOf("wad.contents.Sounds")).isNull();
        assertThat(DoomViewerElementPath.soundOf("wad.contents.DSPISTOL")).isNull();
        assertThat(DoomViewerElementPath.soundOf("wad.contents.Sprites.TROOA2A8")).isNull();
        assertThat(DoomViewerElementPath.textureLumpOf("wad.contents.Sounds.DSPISTOL")).isNull();
    }

    @Test
    void given_pathsOfMusics_when_parsed_then_theLumpAndTheEvent()
    {
        // Action
        final DoomViewerMusicSelection whole = DoomViewerElementPath.musicOf("wad.contents.MIDI.D_E1M1");
        final DoomViewerMusicSelection event =
            DoomViewerElementPath.musicOf("wad.contents.MIDI.D_E1M1[1].track.event[12].key");
        final DoomViewerMusicSelection header =
            DoomViewerElementPath.musicOf("wad.contents.MIDI.D_E1M1.header.instruments");

        // Assert
        assertThat(whole.getLump()).isEqualTo("D_E1M1");
        assertThat(whole.getEvent()).isEqualTo(-1);
        assertThat(event.getLump()).isEqualTo("D_E1M1");
        assertThat(event.getEvent()).isEqualTo(12);
        assertThat(DoomViewerElementPath.pathOfMusicEvent(event.getPath(), 12))
            .isEqualTo("wad.contents.MIDI.D_E1M1[1].track.event[12]");
        assertThat(header.getEvent()).isEqualTo(-1);
        assertThat(DoomViewerElementPath.lumpOf("wad.contents.MIDI.D_E1M1.track")).isEqualTo("D_E1M1");
        assertThat(DoomViewerElementPath.lumpOf("wad.contents.MIDI")).isNull();
        assertThat(DoomViewerElementPath.musicOf("wad.contents.MIDI")).isNull();
        assertThat(DoomViewerElementPath.musicOf("wad.contents.Sounds.DSPISTOL")).isNull();
    }

    @Test
    void given_pathsOfInstruments_when_parsed_then_theInstrumentAndItsPart()
    {
        // Arrange
        final String lump = "wad.contents.GENMIDI";
        final String voice = lump + ".instruments.instrument[130].voices.voice[1]";
        final String[] wholePaths = { lump, lump + ".header", lump + ".instruments", lump + ".names" };
        final String[] partPaths = { lump + ".instruments.instrument[130]", voice, voice + ".modulator",
            voice + ".carrier.waveform", voice + ".feedback", voice + ".noteOffset" };

        // Assert
        for ( final String path : wholePaths ) {
            assertThat(DoomViewerElementPath.instrumentOf(path).getInstrument()).isEqualTo(-1);
        }
        for ( final String path : partPaths ) {
            final DoomViewerInstrumentSelection selection = DoomViewerElementPath.instrumentOf(path);
            assertThat(selection.getLump()).isEqualTo("GENMIDI");
            assertThat(selection.getInstrument()).isEqualTo(130);
            assertThat(DoomViewerElementPath.pathOfInstrument("GENMIDI", 130, selection.getPart())).isEqualTo(path);
        }
        assertThat(DoomViewerElementPath.instrumentOf(lump + ".names.instrumentName[7]").getInstrument()).isEqualTo(7);
        assertThat(DoomViewerElementPath.instrumentOf(partPaths[0] + ".flags").getInstrument()).isEqualTo(130);
        assertThat(DoomViewerElementPath.instrumentOf("wad.contents.MIDI.D_E1M1")).isNull();
        assertThat(DoomViewerElementPath.instrumentOf("wad.contents.PLAYPAL")).isNull();
    }

    @Test
    void given_pathsOfWallTextures_when_parsed_then_theLumpTheTextureAndThePatch()
    {
        // Arrange
        final String lump = "wad.contents.Patches.TEXTURE2";
        final String[] paths = { lump, lump + ".textures", lump + ".offsets", lump + ".textureCount",
            lump + ".offsets.offset[7]", lump + ".textures.texture[7]", lump + ".textures.texture[7].width",
            lump + ".textures.texture[7].patches", lump + ".textures.texture[7].patches.patch[3]",
            lump + ".textures.texture[7].patches.patch[3].patchIndex" };
        final int[] textures = { 0, 0, 0, 0, 7, 7, 7, 7, 7, 7 };
        final int[] patches = { -1, -1, -1, -1, -1, -1, -1, -1, 3, 3 };

        for ( int i = 0; i < paths.length; i++ ) {
            // Action
            final DoomViewerTextureSelection selection = DoomViewerElementPath.textureOf(paths[i]);

            // Assert
            assertThat(selection.getLump()).isEqualTo("TEXTURE2");
            assertThat(selection.getTexture()).isEqualTo(textures[i]);
            assertThat(selection.getPatch()).isEqualTo(patches[i]);
        }
        assertThat(DoomViewerElementPath.textureOf("wad.contents.Patches.PNAMES.names.patchName[3]")).isNull();
        assertThat(DoomViewerElementPath.textureOf("wad.contents.Patches")).isNull();
        assertThat(DoomViewerElementPath.textureOf("wad.contents.WallTextures.WALL00_3")).isNull();
        assertThat(DoomViewerElementPath.lumpOf(paths[5])).isEqualTo("TEXTURE2");
        assertThat(DoomViewerElementPath.lumpOf("wad.contents.Patches")).isNull();
    }
}
