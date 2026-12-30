// The map and the images made by hand of java/base/src/test/vsdk/toolkit/environment/scene/doom/DoomMapSurfacesTest.java,
// shared with the tests of other classes
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { Bounds2Di } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Bounds2Di";
import { Vector2Di } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector2Di";
import { DoomBspLeaf } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomBspLeaf";
import { DoomBspLineSegment } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomBspLineSegment";
import { DoomBspNode } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomBspNode";
import { DoomLine } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomLine";
import { DoomLineBlockGrid } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomLineBlockGrid";
import { DoomLineFlag } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomLineFlag";
import { DoomLineSide } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomLineSide";
import { DoomMap } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomMap";
import { DoomSector } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomSector";
import { DoomSectorReachRejectionTable } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomSectorReachRejectionTable";
import { DoomSkyBackground } from "@vitral/base/vsdk/toolkit/environment/geometry/doom/DoomSkyBackground";
import { DoomMapMedia } from "@vitral/base/vsdk/toolkit/media/doom/DoomMapMedia";
import { DoomPicture } from "@vitral/base/vsdk/toolkit/media/doom/DoomPicture";
import { RGBColorPalette } from "@vitral/base/vsdk/toolkit/media/palette/RGBColorPalette";

/**
A picture of width x height texels, all opaque but the rows from hideFrom
up to hideTo of the column hidden (every row when hideFrom is 0 and hideTo
the height)
*/
export function picture(width: number, height: number, hidden = -1, hideFrom = 0, hideTo = 0): DoomPicture {
    const indexes = new ArrayList<number>();
    const opaque = new ArrayList<number>();
    for (let y = 0; y < height; y++) {
        for (let x = 0; x < width; x++) {
            indexes.add(1);
            opaque.add(x === hidden && y >= hideFrom && y < hideTo ? 0 : 1);
        }
    }
    return new DoomPicture(width, height, 0, 0, indexes, opaque);
}

/**
The textures UP (16 x 64), LOW (16 x 32) and MASK (4 x 8: its column 1 is
transparent, and its column 2 has a hole in the rows 2 and 3), and the
flats FLOOR and CEIL
*/
export function media(): DoomMapMedia {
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
}

/**
Two rooms split by the line x = 64 from (64, 0) to (64, 128): the room of
the right (sector 0) has its floor at 0 and its ceiling at 128, the room of
the left (sector 1) at 16 and 96. The side of sector 0 faces the left room:
its textures are UP, LOW and the middle texture given, with an offset
(8, rowOffset). The ceiling of sector 1 may be the sky.
*/
export function rooms(flags: number, middle: string, rowOffset: number, skyAbove: boolean): DoomMap {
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
        new DoomSectorReachRejectionTable(2, rejectBytes),
    );
}
