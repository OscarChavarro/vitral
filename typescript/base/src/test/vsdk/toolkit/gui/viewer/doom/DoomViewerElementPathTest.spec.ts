// Port of java/base/src/test/vsdk/toolkit/gui/viewer/doom/DoomViewerElementPathTest.java
import { describe, expect, it } from "vitest";
import { DoomViewerElementPath } from "vsdk/toolkit/gui/viewer/doom/DoomViewerElementPath.js";

/** The lump, palette and color of the selection of a path, or "null". */
function parse(elementName: string, type: string): string {
    const selection = DoomViewerElementPath.paletteOf(elementName, type);
    if (selection === null) {
        return "null";
    }
    return selection.getLump() + " " + String(selection.getPalette()) + " " + String(selection.getColor());
}

/**
The element paths of the palettes of a WAD (`doc/assetViewerContract.md`).
*/
describe("DoomViewerElementPathTest", () => {
    it("given_lumpOfPalettes_when_parsed_then_itsFirstPalette", () => {
        // 1. Arrange
        const elementName = "wad.contents.PLAYPAL";

        // Action
        const selection = parse(elementName, "RGBColorPalette[]");
        const otherLump = parse("wad.contents.COLORMAP", "DoomColorMaps");

        // Assert
        expect(selection).toBe("PLAYPAL 0 -1");
        expect(otherLump).toBe("null");
    });

    it("given_paletteAndColor_when_parsed_then_theirIndexes", () => {
        // 1. Arrange
        const palette = "wad.contents.PLAYPAL.palette[3]";
        const color = "wad.contents.PLAYPAL.palette[3].color[12]";
        const component = "wad.contents.PLAYPAL.palette[3].color[12].red";

        // Action
        const selection = DoomViewerElementPath.paletteOf(palette, "RGBColorPalette");

        // Assert
        expect(selection!.getPaletteName()).toBe("palette[3]");
        expect(parse(palette, "RGBColorPalette")).toBe("PLAYPAL 3 -1");
        expect(parse(color, "RGBPixel")).toBe("PLAYPAL 3 12");
        expect(parse(component, "UINT8")).toBe("PLAYPAL 3 12");
    });

    it("given_otherPaths_when_parsed_then_nothing", () => {
        // 1. Arrange
        const paths = [
            "wad",
            "wad.header",
            "md2.contents.PLAYPAL.palette[0]",
            "wad.contents.Levels.E1M1.things[3]",
            "wad.contents.PLAYPAL.palette[x]",
            "wad.contents.PLAYPAL.palette[0].pixel[1]",
            "wad.contents.PLAYPAL.palette[99999999999]",
        ];

        // Action and assert
        for (const path of paths) {
            expect(parse(path, "RGBColorPalette"), path).toBe("null");
        }
    });

    it("given_lumpOfLightMapsAndMap_when_parsed_then_theirMaps", () => {
        // 1. Arrange
        const lump = "wad.contents.COLORMAP";
        const map = "wad.contents.COLORMAP.colorMap[32]";

        // Action
        const first = DoomViewerElementPath.colorMapOf(lump, "DoomColorMaps")!;
        const selected = DoomViewerElementPath.colorMapOf(map, "DoomColorMap")!;

        // Assert
        expect(first.getLump()).toBe("COLORMAP");
        expect(first.getMap()).toBe(0);
        expect(selected.getMap()).toBe(32);
        expect(selected.getMapName()).toBe("colorMap[32]");
        expect(DoomViewerElementPath.colorMapOf(lump, "RGBColorPalette[]")).toBeNull();
        expect(DoomViewerElementPath.colorMapOf("wad.contents.PLAYPAL.palette[0]", "RGBColorPalette")).toBeNull();
        expect(DoomViewerElementPath.colorMapOf("wad.contents.COLORMAP.colorMap[x]", "DoomColorMap")).toBeNull();
        expect(DoomViewerElementPath.paletteOf(map, "DoomColorMap")).toBeNull();
    });

    it("given_lumpOfTextScreen_when_parsed_then_itsLump", () => {
        // Arrange
        const lump = "wad.contents.GUI.ENDOOM";

        // Action
        const screen = DoomViewerElementPath.textScreenOf(lump, "DoomTextScreen");

        // Assert
        expect(screen).toBe("ENDOOM");
        expect(DoomViewerElementPath.textScreenOf(lump, "textScreen")).toBeNull();
        expect(DoomViewerElementPath.textScreenOf("wad.contents.GUI.ENDOOM.cell[0]", "DoomTextScreen")).toBeNull();
        expect(DoomViewerElementPath.textScreenOf("map.contents.GUI.ENDOOM", "DoomTextScreen")).toBeNull();
        expect(DoomViewerElementPath.textScreenOf("wad.contents.ENDOOM", "DoomTextScreen")).toBeNull();
        expect(DoomViewerElementPath.lumpOf("wad.contents.GUI.ENDOOM")).toBe("ENDOOM");
        expect(DoomViewerElementPath.lumpOf("wad.contents.HUD.STFST01.column[3]")).toBe("STFST01");
        expect(DoomViewerElementPath.lumpOf("wad.contents.FONT.STCFN065")).toBe("STCFN065");
        expect(DoomViewerElementPath.lumpOf("wad.contents.GUI")).toBeNull();
        expect(DoomViewerElementPath.colorMapOf(lump, "DoomTextScreen")).toBeNull();
    });

    it("given_demoAndItsCommands_when_parsed_then_theDemoFromTheCommand", () => {
        // Arrange
        const lump = "wad.contents.Demos.DEMO1";
        const field = "wad.contents.Demos.DEMO1.commands.command[42].forwardMove";

        // Action
        const whole = DoomViewerElementPath.demoOf(lump, "DoomDemo")!;
        const command = DoomViewerElementPath.demoOf(field, "int8")!;

        // Assert
        expect(whole.getLump()).toBe("DEMO1");
        expect(whole.getCommand()).toBe(-1);
        expect(command.getLump()).toBe("DEMO1");
        expect(command.getCommand()).toBe(42);
        expect(DoomViewerElementPath.demoOf(lump, "bytes")).toBeNull();
        expect(DoomViewerElementPath.demoOf("wad.contents.Demos.DEMO1.skill", "uint8")).toBeNull();
        expect(DoomViewerElementPath.demoOf("wad.contents.DEMO1", "DoomDemo")).toBeNull();
        expect(DoomViewerElementPath.demoOf("wad.contents.Demos", "demos")).toBeNull();
        expect(DoomViewerElementPath.lumpOf("wad.contents.Demos.DEMO1.skill")).toBe("DEMO1");
        expect(DoomViewerElementPath.lumpOf("wad.contents.Demos")).toBeNull();
        expect(DoomViewerElementPath.lumpOf("wad.header")).toBeNull();
    });

    it("given_commandsArray_when_parsed_then_theDemoPlaying", () => {
        // Arrange
        const commands = "wad.contents.Demos.DEMO1.commands";

        // Action
        const selection = DoomViewerElementPath.demoOf(commands, "DoomTicCommand[]")!;

        // Assert
        expect(selection.getLump()).toBe("DEMO1");
        expect(selection.getCommand()).toBe(-1);
        expect(DoomViewerElementPath.demoOf(commands, "bytes")).toBeNull();
        expect(DoomViewerElementPath.demoOf("wad.contents.Demos.DEMO1.endMarker", "DoomTicCommand[]")).toBeNull();
    });

    it("given_thingsOfAMap_when_parsed_then_allTheThingsOrOne", () => {
        // Arrange
        const things = "wad.contents.Levels.E1M1.things";
        const field = "wad.contents.Levels.E1M1.things.thing[7].angle";

        // Action
        const all = DoomViewerElementPath.thingOf(things, "DoomMapThing[]")!;
        const one = DoomViewerElementPath.thingOf(field, "int16")!;

        // Assert
        expect(all.getLump()).toBe("E1M1");
        expect(all.getThing()).toBe(-1);
        expect(one.getLump()).toBe("E1M1");
        expect(one.getThing()).toBe(7);
        expect(DoomViewerElementPath.thingOf(things, "DoomMap")).toBeNull();
        expect(DoomViewerElementPath.thingOf("wad.contents.Levels.E1M1", "DoomMapThing[]")).toBeNull();
        expect(
            DoomViewerElementPath.thingOf("wad.contents.Levels.E1M1.Geometry.vertices.vertex[7]", "Vector2Di"),
        ).toBeNull();
        expect(DoomViewerElementPath.lumpOf(field)).toBe("E1M1");
    });

    it("given_verticesOfAMap_when_parsed_then_allTheVerticesOrOne", () => {
        // Arrange
        const vertices = "wad.contents.Levels.E1M1.Geometry.vertices";
        const field = "wad.contents.Levels.E1M1.Geometry.vertices.vertex[7].x";

        // Action
        const all = DoomViewerElementPath.vertexOf(vertices, "Vector2Di[]")!;
        const one = DoomViewerElementPath.vertexOf(field, "int16")!;

        // Assert
        expect(all.getLump()).toBe("E1M1");
        expect(all.getVertex()).toBe(-1);
        expect(one.getLump()).toBe("E1M1");
        expect(one.getVertex()).toBe(7);
        expect(DoomViewerElementPath.vertexOf(vertices, "DoomMap")).toBeNull();
        expect(DoomViewerElementPath.vertexOf("wad.contents.Levels.E1M1", "Vector2Di[]")).toBeNull();
        expect(DoomViewerElementPath.vertexOf("wad.contents.Levels.E1M1.things.thing[7]", "DoomMapThing")).toBeNull();
        expect(DoomViewerElementPath.vertexOf("wad.contents.Levels.E1M1.vertices.vertex[7]", "Vector2Di")).toBeNull();
        expect(
            DoomViewerElementPath.vertexOf("wad.contents.Levels.E1M1.Bsp2D.vertices.vertex[7]", "Vector2Di"),
        ).toBeNull();
    });

    it("given_linePaths_when_parsed_then_mapAndLine", () => {
        // Arrange
        const lines = "wad.contents.Levels.E1M1.Geometry.lineDefs";
        const field = "wad.contents.Levels.E1M1.Geometry.lineDefs.lineDef[7].flags";

        // Action
        const all = DoomViewerElementPath.lineOf(lines, "DoomLine[]")!;
        const one = DoomViewerElementPath.lineOf(field, "int16")!;

        // Assert
        expect(all.getLump()).toBe("E1M1");
        expect(all.getLine()).toBe(-1);
        expect(one.getLump()).toBe("E1M1");
        expect(one.getLine()).toBe(7);
        expect(DoomViewerElementPath.lineOf(lines, "DoomMap")).toBeNull();
        expect(
            DoomViewerElementPath.lineOf("wad.contents.Levels.E1M1.Geometry.vertices.vertex[7]", "Vector2Di"),
        ).toBeNull();
        expect(DoomViewerElementPath.vertexOf(field, "int16")).toBeNull();
    });

    it("given_line_when_pathMade_then_lineOfGivesItBack", () => {
        // Action
        const path = DoomViewerElementPath.pathOfLine("E1M1", 7);
        const selection = DoomViewerElementPath.lineOf(path, DoomViewerElementPath.LINE_TYPE)!;

        // Assert
        expect(path).toBe("wad.contents.Levels.E1M1.Geometry.lineDefs.lineDef[7]");
        expect(selection.getLine()).toBe(7);
    });

    it("given_vertex_when_pathMade_then_vertexOfGivesItBack", () => {
        // Action
        const path = DoomViewerElementPath.pathOfVertex("E1M1", 7);
        const selection = DoomViewerElementPath.vertexOf(path, DoomViewerElementPath.VERTEX_TYPE)!;

        // Assert
        expect(path).toBe("wad.contents.Levels.E1M1.Geometry.vertices.vertex[7]");
        expect(selection.getLump()).toBe("E1M1");
        expect(selection.getVertex()).toBe(7);
    });

    it("given_lineSidePaths_when_parsed_then_mapAndSide", () => {
        // Arrange
        const sides = "wad.contents.Levels.E1M1.Geometry.sideDefs";
        const field = "wad.contents.Levels.E1M1.Geometry.sideDefs.sideDef[7].sector";

        // Action
        const all = DoomViewerElementPath.lineSideOf(sides, "DoomLineSide[]")!;
        const one = DoomViewerElementPath.lineSideOf(field, "int16")!;

        // Assert
        expect(all.getLump()).toBe("E1M1");
        expect(all.getLineSide()).toBe(-1);
        expect(one.getLump()).toBe("E1M1");
        expect(one.getLineSide()).toBe(7);
        expect(DoomViewerElementPath.lineSideOf(sides, "DoomMap")).toBeNull();
        expect(
            DoomViewerElementPath.lineSideOf("wad.contents.Levels.E1M1.Geometry.lineDefs.lineDef[7]", "DoomLine"),
        ).toBeNull();
        expect(DoomViewerElementPath.lineOf(field, "int16")).toBeNull();
    });

    it("given_lineSide_when_pathMade_then_lineSideOfGivesItBack", () => {
        // Action
        const path = DoomViewerElementPath.pathOfLineSide("E1M1", 7);
        const selection = DoomViewerElementPath.lineSideOf(path, DoomViewerElementPath.LINE_SIDE_TYPE)!;

        // Assert
        expect(path).toBe("wad.contents.Levels.E1M1.Geometry.sideDefs.sideDef[7]");
        expect(selection.getLineSide()).toBe(7);
    });

    it("given_sectorPaths_when_parsed_then_mapAndSector", () => {
        // Arrange
        const sectors = "wad.contents.Levels.E1M1.Geometry.sectors";
        const field = "wad.contents.Levels.E1M1.Geometry.sectors.sector[12].floorFlat";

        // Action
        const all = DoomViewerElementPath.sectorOf(sectors, "DoomSector[]")!;
        const one = DoomViewerElementPath.sectorOf(field, "string")!;

        // Assert
        expect(all.getLump()).toBe("E1M1");
        expect(all.getSector()).toBe(-1);
        expect(one.getLump()).toBe("E1M1");
        expect(one.getSector()).toBe(12);
        expect(DoomViewerElementPath.sectorOf(sectors, "DoomMap")).toBeNull();
        expect(
            DoomViewerElementPath.sectorOf("wad.contents.Levels.E1M1.Geometry.sideDefs.sideDef[12]", "DoomLineSide"),
        ).toBeNull();
        expect(DoomViewerElementPath.lineSideOf(field, "string")).toBeNull();
    });

    it("given_sector_when_pathMade_then_sectorOfGivesItBack", () => {
        // Action
        const path = DoomViewerElementPath.pathOfSector("E1M1", 12);
        const selection = DoomViewerElementPath.sectorOf(path, DoomViewerElementPath.SECTOR_TYPE)!;

        // Assert
        expect(path).toBe("wad.contents.Levels.E1M1.Geometry.sectors.sector[12]");
        expect(selection.getSector()).toBe(12);
    });

    it("given_nodePaths_when_parsed_then_mapAndNode", () => {
        // Arrange
        const nodes = "wad.contents.Levels.E1M1.Bsp2D.nodes";
        const field = "wad.contents.Levels.E1M1.Bsp2D.nodes.node[237].partitionOrigin.x";

        // Action
        const all = DoomViewerElementPath.nodeOf(nodes, "DoomBspNode[]")!;
        const one = DoomViewerElementPath.nodeOf(field, "int16")!;

        // Assert
        expect(all.getLump()).toBe("E1M1");
        expect(all.getNode()).toBe(-1);
        expect(one.getLump()).toBe("E1M1");
        expect(one.getNode()).toBe(237);
        expect(DoomViewerElementPath.nodeOf(nodes, "DoomMap")).toBeNull();
        expect(
            DoomViewerElementPath.nodeOf("wad.contents.Levels.E1M1.Geometry.sectors.sector[12]", "DoomSector"),
        ).toBeNull();
        expect(DoomViewerElementPath.nodeOf("wad.contents.Levels.E1M1.nodes.node[56]", "DoomBspNode")).toBeNull();
        expect(DoomViewerElementPath.sectorOf(field, "int16")).toBeNull();
    });

    it("given_node_when_pathMade_then_nodeOfGivesItBack", () => {
        // Action
        const path = DoomViewerElementPath.pathOfNode("E1M1", 237);
        const selection = DoomViewerElementPath.nodeOf(path, DoomViewerElementPath.NODE_TYPE)!;

        // Assert
        expect(path).toBe("wad.contents.Levels.E1M1.Bsp2D.nodes.node[237]");
        expect(selection.getNode()).toBe(237);
    });

    it("given_rejectPaths_when_parsed_then_onlyTheMatrixItselfNamesItsMap", () => {
        // Arrange
        const reject = "wad.contents.Levels.E1M1.reject";

        // Action
        const lump = DoomViewerElementPath.sectorReachRejectionOf(reject, "DoomSectorReachRejectionTable");

        // Assert
        expect(lump).toBe("E1M1");
        expect(DoomViewerElementPath.sectorReachRejectionOf(reject, "bytes")).toBeNull();
        expect(
            DoomViewerElementPath.sectorReachRejectionOf(
                "wad.contents.Levels.E1M1.reject.bits",
                "DoomSectorReachRejectionTable",
            ),
        ).toBeNull();
        expect(
            DoomViewerElementPath.sectorReachRejectionOf(
                "wad.contents.Levels.E1M1.Geometry.reject",
                "DoomSectorReachRejectionTable",
            ),
        ).toBeNull();
        expect(DoomViewerElementPath.sectorOf(reject, "DoomSectorReachRejectionTable")).toBeNull();
    });

    it("given_blockMapPaths_when_parsed_then_theGridABlockOrAListIsFound", () => {
        // Arrange
        const blockMap = "wad.contents.Levels.E1M1.blockMap";
        const blockGridOf = (path: string, type: string): string | null => {
            const selection = DoomViewerElementPath.blockGridOf(path, type);
            return selection === null
                ? null
                : selection.getLump() +
                      " " +
                      String(selection.getBlock()) +
                      " " +
                      String(selection.getList()) +
                      " " +
                      String(selection.getWord());
        };

        // Assert: the lump, its parts and the header (deeper too) are the whole grid
        expect(blockGridOf(blockMap, "DoomLineBlockGrid")).toBe("E1M1 -1 -1 -1");
        expect(blockGridOf(blockMap, "bytes")).toBeNull();
        expect(blockGridOf(blockMap + ".header", "blockMapHeader")).toBe("E1M1 -1 -1 -1");
        expect(blockGridOf(blockMap + ".header.origin.x", "")).toBe("E1M1 -1 -1 -1");
        expect(blockGridOf(blockMap + ".offsets", "blockMapOffsets")).toBe("E1M1 -1 -1 -1");
        expect(blockGridOf(blockMap + ".lists", "blockMapLists")).toBe("E1M1 -1 -1 -1");
        // An offset is its block; a list is the list, and a word of it the list with the word
        expect(blockGridOf(blockMap + ".offsets.offset[37]", "")).toBe("E1M1 37 -1 -1");
        expect(blockGridOf(blockMap + ".lists.list[5]", "blockMapList")).toBe("E1M1 -1 5 -1");
        expect(blockGridOf(blockMap + ".lists.list[5].line[2]", "")).toBe("E1M1 -1 5 2");
        // Anything else of the lump is nothing
        expect(blockGridOf(blockMap + ".offsets.list[5]", "")).toBeNull();
        expect(blockGridOf(blockMap + ".lists.offset[5]", "")).toBeNull();
        expect(blockGridOf(blockMap + ".lists.list[5].word[2]", "")).toBeNull();
        expect(blockGridOf(blockMap + ".words", "")).toBeNull();
        expect(blockGridOf("wad.contents.Levels.E1M1.reject", "DoomSectorReachRejectionTable")).toBeNull();
    });

    it("given_leafPaths_when_parsed_then_lumpAndLeafAreFound", () => {
        // Arrange
        const leaves = "wad.contents.Levels.E1M1.Bsp2D.subSectors";
        const field = "wad.contents.Levels.E1M1.Bsp2D.subSectors.subSector[59].firstSeg";

        // Action
        const all = DoomViewerElementPath.leafOf(leaves, "DoomBspLeaf[]")!;
        const one = DoomViewerElementPath.leafOf(field, "int16")!;

        // Assert
        expect(all.getLump()).toBe("E1M1");
        expect(all.getLeaf()).toBe(-1);
        expect(one.getLump()).toBe("E1M1");
        expect(one.getLeaf()).toBe(59);
        expect(DoomViewerElementPath.leafOf(leaves, "DoomMap")).toBeNull();
        expect(DoomViewerElementPath.leafOf("wad.contents.Levels.E1M1.Bsp2D.nodes.node[56]", "DoomBspNode")).toBeNull();
        expect(DoomViewerElementPath.nodeOf(field, "int16")).toBeNull();
    });

    it("given_lineSegmentPaths_when_parsed_then_lumpAndLineSegmentAreFound", () => {
        // Arrange
        const segs = "wad.contents.Levels.E1M1.Bsp2D.segs";
        const field = "wad.contents.Levels.E1M1.Bsp2D.segs.seg[202].offset";

        // Action
        const all = DoomViewerElementPath.lineSegmentOf(segs, "DoomBspLineSegment[]")!;
        const one = DoomViewerElementPath.lineSegmentOf(field, "int16")!;

        // Assert
        expect(all.getLump()).toBe("E1M1");
        expect(all.getLineSegment()).toBe(-1);
        expect(one.getLump()).toBe("E1M1");
        expect(one.getLineSegment()).toBe(202);
        expect(DoomViewerElementPath.lineSegmentOf(segs, "DoomMap")).toBeNull();
        expect(
            DoomViewerElementPath.lineSegmentOf("wad.contents.Levels.E1M1.segs.seg[202]", "DoomBspLineSegment"),
        ).toBeNull();
        expect(
            DoomViewerElementPath.lineSegmentOf(
                "wad.contents.Levels.E1M1.Bsp2D.subSectors.subSector[2]",
                "DoomBspLeaf",
            ),
        ).toBeNull();
    });

    it("given_lineSegment_when_pathMade_then_lineSegmentOfGivesItBack", () => {
        // Action
        const path = DoomViewerElementPath.pathOfLineSegment("E1M1", 202);
        const selection = DoomViewerElementPath.lineSegmentOf(path, DoomViewerElementPath.LINE_SEGMENT_TYPE)!;

        // Assert
        expect(path).toBe("wad.contents.Levels.E1M1.Bsp2D.segs.seg[202]");
        expect(selection.getLump()).toBe("E1M1");
        expect(selection.getLineSegment()).toBe(202);
    });

    it("given_leaf_when_pathMade_then_leafOfGivesItBack", () => {
        // Action
        const path = DoomViewerElementPath.pathOfLeaf("E1M1", 59);
        const selection = DoomViewerElementPath.leafOf(path, DoomViewerElementPath.LEAF_TYPE)!;

        // Assert
        expect(path).toBe("wad.contents.Levels.E1M1.Bsp2D.subSectors.subSector[59]");
        expect(selection.getLeaf()).toBe(59);
    });

    it("given_pathsInFolders_when_parsed_then_theirLumpsWithoutTheFolder", () => {
        // 1. Arrange
        const map = "wad.contents.Levels.E1M3";
        const flat = "wad.contents.FlatTextures.FLOOR4_8";
        const wallPatch = "wad.contents.WallTextures.DOOR2_1";

        // Action
        const mapLump = DoomViewerElementPath.lumpOf(map);
        const flatLump = DoomViewerElementPath.lumpOf(flat);
        const wallPatchLump = DoomViewerElementPath.lumpOf(wallPatch);

        // Assert
        expect(mapLump).toBe("E1M3");
        expect(flatLump).toBe("FLOOR4_8");
        expect(wallPatchLump).toBe("DOOR2_1");
        expect(DoomViewerElementPath.lumpOf("wad.contents.Levels")).toBeNull();
        expect(DoomViewerElementPath.thingOf("wad.contents.E1M1.things", "DoomMapThing[]")).toBeNull();
        expect(DoomViewerElementPath.vertexOf("wad.contents.E1M1.Geometry.vertices", "Vector2Di[]")).toBeNull();
        expect(DoomViewerElementPath.thingOf("wad.contents.FlatTextures.E1M1.things", "DoomMapThing[]")).toBeNull();
    });
    it("given_pathsOfTextures_when_parsed_then_theLumpOfTheTexture", () => {
        // Action and assert: a flat, a patch of the walls, a sprite, a picture of the HUD or the GUI, a character of
        // the font, or anything inside them; nothing else
        expect(DoomViewerElementPath.textureLumpOf("wad.contents.FlatTextures.NUKAGE2")).toBe("NUKAGE2");
        expect(DoomViewerElementPath.textureLumpOf("wad.contents.WallTextures.WALL57_3.column[4]")).toBe("WALL57_3");
        expect(DoomViewerElementPath.textureLumpOf("wad.contents.Sprites.TROOA2A8")).toBe("TROOA2A8");
        expect(DoomViewerElementPath.lumpOf("wad.contents.Sprites.TROOA2A8.column[3]")).toBe("TROOA2A8");
        expect(DoomViewerElementPath.textureLumpOf("wad.contents.FlatTextures")).toBeNull();
        expect(DoomViewerElementPath.textureLumpOf("wad.contents.HUD.STFST01.column[3]")).toBe("STFST01");
        expect(DoomViewerElementPath.textureLumpOf("wad.contents.GUI.WIMAP0")).toBe("WIMAP0");
        expect(DoomViewerElementPath.textureLumpOf("wad.contents.FONT.STCFN065")).toBe("STCFN065");
        expect(DoomViewerElementPath.textureLumpOf("wad.contents.Sprites")).toBeNull();
        expect(DoomViewerElementPath.textureLumpOf("wad.contents.HUD")).toBeNull();
        expect(DoomViewerElementPath.textureLumpOf("wad.contents.PLAYPAL")).toBeNull();
        expect(DoomViewerElementPath.textureLumpOf("wad.contents.Levels.E1M1")).toBeNull();
    });

    it("given_pathsOfSounds_when_parsed_then_theLumpOfTheSound", () => {
        // Action and assert: a digitized sound, one of the PC speaker or anything inside them; nothing else
        expect(DoomViewerElementPath.soundOf("wad.contents.Sounds.DSPISTOL")).toBe("DSPISTOL");
        expect(DoomViewerElementPath.soundOf("wad.contents.Sounds.DSPISTOL[1]")).toBe("DSPISTOL");
        expect(DoomViewerElementPath.soundOf("wad.contents.Sounds.DSPISTOL[1].samples")).toBe("DSPISTOL");
        expect(DoomViewerElementPath.soundOf("wad.contents.Sounds.DPPISTOL")).toBe("DPPISTOL");
        expect(DoomViewerElementPath.soundOf("wad.contents.Sounds.DSPISTOL.sound.samples")).toBe("DSPISTOL");
        expect(DoomViewerElementPath.lumpOf("wad.contents.Sounds.DSPISTOL.sound.sampleRate")).toBe("DSPISTOL");
        expect(DoomViewerElementPath.lumpOf("wad.contents.Sounds")).toBeNull();
        expect(DoomViewerElementPath.soundOf("wad.contents.Sounds")).toBeNull();
        expect(DoomViewerElementPath.soundOf("wad.contents.DSPISTOL")).toBeNull();
        expect(DoomViewerElementPath.soundOf("wad.contents.Sprites.TROOA2A8")).toBeNull();
        expect(DoomViewerElementPath.textureLumpOf("wad.contents.Sounds.DSPISTOL")).toBeNull();
    });

    it("given_pathsOfMusics_when_parsed_then_theLumpAndTheEvent", () => {
        // Action
        const whole = DoomViewerElementPath.musicOf("wad.contents.MIDI.D_E1M1")!;
        const event = DoomViewerElementPath.musicOf("wad.contents.MIDI.D_E1M1[1].track.event[12].key")!;
        const header = DoomViewerElementPath.musicOf("wad.contents.MIDI.D_E1M1.header.instruments")!;

        // Assert
        expect(whole.getLump()).toBe("D_E1M1");
        expect(whole.getEvent()).toBe(-1);
        expect(event.getLump()).toBe("D_E1M1");
        expect(event.getEvent()).toBe(12);
        expect(DoomViewerElementPath.pathOfMusicEvent(event.getPath(), 12)).toBe(
            "wad.contents.MIDI.D_E1M1[1].track.event[12]",
        );
        expect(header.getEvent()).toBe(-1);
        expect(DoomViewerElementPath.lumpOf("wad.contents.MIDI.D_E1M1.track")).toBe("D_E1M1");
        expect(DoomViewerElementPath.lumpOf("wad.contents.MIDI")).toBeNull();
        expect(DoomViewerElementPath.musicOf("wad.contents.MIDI")).toBeNull();
        expect(DoomViewerElementPath.musicOf("wad.contents.Sounds.DSPISTOL")).toBeNull();
    });

    it("given_pathsOfWallTextures_when_parsed_then_theLumpTheTextureAndThePatch", () => {
        // Arrange
        const lump = "wad.contents.Patches.TEXTURE2";
        const paths: [string, number, number][] = [
            [lump, 0, -1],
            [lump + ".textures", 0, -1],
            [lump + ".offsets", 0, -1],
            [lump + ".textureCount", 0, -1],
            [lump + ".offsets.offset[7]", 7, -1],
            [lump + ".textures.texture[7]", 7, -1],
            [lump + ".textures.texture[7].width", 7, -1],
            [lump + ".textures.texture[7].patches", 7, -1],
            [lump + ".textures.texture[7].patches.patch[3]", 7, 3],
            [lump + ".textures.texture[7].patches.patch[3].patchIndex", 7, 3],
        ];

        for (const [path, texture, patch] of paths) {
            // Action
            const selection = DoomViewerElementPath.textureOf(path)!;

            // Assert
            expect(selection.getLump()).toBe("TEXTURE2");
            expect(selection.getTexture()).toBe(texture);
            expect(selection.getPatch()).toBe(patch);
        }
        expect(DoomViewerElementPath.textureOf("wad.contents.Patches.PNAMES.names.patchName[3]")).toBeNull();
        expect(DoomViewerElementPath.textureOf("wad.contents.Patches")).toBeNull();
        expect(DoomViewerElementPath.textureOf("wad.contents.WallTextures.WALL00_3")).toBeNull();
        expect(DoomViewerElementPath.lumpOf(lump + ".textures.texture[7]")).toBe("TEXTURE2");
        expect(DoomViewerElementPath.lumpOf("wad.contents.Patches")).toBeNull();
    });

    it("given_pathsOfInstruments_when_parsed_then_theInstrumentAndItsPart", () => {
        // Arrange
        const lump = "wad.contents.GENMIDI";
        const voice = lump + ".instruments.instrument[130].voices.voice[1]";
        const wholePaths = [lump, lump + ".header", lump + ".instruments", lump + ".names"];
        const partPaths = [
            lump + ".instruments.instrument[130]",
            voice,
            voice + ".modulator",
            voice + ".carrier.waveform",
            voice + ".feedback",
            voice + ".noteOffset",
        ];

        // Assert
        for (const path of wholePaths) {
            expect(DoomViewerElementPath.instrumentOf(path)!.getInstrument()).toBe(-1);
        }
        for (const path of partPaths) {
            const selection = DoomViewerElementPath.instrumentOf(path)!;
            expect(selection.getLump()).toBe("GENMIDI");
            expect(selection.getInstrument()).toBe(130);
            expect(DoomViewerElementPath.pathOfInstrument("GENMIDI", 130, selection.getPart())).toBe(path);
        }
        expect(DoomViewerElementPath.instrumentOf(lump + ".names.instrumentName[7]")!.getInstrument()).toBe(7);
        expect(DoomViewerElementPath.instrumentOf(partPaths[0]! + ".flags")!.getInstrument()).toBe(130);
        expect(DoomViewerElementPath.instrumentOf("wad.contents.MIDI.D_E1M1")).toBeNull();
        expect(DoomViewerElementPath.instrumentOf("wad.contents.PLAYPAL")).toBeNull();
    });
});
