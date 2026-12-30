import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { Vector2Di } from "../../../mathCore/linealAlgebra/Vector2Di.js";
import type { DoomMapMedia } from "../../../media/doom/DoomMapMedia.js";
import type { DoomMap } from "../../geometry/doom/DoomMap.js";
import { DoomLineSideElevationPart } from "./DoomLineSideElevationPart.js";
import { DoomMapSurfaces } from "./DoomMapSurfaces.js";
import type { DoomSurface } from "./DoomSurface.js";

/**
Port of `vsdk.toolkit.environment.scene.doom.DoomLineSideElevation`.

The elevation of a side of a line of a map of the Doom engine (an oriented edge): its wall seen from the front, from
inside its sector. It is a rectangle as long as the line and from the floor to the ceiling of the sector, with the start
of the side at the left, and the parts with the images of the side where DoomMapSurfaces places them: the whole wall of a
line of one side, or the upper, the lower and the masked middle parts of a line of two sides. What no part covers is the
opening to the sector behind.
*/
export class DoomLineSideElevation {
    private readonly lineSide: number;
    private readonly length: number;
    private readonly floor: number;
    private readonly ceiling: number;
    private readonly parts: ArrayList<DoomLineSideElevationPart>;
    // Of the upper, the middle and the lower part, as the side has them
    private readonly textureNames: readonly string[];

    /**
    @param line the index of the line in DoomMap.getLines()
    @param side its front side (0) or its back side (1), which the line has
    */
    public constructor(map: DoomMap, media: DoomMapMedia, line: number, side: number) {
        const l = map.getLines().get(line);
        const start = map.getVertices().get(side === 0 ? l.getStartVertex() : l.getEndVertex());
        const end = map.getVertices().get(side === 0 ? l.getEndVertex() : l.getStartVertex());
        const sector = map.getSectors().get(map.getLineSector(line, side));
        this.lineSide = l.getSide(side);
        this.length = DoomLineSideElevation.distance(start, end.x(), end.y());
        this.floor = sector.getFloorHeight();
        this.ceiling = sector.getCeilingHeight();
        this.parts = new ArrayList<DoomLineSideElevationPart>();
        const record = map.getLineSides().get(this.lineSide);
        this.textureNames = [record.getUpperTexture(), record.getMiddleTexture(), record.getLowerTexture()];
        const surfaces = DoomMapSurfaces.ofLineSide(map, media, line, side);
        for (let i = 0; i < surfaces.getSurfaceCount(); i++) {
            this.addPart(start, surfaces.getSurface(i));
        }
    }

    /**
    The elevation of a side, by its index in DoomMap.getLineSides(), in the first line that has it; null when none has
    */
    /// OWN (return): new object; the caller owns it
    public static ofLineSide(map: DoomMap, media: DoomMapMedia, lineSide: number): DoomLineSideElevation | null {
        for (let i = 0; i < map.getLines().size(); i++) {
            const line = map.getLines().get(i);
            for (let side = 0; side < 2; side++) {
                if (line.hasSide(side) && line.getSide(side) === lineSide) {
                    return new DoomLineSideElevation(map, media, i, side);
                }
            }
        }
        return null;
    }

    private static distance(start: Vector2Di, x: number, y: number): number {
        return Math.sqrt((x - start.x()) * (x - start.x()) + (y - start.y()) * (y - start.y()));
    }

    /**
    A quad of the wall (its corners go from the start at the bottom, as those of DoomMapSurfaces), cut to the floor and
    the ceiling, which a sector behind with a higher floor or a lower ceiling may pass
    */
    private addPart(start: Vector2Di, quad: DoomSurface): void {
        const low = quad.getVertices().get(0);
        const high = quad.getVertices().get(2);
        const bottom = low.z() > this.floor ? low.z() : this.floor;
        const top = high.z() < this.ceiling ? high.z() : this.ceiling;
        if (top <= bottom) {
            return;
        }
        // The row goes down one texel for each map unit
        const rowAtTheFloorOfTheMap = quad.getTexels().get(0).y() + low.z();
        this.parts.add(
            new DoomLineSideElevationPart(
                quad.getImage(),
                DoomLineSideElevation.distance(start, low.x(), low.y()),
                DoomLineSideElevation.distance(start, high.x(), high.y()),
                bottom,
                top,
                quad.getTexels().get(0).x(),
                quad.getTexels().get(2).x(),
                rowAtTheFloorOfTheMap - bottom,
                rowAtTheFloorOfTheMap - top,
                quad.isScrolling(),
                quad.getSidePart(),
            ),
        );
    }

    /**
    The index of the side in DoomMap.getLineSides()
    */
    public getLineSide(): number {
        return this.lineSide;
    }

    public getLength(): number {
        return this.length;
    }

    public getFloor(): number {
        return this.floor;
    }

    public getCeiling(): number {
        return this.ceiling;
    }

    /**
    The height of the sector, 0 for a closed door
    */
    public getHeight(): number {
        return this.ceiling > this.floor ? this.ceiling - this.floor : 0.0;
    }

    public getParts(): ArrayList<DoomLineSideElevationPart> {
        return this.parts;
    }

    /**
    The name of the texture of a part of the side, as the side has it: "-" for none
    @param sidePart DoomMapDynamicState.UPPER, MIDDLE or LOWER
    */
    public getTextureName(sidePart: number): string {
        return this.textureNames[sidePart]!;
    }

    /**
    The height of the middle of what is seen of a part of the side
    @param sidePart DoomMapDynamicState.UPPER, MIDDLE or LOWER
    @return the height in map units, or NaN when nothing of it is seen
    */
    public getCenterOfSidePart(sidePart: number): number {
        let bottom = Number.NaN;
        let top = Number.NaN;
        for (let i = 0; i < this.parts.size(); i++) {
            const part = this.parts.get(i);
            if (part.getSidePart() === sidePart) {
                bottom = Number.isNaN(bottom) || part.getBottom() < bottom ? part.getBottom() : bottom;
                top = Number.isNaN(top) || part.getTop() > top ? part.getTop() : top;
            }
        }
        return (bottom + top) / 2.0;
    }
}
