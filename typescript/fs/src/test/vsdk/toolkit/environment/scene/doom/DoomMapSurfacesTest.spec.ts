// Translation of cpp/base/src/test/vsdk/toolkit/environment/scene/doom/DoomMapSurfacesTest.cpp
import { afterEach, describe, it, type TestContext } from "vitest";
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { DoomLineFlag } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomLineFlag";
import { DoomSkyBackground } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomSkyBackground";
import { DoomMapSurfaces } from "@vitral/base/vsdk/toolkit/environment/scene/doom/DoomMapSurfaces";
import { DoomSurface } from "@vitral/base/vsdk/toolkit/environment/scene/doom/DoomSurface";
import { DoomMapPersistence } from "@vitral/base/vsdk/toolkit/io/geometry/doom/DoomMapPersistence";
import { WadArchivePersistence } from "@vitral/base/vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence";
import { DoomMapMediaPersistence } from "@vitral/base/vsdk/toolkit/io/image/doom/DoomMapMediaPersistence";
import {
    expectDoubleEq,
    expectEq,
    expectFalse,
    expectGe,
    expectGt,
    expectTrue,
} from "../../../../../../../../base/src/test/vsdk/toolkit/GTestAssertions.js";
import { media, rooms } from "./DoomMapTestScene.js";
import { DoomTestWads } from "../../../io/geometry/doom/wad/DoomTestWads.js";

/**
The tests of DoomMapSurfaces, with their helpers. They live in `@vitral/fs`
because some of them read the WAD files of the tests.
*/
describe("DoomMapSurfacesTest", () => {
    // Each case ends with a turn of the event loop. Vitest chains synchronous cases with microtasks only, so
    // without it the worker would not read Vitest's answers until the whole file ends, and they time out.
    afterEach(() => new Promise<void>((resolve) => setTimeout(resolve, 0)));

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
        expectDoubleEq(column, wall.getTexels().get(corner).x(), "corner " + corner);
        expectDoubleEq(row, wall.getTexels().get(corner).y(), "corner " + corner);
    };

    it("TheSurfacesOfASectorAreItsFlatsAndTheWallsThatFaceIt", () => {
        // Arrange
        const map = rooms(0, "-", 0, false);
        const images = media();

        // Action
        const right = DoomMapSurfaces.ofSector(map, images, 0);
        const left = DoomMapSurfaces.ofSector(map, images, 1);

        // Assert: the right room has its floor, its ceiling and the upper and lower parts of the wall that faces it;
        // the left room only its floor and its ceiling, as nothing of the wall faces it
        expectEq(4, right.getSurfaceCount());
        expectEq(1, surfacesOf(right, "FLOOR").size());
        expectEq(1, surfacesOf(right, "CEIL").size());
        expectEq(1, surfacesOf(right, "UP").size());
        expectEq(1, surfacesOf(right, "LOW").size());
        expectDoubleEq(0.0, surfacesOf(right, "FLOOR").get(0).getVertices().get(0).z(), "floor");
        expectEq(2, left.getSurfaceCount());
        expectDoubleEq(16.0, surfacesOf(left, "FLOOR").get(0).getVertices().get(0).z(), "floor");
        expectDoubleEq(96.0, surfacesOf(left, "CEIL").get(0).getVertices().get(0).z(), "ceiling");
    });

    it("TheMapWithoutASectorHasAllTheOtherSurfaces", () => {
        // Arrange
        const map = rooms(0, "-", 0, false);
        const images = media();

        // Action
        const whole = new DoomMapSurfaces(map, images);
        const withoutRight = DoomMapSurfaces.withoutSector(map, images, 0);
        const withoutLeft = DoomMapSurfaces.withoutSector(map, images, 1);

        // Assert: each one is the whole map less the surfaces of its sector
        expectEq(6, whole.getSurfaceCount());
        expectEq(2, withoutRight.getSurfaceCount());
        expectEq(0, surfacesOf(withoutRight, "UP").size());
        expectDoubleEq(16.0, surfacesOf(withoutRight, "FLOOR").get(0).getVertices().get(0).z(), "floor");
        expectEq(4, withoutLeft.getSurfaceCount());
        expectEq(1, surfacesOf(withoutLeft, "LOW").size());
    });

    it("given_twoRooms_when_surfacesOfSomeSectors_then_theyAreThoseOfEachSectorAndTheRestIsWithout", () => {
        // Arrange
        const map = rooms(0, "-", 0, false);
        const images = media();
        const right = new ArrayList<number>();
        right.add(0);
        const both = new ArrayList<number>();
        both.add(1);
        both.add(0);
        both.add(7);

        // Action
        const ofRight = DoomMapSurfaces.ofSectors(map, images, right);
        const ofBoth = DoomMapSurfaces.ofSectors(map, images, both);
        const withoutRight = DoomMapSurfaces.withoutSectors(map, images, right);
        const withoutBoth = DoomMapSurfaces.withoutSectors(map, images, both);

        // Assert: as ofSector and withoutSector for one sector; a sector out of the map is ignored
        expectEq(4, ofRight.getSurfaceCount());
        expectEq(6, ofBoth.getSurfaceCount());
        expectEq(2, withoutRight.getSurfaceCount());
        expectEq(0, withoutBoth.getSurfaceCount());
    });

    it("TheSurfacesOfSomeLeavesAreTheirFlatsAndTheWallsOfTheirSegs", () => {
        // Arrange: the leaf 0 is the right room, with the seg that faces it
        const map = rooms(0, "-", 0, false);
        const images = media();
        const right = new ArrayList<number>();
        right.add(0);
        const both = new ArrayList<number>();
        both.add(0);
        both.add(1);

        // Action
        const ofRight = DoomMapSurfaces.ofLeaves(map, images, right);
        const withoutRight = DoomMapSurfaces.withoutLeaves(map, images, right);
        const withoutBoth = DoomMapSurfaces.withoutLeaves(map, images, both);

        // Assert: as the sector of the right room, and the rest of the map
        expectEq(4, ofRight.getSurfaceCount());
        expectEq(1, surfacesOf(ofRight, "UP").size());
        expectEq(1, surfacesOf(ofRight, "LOW").size());
        expectEq(2, withoutRight.getSurfaceCount());
        expectDoubleEq(16.0, surfacesOf(withoutRight, "FLOOR").get(0).getVertices().get(0).z(), "floor");
        expectEq(0, withoutBoth.getSurfaceCount());
    });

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
            expectDoubleEq(floor.getVertices().get(i).x(), floor.getTexels().get(i).x());
            expectDoubleEq(-floor.getVertices().get(i).y(), floor.getTexels().get(i).y());
        }
        expectTrue(floor.isFlat());
    });

    /**
    The map markers of a WAD file of the tests, with their names; none when the file is not there. It is read
    when the cases are collected, so that each map is a case of its own: a whole WAD in one case blocks the
    worker for about a minute, longer than Vitest waits for its answers.
    */
    const mapsOf = (fileName: string): Array<{ name: string; marker: number }> => {
        const input = DoomTestWads.open(DoomTestWads.pathOf(fileName));
        if (input === null) {
            return [];
        }
        const directory = WadArchivePersistence.importDirectory(input);
        const markers = DoomMapPersistence.findMaps(directory);
        const maps: Array<{ name: string; marker: number }> = [];
        for (let m = 0; m < markers.size(); m++) {
            maps.push({ name: directory.getLump(markers.get(m)).getName(), marker: markers.get(m) });
        }
        input.close();
        return maps;
    };

    /**
    The surfaces of a map of a WAD file of the tests have their images
    */
    const expectTheSurfacesHaveTheirImages = (context: TestContext, fileName: string, marker: number): void => {
        // Arrange
        const input = DoomTestWads.open(DoomTestWads.pathOf(fileName));
        if (input === null) {
            context.skip(DoomTestWads.notFound(fileName));
        }
        const directory = WadArchivePersistence.importDirectory(input);

        // Action
        const map = DoomMapPersistence.importMap(input, directory, marker, new DoomSkyBackground("F_SKY1", "SKY1"));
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
        input.close();
    };

    /**
    One case per map of a WAD file of the tests, or one skipped case when the file is not there
    */
    const itForEveryMapOf = (caseName: string, fileName: string): void => {
        const maps = mapsOf(fileName);
        if (maps.length === 0) {
            it(caseName, (context: TestContext) => {
                context.skip(DoomTestWads.notFound(fileName));
            });
            return;
        }
        it.for(maps)(
            caseName + " $name",
            ({ marker }, context: TestContext) => {
                expectTheSurfacesHaveTheirImages(context, fileName, marker);
            },
            60000,
        );
    };

    itForEveryMapOf("TheSurfacesOfTheMapsOfTheDoomWadHaveTheirImages", "doom.wad");
    itForEveryMapOf("TheSurfacesOfTheMapsOfTheSharewareWadHaveTheirImages", "doomShareware.wad");
});
