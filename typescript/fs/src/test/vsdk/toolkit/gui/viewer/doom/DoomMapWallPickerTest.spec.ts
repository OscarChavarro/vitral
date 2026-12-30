// Translation of java/base/src/test/vsdk/toolkit/environment/scene/doom/DoomMapWallPickerTest.java
import { describe, it, type TestContext } from "vitest";
import { Vector2Di } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector2Di";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import type { DoomMap } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomMap";
import { DoomSkyBackground } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomSkyBackground";
import { Ray } from "@vitral/base/vsdk/toolkit/environment/geometry/element/Ray";
import { DoomMapSurfaces } from "@vitral/base/vsdk/toolkit/environment/scene/doom/DoomMapSurfaces";
import type { DoomSurface } from "@vitral/base/vsdk/toolkit/environment/scene/doom/DoomSurface";
import { DoomMapWallPicker } from "@vitral/base/vsdk/toolkit/gui/viewer/doom/DoomMapWallPicker";
import { DoomMapPersistence } from "@vitral/base/vsdk/toolkit/io/geometry/doom/DoomMapPersistence";
import { WadArchivePersistence } from "@vitral/base/vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence";
import { DoomMapMediaPersistence } from "@vitral/base/vsdk/toolkit/io/image/doom/DoomMapMediaPersistence";
import { expectEq, expectTrue } from "../../../../../../../../base/src/test/vsdk/toolkit/GTestAssertions.js";
import { media as imagesOfTheRooms, rooms } from "../../../environment/scene/doom/DoomMapTestScene.js";
import { DoomTestWads } from "../../../io/geometry/doom/wad/DoomTestWads.js";

describe("DoomMapWallPickerTest", () => {
    /** The distance along a ray to a surface, or infinity; its polygon is convex */
    const distanceTo = (surface: DoomSurface, ray: Ray): number => {
        const corners = surface.getVertices();
        const first = corners.get(0);
        const normal = corners.get(1).subtract(first).crossProduct(corners.get(2).subtract(first));
        const facing = normal.dotProduct(ray.getDirection());
        const distance = facing === 0 ? -1 : normal.dotProduct(first.subtract(ray.getOrigin())) / facing;
        if (!(distance >= 0)) {
            return Number.POSITIVE_INFINITY;
        }
        const point = ray.getOrigin().add(ray.getDirection().multiply(distance));
        for (let i = 0; i < corners.size(); i++) {
            const along = corners.get((i + 1) % corners.size()).subtract(corners.get(i));
            if (along.crossProduct(point.subtract(corners.get(i))).dotProduct(normal) < 0) {
                return Number.POSITIVE_INFINITY;
            }
        }
        return distance;
    };

    /** The distance in the plan from a point to the line of a side */
    const distanceToSide = (map: DoomMap, lineSide: number, point: Vector3Dd): number => {
        let nearest = Number.POSITIVE_INFINITY;
        for (let i = 0; i < map.getLines().size(); i++) {
            const line = map.getLines().get(i);
            if (line.getSide(0) !== lineSide && line.getSide(1) !== lineSide) {
                continue;
            }
            const start = map.getVertices().get(line.getStartVertex());
            const along = map.getVertices().get(line.getEndVertex()).subtract(start);
            const cross = along.x() * (point.y() - start.y()) - along.y() * (point.x() - start.x());
            nearest = Math.min(nearest, Math.abs(cross) / Math.hypot(along.x(), along.y()));
        }
        return nearest;
    };

    const pick = (middle: string, origin: Vector3Dd, direction: Vector3Dd): number =>
        new DoomMapWallPicker(rooms(0, middle, 0, false), imagesOfTheRooms()).pickAlong(new Ray(origin, direction));
    const west = new Vector3Dd(-1, 0, 0);

    it("ARayMeetsThePartsOfTheWallAndGoesThroughItsOpening", () => {
        // Action and assert: the wall is at x = 64, with its opening from 16 to 96
        expectEq(0, pick("-", new Vector3Dd(120, 64, 8), west));
        expectEq(0, pick("-", new Vector3Dd(120, 64, 110), west));
        expectEq(DoomMapWallPicker.NONE, pick("-", new Vector3Dd(120, 64, 50), west));
    });

    it("AFloorHidesTheWallBehindIt", () => {
        // Action and assert: the first ray meets the floor at x = 110, the second one the wall at the height 2
        expectEq(DoomMapWallPicker.NONE, pick("-", new Vector3Dd(120, 64, 10), new Vector3Dd(-1, 0, -1)));
        expectEq(0, pick("-", new Vector3Dd(120, 64, 58), new Vector3Dd(-1, 0, -1)));
    });

    it("ARayGoesThroughTheHolesOfAMaskedTexture", () => {
        // Action and assert: the texture hangs from 96, its column 1 has only holes, and the wall starts at its column 8
        expectEq(0, pick("MASK", new Vector3Dd(120, 64.5, 95.5), west));
        expectEq(DoomMapWallPicker.NONE, pick("MASK", new Vector3Dd(120, 65.5, 95.5), west));
    });

    const pickSector = (origin: Vector3Dd, direction: Vector3Dd): number =>
        new DoomMapWallPicker(rooms(0, "-", 0, false), imagesOfTheRooms()).pickSectorAlong(new Ray(origin, direction));

    it("TheSectorOfTheSurfaceSeenIsPicked", () => {
        // Action and assert: the lower part of the wall faces the right room (sector 0), the floor of the right room,
        // the ceiling of the left room (sector 1), and nothing through the opening of a map without outer walls
        expectEq(0, pickSector(new Vector3Dd(120, 64, 8), new Vector3Dd(-1, 0, 0)));
        expectEq(0, pickSector(new Vector3Dd(120, 64, 10), new Vector3Dd(-1, 0, -1)));
        expectEq(1, pickSector(new Vector3Dd(10, 64, 50), new Vector3Dd(1, 0, 1)));
        expectEq(DoomMapWallPicker.NONE, pickSector(new Vector3Dd(120, 64, 50), new Vector3Dd(-1, 0, 0)));
    });

    it("TheLineSegmentOfTheWallSeenIsPicked", () => {
        // Arrange
        const picker = new DoomMapWallPicker(rooms(0, "-", 0, false), imagesOfTheRooms());

        // Action and assert: the lower part of the wall is on the seg 0, which runs along the front side; a floor and
        // the opening have no seg
        expectEq(0, picker.pickLineSegmentAlong(new Ray(new Vector3Dd(120, 64, 8), new Vector3Dd(-1, 0, 0))));
        expectEq(
            DoomMapWallPicker.NONE,
            picker.pickLineSegmentAlong(new Ray(new Vector3Dd(120, 64, 10), new Vector3Dd(-1, 0, -1))),
        );
        expectEq(
            DoomMapWallPicker.NONE,
            picker.pickLineSegmentAlong(new Ray(new Vector3Dd(120, 64, 50), new Vector3Dd(-1, 0, 0))),
        );
    });

    it("ThePickedWallIsTheNearestSurfaceOfE1M1", (context: TestContext) => {
        // Arrange
        const input = DoomTestWads.open(DoomTestWads.pathOf("doom.wad"));
        if (input === null) {
            context.skip(DoomTestWads.notFound("doom.wad"));
        }
        const directory = WadArchivePersistence.importDirectory(input);
        const index = directory.findLump("E1M1");
        const map = DoomMapPersistence.importMap(input, directory, index, new DoomSkyBackground("F_SKY1", "SKY1"));
        const things = DoomMapPersistence.importMapThings(input, directory, index);
        const media = DoomMapMediaPersistence.importMedia(input, directory, map);
        input.close();
        const surfaces = new DoomMapSurfaces(map, media);
        const picker = new DoomMapWallPicker(map, media);
        const counts = { rays: 0, walls: 0, wrong: 0 };

        // Action: rays from the eyes of a player at some things, in all directions
        for (let t = 0; t < things.size(); t += 8) {
            const place = things.get(t).getPosition();
            const sector = map.getSectors().get(map.getLeafSector(map.leafAt(new Vector2Di(place.x(), place.y()))));
            const eyes = new Vector3Dd(place.x(), place.y(), sector.getFloorHeight() + 41);
            for (let i = 0; i < 100; i++) {
                const yaw = 0.0137 + i * 2.39996;
                const pitch = -0.6 + 0.0121 * i;
                const ray = new Ray(
                    eyes,
                    new Vector3Dd(Math.cos(yaw) * Math.cos(pitch), Math.sin(yaw) * Math.cos(pitch), Math.sin(pitch)),
                );
                let nearest = Number.POSITIVE_INFINITY;
                let isWall = false;
                for (let s = 0; s < surfaces.getSurfaceCount(); s++) {
                    const distance = distanceTo(surfaces.getSurface(s), ray);
                    if (distance < nearest) {
                        nearest = distance;
                        isWall = !surfaces.getSurface(s).isFlat();
                    }
                }
                const picked = picker.pickAlong(ray);
                const point = isWall ? eyes.add(ray.getDirection().multiply(nearest)) : eyes;
                counts.rays++;
                counts.walls += isWall ? 1 : 0;
                // The vertices of the segs are rounded, so that the walls drawn are up to a map unit from their line
                if (isWall !== picked >= 0 || (isWall && distanceToSide(map, picked, point) > 1.0)) {
                    counts.wrong++;
                }
            }
        }

        // Assert
        expectTrue(counts.walls > 500 && counts.rays - counts.walls > 500, JSON.stringify(counts));
        expectEq(0, counts.wrong, JSON.stringify(counts));
    }, 120_000);

    it("ThePickedSectorIsTheOneOfTheNearestSurfaceOfE1M1", (context: TestContext) => {
        // Arrange
        const input = DoomTestWads.open(DoomTestWads.pathOf("doom.wad"));
        if (input === null) {
            context.skip(DoomTestWads.notFound("doom.wad"));
        }
        const directory = WadArchivePersistence.importDirectory(input);
        const index = directory.findLump("E1M1");
        const map = DoomMapPersistence.importMap(input, directory, index, new DoomSkyBackground("F_SKY1", "SKY1"));
        const things = DoomMapPersistence.importMapThings(input, directory, index);
        const media = DoomMapMediaPersistence.importMedia(input, directory, map);
        input.close();
        const sectors: DoomMapSurfaces[] = [];
        for (let s = 0; s < map.getSectors().size(); s++) {
            sectors.push(DoomMapSurfaces.ofSector(map, media, s));
        }
        const picker = new DoomMapWallPicker(map, media);
        const counts = { rays: 0, wrong: 0 };

        // Action: rays from the eyes of a player at some things, in all directions
        for (let t = 0; t < things.size(); t += 8) {
            const place = things.get(t).getPosition();
            const sector = map.getSectors().get(map.getLeafSector(map.leafAt(new Vector2Di(place.x(), place.y()))));
            const eyes = new Vector3Dd(place.x(), place.y(), sector.getFloorHeight() + 41);
            for (let i = 0; i < 100; i++) {
                const yaw = 0.0137 + i * 2.39996;
                const pitch = -0.6 + 0.0121 * i;
                const ray = new Ray(
                    eyes,
                    new Vector3Dd(Math.cos(yaw) * Math.cos(pitch), Math.sin(yaw) * Math.cos(pitch), Math.sin(pitch)),
                );
                // The nearest surface of each sector, the nearest sector, and the nearest one of the others
                let nearest = Number.POSITIVE_INFINITY;
                let second = Number.POSITIVE_INFINITY;
                let expected = DoomMapWallPicker.NONE;
                for (let s = 0; s < sectors.length; s++) {
                    let ofSector = Number.POSITIVE_INFINITY;
                    for (let k = 0; k < sectors[s]!.getSurfaceCount(); k++) {
                        ofSector = Math.min(ofSector, distanceTo(sectors[s]!.getSurface(k), ray));
                    }
                    if (ofSector < nearest) {
                        second = nearest;
                        nearest = ofSector;
                        expected = s;
                    } else {
                        second = Math.min(second, ofSector);
                    }
                }
                counts.rays++;
                // Where two sectors meet, both are as near: the rounding of the segs may give either one
                if (second - nearest > 1.0 && picker.pickSectorAlong(ray) !== expected) {
                    counts.wrong++;
                }
            }
        }

        // Assert
        expectTrue(counts.rays > 1000, JSON.stringify(counts));
        expectEq(0, counts.wrong, JSON.stringify(counts));
    }, 120_000);
});
