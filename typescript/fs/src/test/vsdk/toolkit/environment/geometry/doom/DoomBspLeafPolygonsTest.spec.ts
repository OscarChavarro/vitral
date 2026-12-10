// Translation of cpp/base/src/test/vsdk/toolkit/environment/geometry/doom/DoomBspLeafPolygonsTest.cpp
import { describe, it, type TestContext } from "vitest";
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { Bounds2Di } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Bounds2Di";
import { Vector2Dd } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Vector2Dd";
import { Vector2Di } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Vector2Di";
import { DoomBspLeaf } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomBspLeaf";
import { DoomBspLeafPolygons } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomBspLeafPolygons";
import { DoomBspLineSegment } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomBspLineSegment";
import { DoomBspNode } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomBspNode";
import { DoomLine } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomLine";
import { DoomLineBlockGrid } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomLineBlockGrid";
import { DoomLineSide } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomLineSide";
import { DoomMap } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomMap";
import { DoomSector } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomSector";
import { DoomSectorSightTable } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomSectorSightTable";
import { DoomSkyBackground } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomSkyBackground";
import { DoomMapPersistence } from "@vitral/base/vsdk/toolkit/io/geometry/doom/DoomMapPersistence";
import { WadArchivePersistence } from "@vitral/base/vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence";
import {
    expectDoubleEq,
    expectEq,
    expectGt,
    expectNear,
} from "../../../../../../../../base/src/test/vsdk/toolkit/GTestAssertions.js";
import { DoomTestWads } from "../../../io/geometry/doom/wad/DoomTestWads.js";

/**
The tests of DoomBspLeafPolygons, with their helpers. They live in
`@vitral/fs` because some of them read the WAD files of the tests.
*/
describe("DoomBspLeafPolygonsTest", () => {
    /**
    Two square rooms side by side, split by the line x = 64, which is the
    partition of the only node and has one seg for each side
    */
    const twoRooms = (): DoomMap => {
        const vertices = new ArrayList<Vector2Di>();
        vertices.add(new Vector2Di(0, 0));
        vertices.add(new Vector2Di(64, 0));
        vertices.add(new Vector2Di(128, 0));
        vertices.add(new Vector2Di(128, 128));
        vertices.add(new Vector2Di(64, 128));
        vertices.add(new Vector2Di(0, 128));
        const sectors = new ArrayList<DoomSector>();
        sectors.add(new DoomSector(0, 128, "FLOOR4_8", "CEIL3_5", 160, 0, 0));
        sectors.add(new DoomSector(0, 128, "FLOOR4_8", "CEIL3_5", 160, 0, 0));
        const sides = new ArrayList<DoomLineSide>();
        sides.add(new DoomLineSide(new Vector2Di(0, 0), "-", "-", "-", 1));
        sides.add(new DoomLineSide(new Vector2Di(0, 0), "-", "-", "-", 0));
        const lines = new ArrayList<DoomLine>();
        lines.add(new DoomLine(1, 4, 4, 0, 0, 0, 1));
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
    Positive for a polygon that goes counterclockwise
    */
    const signedArea = (polygon: ArrayList<Vector2Dd>): number => {
        let area = 0.0;
        for (let i = 0; i < polygon.size(); i++) {
            const a = polygon.get(i);
            const b = polygon.get((i + 1) % polygon.size());
            area += a.x * b.y - b.x * a.y;
        }
        return area / 2.0;
    };

    const perimeter = (polygon: ArrayList<Vector2Dd>): number => {
        let length = 0.0;
        for (let i = 0; i < polygon.size(); i++) {
            const a = polygon.get(i);
            const b = polygon.get((i + 1) % polygon.size());
            length += Math.sqrt((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y));
        }
        return length;
    };

    const centroid = (polygon: ArrayList<Vector2Dd>): Vector2Dd => {
        let sum = new Vector2Dd();
        for (let i = 0; i < polygon.size(); i++) {
            sum = sum.add(polygon.get(i));
        }
        return sum.multiply(1.0 / polygon.size());
    };

    /**
    True when every vertex of the segs of the sub sector is on one line: the sub
    sector has no area. The C++ `long long` products of 16-bit coordinates are exact in double.
    */
    const isFlat = (map: DoomMap, subSector: number): boolean => {
        const leaf = map.getLeaves().get(subSector);
        const first = map.getLineSegments().get(leaf.getFirstLineSegment());
        const origin = map.getVertices().get(first.getStartVertex());
        const direction = map.getVertices().get(first.getEndVertex()).subtract(origin);
        for (let i = 0; i < leaf.getLineSegmentCount(); i++) {
            const seg = map.getLineSegments().get(leaf.getFirstLineSegment() + i);
            const ends = [seg.getStartVertex(), seg.getEndVertex()];
            for (let j = 0; j < 2; j++) {
                const relative = map.getVertices().get(ends[j]!).subtract(origin);
                if (direction.x() * relative.y() !== direction.y() * relative.x()) {
                    return false;
                }
            }
        }
        return true;
    };

    /**
    Whether the boundary of each sector is closed: every vertex starts as many of its edges as it ends (the sectors
    61 and 62 of E4M1 of The Ultimate Doom are open)
    */
    const closedSectors = (map: DoomMap): ArrayList<boolean> => {
        const vertices = map.getVertices().size();
        const sectors = map.getSectors().size();
        const balance = new ArrayList<number>();
        for (let i = 0; i < vertices * sectors; i++) {
            balance.add(0);
        }
        for (let i = 0; i < map.getLines().size(); i++) {
            const line = map.getLines().get(i);
            if (line.getFrontSide() !== DoomLine.NO_SIDE) {
                const sector = map.getLineSides().get(line.getFrontSide()).getSector();
                balance.set(
                    sector * vertices + line.getStartVertex(),
                    balance.get(sector * vertices + line.getStartVertex()) + 1,
                );
                balance.set(
                    sector * vertices + line.getEndVertex(),
                    balance.get(sector * vertices + line.getEndVertex()) - 1,
                );
            }
            if (line.getBackSide() !== DoomLine.NO_SIDE) {
                const sector = map.getLineSides().get(line.getBackSide()).getSector();
                balance.set(
                    sector * vertices + line.getEndVertex(),
                    balance.get(sector * vertices + line.getEndVertex()) + 1,
                );
                balance.set(
                    sector * vertices + line.getStartVertex(),
                    balance.get(sector * vertices + line.getStartVertex()) - 1,
                );
            }
        }
        const closed = new ArrayList<boolean>();
        for (let sector = 0; sector < sectors; sector++) {
            let balanced = true;
            for (let vertex = 0; vertex < vertices && balanced; vertex++) {
                balanced = balance.get(sector * vertices + vertex) === 0;
            }
            closed.add(balanced);
        }
        return closed;
    };

    /**
    The sector of a sub sector: the one of the side of its first seg
    */
    const sectorOf = (map: DoomMap, subSector: number): number => {
        const seg = map.getLineSegments().get(map.getLeaves().get(subSector).getFirstLineSegment());
        const line = map.getLines().get(seg.getLine());
        return map
            .getLineSides()
            .get(seg.getSide() === 0 ? line.getFrontSide() : line.getBackSide())
            .getSector();
    };

    /**
    The area of the closed sectors of a map, from its lines: each side of a line is an
    edge of the boundary of its sector, with the sector on its right
    */
    const sectorsArea = (map: DoomMap, closed: ArrayList<boolean>): number => {
        let area = 0.0;
        for (let i = 0; i < map.getLines().size(); i++) {
            const line = map.getLines().get(i);
            const a = map.getVertices().get(line.getStartVertex());
            const b = map.getVertices().get(line.getEndVertex());
            const cross = a.x() * b.y() - b.x() * a.y();
            if (
                line.getFrontSide() !== DoomLine.NO_SIDE &&
                closed.get(map.getLineSides().get(line.getFrontSide()).getSector())
            ) {
                area -= cross / 2.0;
            }
            if (
                line.getBackSide() !== DoomLine.NO_SIDE &&
                closed.get(map.getLineSides().get(line.getBackSide()).getSector())
            ) {
                area += cross / 2.0;
            }
        }
        return area;
    };

    /**
    Checks the polygons of a map: only the sub sectors without area have no
    polygon, every polygon goes counterclockwise, the center of each one that is
    not too thin to hold it is in its own sub sector, and together the ones of
    the closed sectors cover those sectors, but for one percent
    */
    const checkPolygons = (map: DoomMap): void => {
        const polygons = new DoomBspLeafPolygons(map);
        expectEq(map.getLeaves().size(), polygons.getPolygonCount());
        const closed = closedSectors(map);
        let empty = 0;
        let outside = 0;
        let area = 0.0;
        for (let i = 0; i < polygons.getPolygonCount(); i++) {
            const polygon = polygons.getPolygon(i);
            area += polygon.size() === 0 || !closed.get(sectorOf(map, i)) ? 0.0 : signedArea(polygon);
            if (polygon.size() === 0) {
                empty += isFlat(map, i) ? 0 : 1;
                continue;
            }
            expectGt(signedArea(polygon), 0.0, map.getName() + ", sub sector " + i);
            const center = centroid(polygon);
            const point = new Vector2Di(Math.floor(center.x + 0.5), Math.floor(center.y + 0.5));
            // The centroid rounded to integers is inside the polygons that are not slivers (about four units wide
            // at least: the node builders of some WADs leave slivers of one unit, and thin triangles)
            if (
                signedArea(polygon) > 64.0 &&
                signedArea(polygon) > 2.0 * perimeter(polygon) &&
                map.leafAt(point) !== i
            ) {
                outside++;
            }
        }
        expectEq(0, empty, map.getName());
        expectEq(0, outside, map.getName());
        // The vertices that the node builder added to split segs are rounded to
        // integers, and some sectors are not closed
        const expected = sectorsArea(map, closed);
        expectNear(expected, area, 0.01 * expected, map.getName());
    };

    it("CutsTheBoundsWithThePartitionsAndTheSegs", () => {
        // Action
        const polygons = new DoomBspLeafPolygons(twoRooms());

        // Assert
        expectEq(2, polygons.getPolygonCount());
        expectDoubleEq(64.0 * 128.0, signedArea(polygons.getPolygon(0)));
        expectDoubleEq(64.0 * 128.0, signedArea(polygons.getPolygon(1)));
        expectDoubleEq(96.0, centroid(polygons.getPolygon(0)).x);
        expectDoubleEq(32.0, centroid(polygons.getPolygon(1)).x);
    });

    /**
    The polygons of every map of a WAD file of the tests are in their sub sectors, and the WAD has the maps given
    */
    const expectEachPolygonInItsSubSector = (context: TestContext, fileName: string, mapCount: number): void => {
        // Arrange
        const path = DoomTestWads.pathOf(fileName);
        const input = DoomTestWads.open(path);
        if (input === null) {
            context.skip(DoomTestWads.notFound(fileName));
        }
        const directory = WadArchivePersistence.importDirectory(input);
        const maps = DoomMapPersistence.findMaps(directory);

        // Action and assert
        for (let i = 0; i < maps.size(); i++) {
            checkPolygons(
                DoomMapPersistence.importMap(input, directory, maps.get(i), new DoomSkyBackground("F_SKY1", "SKY1")),
            );
        }
        input.close();
        expectEq(mapCount, maps.size());
    };

    it("EachPolygonOfTheMapsOfTheDoomWadIsInItsSubSector", (context: TestContext) => {
        expectEachPolygonInItsSubSector(context, "doom.wad", 36);
    }, 300000);

    it("EachPolygonOfTheMapsOfTheSharewareWadIsInItsSubSector", (context: TestContext) => {
        expectEachPolygonInItsSubSector(context, "doomShareware.wad", 36);
    }, 300000);
});
