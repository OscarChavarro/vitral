// Translation of cpp/base/src/test/vsdk/toolkit/environment/scene/doom/DoomMapSurfacesTest.cpp
import { describe, it, type TestContext } from "vitest";
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { Bounds2Di } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Bounds2Di";
import { Vector2Di } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Vector2Di";
import { DoomBspLeaf } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomBspLeaf";
import { DoomBspLineSegment } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomBspLineSegment";
import { DoomBspNode } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomBspNode";
import { DoomLine } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomLine";
import { DoomLineBlockGrid } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomLineBlockGrid";
import { DoomLineFlag } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomLineFlag";
import { DoomLineSide } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomLineSide";
import { DoomMap } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomMap";
import { DoomSector } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomSector";
import { DoomSectorSightTable } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomSectorSightTable";
import { DoomSkyBackground } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomSkyBackground";
import { DoomMapSurfaces } from "@vitral/base/vsdk/toolkit/environment/scene/doom/DoomMapSurfaces";
import { DoomSurface } from "@vitral/base/vsdk/toolkit/environment/scene/doom/DoomSurface";
import { DoomMapPersistence } from "@vitral/base/vsdk/toolkit/io/geometry/doom/DoomMapPersistence";
import { WadArchivePersistence } from "@vitral/base/vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence";
import { DoomMapMediaPersistence } from "@vitral/base/vsdk/toolkit/io/image/doom/DoomMapMediaPersistence";
import { DoomMapMedia } from "@vitral/base/vsdk/toolkit/media/doom/DoomMapMedia";
import { DoomPicture } from "@vitral/base/vsdk/toolkit/media/doom/DoomPicture";
import { RGBColorPalette } from "@vitral/base/vsdk/toolkit/media/RGBColorPalette";
import {
    expectDoubleEq,
    expectEq,
    expectFalse,
    expectGe,
    expectGt,
    expectTrue,
} from "../../../../../../../../base/src/test/vsdk/toolkit/GTestAssertions.js";
import { DoomTestWads } from "../../../io/geometry/doom/wad/DoomTestWads.js";

/**
The tests of DoomMapSurfaces, with their helpers. They live in `@vitral/fs`
because some of them read the WAD files of the tests.
*/
describe("DoomMapSurfacesTest", () => {
    /**
    A picture of width x height texels, all opaque but the rows from hideFrom
    up to hideTo of the column hidden (every row when hideFrom is 0 and hideTo
    the height)
    */
    const picture = (width: number, height: number, hidden = -1, hideFrom = 0, hideTo = 0): DoomPicture => {
        const indexes = new ArrayList<number>();
        const opaque = new ArrayList<number>();
        for (let y = 0; y < height; y++) {
            for (let x = 0; x < width; x++) {
                indexes.add(1);
                opaque.add(x === hidden && y >= hideFrom && y < hideTo ? 0 : 1);
            }
        }
        return new DoomPicture(width, height, 0, 0, indexes, opaque);
    };

    /**
    The textures UP (16 x 64), LOW (16 x 32) and MASK (4 x 8: its column 1 is
    transparent, and its column 2 has a hole in the rows 2 and 3), and the
    flats FLOOR and CEIL
    */
    const media = (): DoomMapMedia => {
        const textureNames = new ArrayList<string>();
        const textures = new ArrayList<DoomPicture>();
        textureNames.add("UP");
        textures.add(picture(16, 64));
        textureNames.add("LOW");
        textures.add(picture(16, 32));
        textureNames.add("MASK");
        const hidden = picture(4, 8, 1, 0, 8);
        const indexes = new ArrayList<number>();
        const opaque = new ArrayList<number>();
        for (let y = 0; y < 8; y++) {
            for (let x = 0; x < 4; x++) {
                indexes.add(1);
                opaque.add(hidden.isOpaque(x, y) && !(x === 2 && (y === 2 || y === 3)) ? 1 : 0);
            }
        }
        textures.add(new DoomPicture(4, 8, 0, 0, indexes, opaque));
        const flatNames = new ArrayList<string>();
        const flats = new ArrayList<DoomPicture>();
        flatNames.add("FLOOR");
        flats.add(picture(64, 64));
        flatNames.add("CEIL");
        flats.add(picture(64, 64));
        return new DoomMapMedia(new RGBColorPalette(), textureNames, textures, flatNames, flats, picture(256, 128));
    };

    /**
    Two rooms split by the line x = 64 from (64, 0) to (64, 128): the room of
    the right (sector 0) has its floor at 0 and its ceiling at 128, the room of
    the left (sector 1) at 16 and 96. The side of sector 0 faces the left room:
    its textures are UP, LOW and the middle texture given, with an offset
    (8, rowOffset). The ceiling of sector 1 may be the sky.
    */
    const rooms = (flags: number, middle: string, rowOffset: number, skyAbove: boolean): DoomMap => {
        const vertices = new ArrayList<Vector2Di>();
        vertices.add(new Vector2Di(0, 0));
        vertices.add(new Vector2Di(64, 0));
        vertices.add(new Vector2Di(128, 0));
        vertices.add(new Vector2Di(128, 128));
        vertices.add(new Vector2Di(64, 128));
        vertices.add(new Vector2Di(0, 128));
        const sectors = new ArrayList<DoomSector>();
        sectors.add(new DoomSector(0, 128, "FLOOR", skyAbove ? "F_SKY1" : "CEIL", 160, 0, 0));
        sectors.add(new DoomSector(16, 96, "FLOOR", skyAbove ? "F_SKY1" : "CEIL", 160, 0, 0));
        const sides = new ArrayList<DoomLineSide>();
        sides.add(new DoomLineSide(new Vector2Di(8, rowOffset), "UP", "LOW", middle, 0));
        sides.add(new DoomLineSide(new Vector2Di(0, 0), "-", "-", "-", 1));
        const lines = new ArrayList<DoomLine>();
        lines.add(new DoomLine(1, 4, DoomLineFlag.TWO_SIDED.getMask() | flags, 0, 0, 0, 1));
        const segs = new ArrayList<DoomBspLineSegment>();
        segs.add(new DoomBspLineSegment(1, 4, 0x4000, 0, 0, 0));
        segs.add(new DoomBspLineSegment(4, 1, -0x4000, 0, 1, 0));
        const subSectors = new ArrayList<DoomBspLeaf>();
        subSectors.add(new DoomBspLeaf(1, 0));
        subSectors.add(new DoomBspLeaf(1, 1));
        const nodes = new ArrayList<DoomBspNode>();
        nodes.add(
            new DoomBspNode(
                new Vector2Di(64, 0),
                new Vector2Di(0, 128),
                new Bounds2Di(new Vector2Di(64, 0), new Vector2Di(128, 128)),
                new Bounds2Di(new Vector2Di(0, 0), new Vector2Di(64, 128)),
                0 | DoomBspNode.LEAF_FLAG,
                1 | DoomBspNode.LEAF_FLAG,
            ),
        );
        const blockWords = new ArrayList<number>();
        const rejectBytes = new ArrayList<number>();
        return new DoomMap(
            "TEST",
            new DoomSkyBackground("F_SKY1", "SKY1"),
            vertices,
            sectors,
            sides,
            lines,
            segs,
            subSectors,
            nodes,
            new DoomLineBlockGrid(blockWords),
            new DoomSectorSightTable(2, rejectBytes),
        );
    };

    /**
    The surfaces of the image, in order
    */
    const surfacesOf = (surfaces: DoomMapSurfaces, image: string): ArrayList<DoomSurface> => {
        const found = new ArrayList<DoomSurface>();
        for (let i = 0; i < surfaces.getSurfaceCount(); i++) {
            if (surfaces.getSurface(i).getImage() === image) {
                found.add(surfaces.getSurface(i));
            }
        }
        return found;
    };

    /**
    The vertex and the texel of a quad of a wall: 0 and 1 at its bottom, from its start, 2 and 3 at its top
    */
    const expectCorner = (wall: DoomSurface, corner: number, z: number, column: number, row: number): void => {
        expectDoubleEq(z, wall.getVertices().get(corner).z(), "corner " + corner);
        expectDoubleEq(column, wall.getTexels().get(corner).x, "corner " + corner);
        expectDoubleEq(row, wall.getTexels().get(corner).y, "corner " + corner);
    };

    it("PegsTheUpperAndTheLowerPartsAsTheEngine", () => {
        // Arrange
        const images = media();

        // Action
        const surfaces = new DoomMapSurfaces(rooms(0, "-", 4, false), images);

        // Assert: the upper part stands on the ceiling behind (96 + 64), the lower
        // part starts at the floor behind (16), both 4 rows down; the line is 128
        // long and starts at the column 8
        const upper = surfacesOf(surfaces, "UP");
        const lower = surfacesOf(surfaces, "LOW");
        expectEq(1, upper.size());
        expectEq(1, lower.size());
        expectCorner(upper.get(0), 0, 96.0, 8.0, 68.0);
        expectCorner(upper.get(0), 2, 128.0, 136.0, 36.0);
        expectCorner(lower.get(0), 0, 0.0, 8.0, 20.0);
        expectCorner(lower.get(0), 2, 16.0, 136.0, 4.0);
        expectEq(DoomSurface.WALL, upper.get(0).getKind());
        // Along the y axis, a bit brighter than the sector
        expectEq(160 + DoomMapSurfaces.WALL_CONTRAST, upper.get(0).getLightLevel());
    });

    it("UnpeggedPartsStartAtTheCeilingInFront", () => {
        // Arrange
        const images = media();

        // Action
        const surfaces = new DoomMapSurfaces(
            rooms(
                DoomLineFlag.UPPER_TEXTURE_UNPEGGED.getMask() | DoomLineFlag.LOWER_TEXTURE_UNPEGGED.getMask(),
                "-",
                0,
                false,
            ),
            images,
        );

        // Assert
        const upper = surfacesOf(surfaces, "UP");
        const lower = surfacesOf(surfaces, "LOW");
        expectEq(1, upper.size());
        expectEq(1, lower.size());
        expectCorner(upper.get(0), 3, 128.0, 8.0, 0.0);
        expectCorner(upper.get(0), 0, 96.0, 8.0, 32.0);
        expectCorner(lower.get(0), 3, 16.0, 8.0, 112.0);
        expectCorner(lower.get(0), 0, 0.0, 8.0, 128.0);
    });

    it("AMaskedTextureIsShownOnceWithItsOpaqueRuns", () => {
        // Arrange
        const images = media();

        // Action: the texture hangs from the lower ceiling (96)
        const surfaces = new DoomMapSurfaces(rooms(0, "MASK", 0, false), images);

        // Assert: columns 8 to 136 of a texture 4 wide: the column 0 of the
        // texture at 8, its column 1 hidden, two runs of its column 2, and its
        // column 3 joined with the column 0 that follows; 8 rows down to 88
        const masked = surfacesOf(surfaces, "MASK");
        expectEq(97, masked.size());
        expectCorner(masked.get(0), 0, 88.0, 8.0, 8.0);
        expectCorner(masked.get(0), 2, 96.0, 9.0, 0.0);
        expectCorner(masked.get(1), 0, 94.0, 10.0, 2.0);
        expectCorner(masked.get(1), 2, 96.0, 11.0, 0.0);
        expectCorner(masked.get(2), 0, 88.0, 10.0, 8.0);
        expectCorner(masked.get(2), 2, 92.0, 11.0, 4.0);
        expectCorner(masked.get(3), 0, 88.0, 11.0, 8.0);
        expectCorner(masked.get(3), 2, 96.0, 13.0, 0.0);
        // The column 13 is 5 map units from the start of the seg, at (64, 0)
        expectDoubleEq(5.0, masked.get(3).getVertices().get(1).y());
    });

    it("AnUnpeggedMaskedTextureStandsOnTheHigherFloorCutToTheOpening", () => {
        // Arrange
        const images = media();

        // Action: from 16 + 8 + 4 down to 16 + 4, the rows 0 to 3 under 24
        const surfaces = new DoomMapSurfaces(
            rooms(DoomLineFlag.LOWER_TEXTURE_UNPEGGED.getMask(), "MASK", 4, false),
            images,
        );

        // Assert
        const masked = surfacesOf(surfaces, "MASK");
        expectGt(masked.size(), 0);
        expectCorner(masked.get(0), 0, 20.0, 8.0, 8.0);
        expectCorner(masked.get(0), 2, 28.0, 9.0, 0.0);
    });

    it("FlatsAreAlignedToTheGridAndTheSkyIsNotDrawn", () => {
        // Arrange
        const images = media();

        // Action
        const plain = new DoomMapSurfaces(rooms(0, "-", 0, false), images);
        const sky = new DoomMapSurfaces(rooms(0, "-", 0, true), images);

        // Assert: a floor and a ceiling for each room; under the sky, no ceilings
        // and no upper part between them
        expectEq(2, surfacesOf(plain, "FLOOR").size());
        expectEq(2, surfacesOf(plain, "CEIL").size());
        expectEq(2, surfacesOf(sky, "FLOOR").size());
        expectEq(0, surfacesOf(sky, "F_SKY1").size());
        expectEq(0, surfacesOf(sky, "UP").size());
        const floors = surfacesOf(plain, "FLOOR");
        const floor = floors.get(0);
        for (let i = 0; i < floor.getVertices().size(); i++) {
            expectDoubleEq(floor.getVertices().get(i).x(), floor.getTexels().get(i).x);
            expectDoubleEq(-floor.getVertices().get(i).y(), floor.getTexels().get(i).y);
        }
        expectTrue(floor.isFlat());
    });

    /**
    The surfaces of every map of a WAD file of the tests have their images
    */
    const expectTheSurfacesHaveTheirImages = (context: TestContext, fileName: string): void => {
        // Arrange
        const path = DoomTestWads.pathOf(fileName);
        const input = DoomTestWads.open(path);
        if (input === null) {
            context.skip(DoomTestWads.notFound(fileName));
        }
        const directory = WadArchivePersistence.importDirectory(input);
        const maps = DoomMapPersistence.findMaps(directory);
        for (let m = 0; m < maps.size(); m++) {
            // Action
            const map = DoomMapPersistence.importMap(
                input,
                directory,
                maps.get(m),
                new DoomSkyBackground("F_SKY1", "SKY1"),
            );
            const images = DoomMapMediaPersistence.importMedia(input, directory, map);
            const surfaces = new DoomMapSurfaces(map, images);

            // Assert: every image named is in the media
            expectGt(surfaces.getSurfaceCount(), 0, map.getName());
            for (let i = 0; i < surfaces.getSurfaceCount(); i++) {
                const surface = surfaces.getSurface(i);
                expectEq(surface.getVertices().size(), surface.getTexels().size());
                expectGe(surface.getVertices().size(), 3);
                if (surface.getImage().length > 0) {
                    const image = surface.isFlat()
                        ? images.getFlat(surface.getImage())
                        : images.getTexture(surface.getImage());
                    expectFalse(image.isEmpty(), map.getName() + " " + surface.getImage());
                }
            }
        }
        input.close();
    };

    it("TheSurfacesOfTheMapsOfTheDoomWadHaveTheirImages", (context: TestContext) => {
        expectTheSurfacesHaveTheirImages(context, "doom.wad");
    }, 300000);

    it("TheSurfacesOfTheMapsOfTheSharewareWadHaveTheirImages", (context: TestContext) => {
        expectTheSurfacesHaveTheirImages(context, "doomShareware.wad");
    }, 300000);
});
