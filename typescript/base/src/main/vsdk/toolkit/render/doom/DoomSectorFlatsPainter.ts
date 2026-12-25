import { ColorRgb } from "../../common/color/ColorRgb.js";
import type { DoomSector } from "../../environment/geometry/doom/DoomSector.js";
import type { DoomSkyBackground } from "../../environment/geometry/doom/DoomSkyBackground.js";
import { Gizmo2DDrawList } from "../gizmo/Gizmo2DDrawList.js";
import type { InputGizmo2DPainter } from "../gizmo/InputGizmo2DPainter.js";

/**
Port of `vsdk.toolkit.render.doom.DoomSectorFlatsPainter`.

Places the flats of a DoomSector in the HUD of a viewport: its ceiling over its floor, in the upper left corner, each one
as a square of SIZE_FRACTION of the smaller side of the viewport with its name over it, such as "Ceiling: CEIL3_5". A
flat that is the one of the sky shows the texture of the sky, as the engine does, and its name says so.

An adapter draws, in this order: the list of paintBackground (gray where a flat is missing), each flat that has an image
as a textured rectangle (calculateRectangle and calculateTextureCoordinates), and the list of paintFrame (the yellow
frame of each flat and its name over it, over black).
*/
export class DoomSectorFlatsPainter {
    public static readonly CEILING = 0;
    public static readonly FLOOR = 1;
    public static readonly SIZE_FRACTION = 0.22;
    /** The distance from the flats to the sides of the viewport, in pixels */
    public static readonly MARGIN = 24;
    public static readonly FRAME_WIDTH = 3.0;
    public static readonly FONT_SIZE = 20;
    /** The room for the name over each flat, in pixels */
    public static readonly NAME_HEIGHT = 32;
    private static readonly YELLOW = new ColorRgb(1.0, 1.0, 0.0);
    private static readonly BLACK = new ColorRgb(0.0, 0.0, 0.0);
    private static readonly MISSING = new ColorRgb(0.35, 0.35, 0.35);

    private constructor() {}

    /**
    The side of each flat, in pixels
    */
    public static getSize(viewportWidth: number, viewportHeight: number): number {
        return DoomSectorFlatsPainter.SIZE_FRACTION * Math.min(viewportWidth, viewportHeight);
    }

    /**
    The place of a flat in the viewport: left, top, right and bottom, in pixels from its upper left corner
    @param flat CEILING or FLOOR
    */
    public static calculateRectangle(
        flat: number,
        viewportWidth: number,
        viewportHeight: number,
    ): [number, number, number, number] {
        const size = DoomSectorFlatsPainter.getSize(viewportWidth, viewportHeight);
        const margin = DoomSectorFlatsPainter.MARGIN;
        const top = margin + DoomSectorFlatsPainter.NAME_HEIGHT + flat * (size + DoomSectorFlatsPainter.NAME_HEIGHT);
        return [margin, top, margin + size, top + size];
    }

    /**
    The texture coordinates at the left, top, right and bottom of a flat, for an image of width x height texels whose
    rows go up from 0, as those of VITRAL: the whole image of a flat, upright, and the square of the left of a wider
    one, such as a sky
    */
    public static calculateTextureCoordinates(width: number, height: number): [number, number, number, number] {
        const side = Math.min(width, height);
        return [0.0, 1.0, side / width, 1.0 - side / height];
    }

    /**
    The name of the flat of a sector, as the WAD names it
    @param flat CEILING or FLOOR
    */
    public static getFlatName(sector: DoomSector, flat: number): string {
        return flat === DoomSectorFlatsPainter.CEILING ? sector.getCeilingFlat() : sector.getFloorFlat();
    }

    /**
    Whether the flat of a sector is the one of the sky
    @param flat CEILING or FLOOR
    */
    public static isSky(sector: DoomSector, flat: number, sky: DoomSkyBackground): boolean {
        return (
            sky.getFlat().length > 0 &&
            DoomSectorFlatsPainter.getFlatName(sector, flat).toUpperCase() === sky.getFlat().toUpperCase()
        );
    }

    /**
    The name of the image that a flat of a sector shows: the flat, or the wall texture of the sky (see isSky)
    @param flat CEILING or FLOOR
    */
    public static getImageName(sector: DoomSector, flat: number, sky: DoomSkyBackground): string {
        return DoomSectorFlatsPainter.isSky(sector, flat, sky)
            ? sky.getTexture()
            : DoomSectorFlatsPainter.getFlatName(sector, flat);
    }

    /**
    The name over a flat, such as "Ceiling: CEIL3_5" or "Ceiling: F_SKY1 (sky SKY1)", with "-" for a flat without a
    name
    @param flat CEILING or FLOOR
    */
    public static getLabel(sector: DoomSector, flat: number, sky: DoomSkyBackground): string {
        const name = DoomSectorFlatsPainter.getFlatName(sector, flat);
        return (
            (flat === DoomSectorFlatsPainter.CEILING ? "Ceiling: " : "Floor: ") +
            (name.length === 0 ? "-" : name) +
            (DoomSectorFlatsPainter.isSky(sector, flat, sky) ? " (sky " + sky.getTexture() + ")" : "")
        );
    }

    /**
    Adds what is behind the images of the flats
    */
    /// BORROW: `outRef`: valid during the call
    public static paintBackground(outRef: Gizmo2DDrawList, viewportWidth: number, viewportHeight: number): void {
        for (let flat = DoomSectorFlatsPainter.CEILING; flat <= DoomSectorFlatsPainter.FLOOR; flat++) {
            const r = DoomSectorFlatsPainter.calculateRectangle(flat, viewportWidth, viewportHeight);
            outRef.addOverlayRectangle(r[0], r[1], r[2] - r[0], r[3] - r[1], DoomSectorFlatsPainter.MISSING);
        }
    }

    /**
    Adds the frame of each flat, with its name over it
    @param measurerRef measures the text as the backend draws it, to put it over black
    */
    /// BORROW: `outRef`, `measurerRef`: valid during the call
    public static paintFrame(
        outRef: Gizmo2DDrawList,
        sector: DoomSector,
        sky: DoomSkyBackground,
        viewportWidth: number,
        viewportHeight: number,
        measurerRef: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const color = DoomSectorFlatsPainter.YELLOW;
        const width = DoomSectorFlatsPainter.FRAME_WIDTH;
        const nameHeight = DoomSectorFlatsPainter.NAME_HEIGHT;
        for (let flat = DoomSectorFlatsPainter.CEILING; flat <= DoomSectorFlatsPainter.FLOOR; flat++) {
            const r = DoomSectorFlatsPainter.calculateRectangle(flat, viewportWidth, viewportHeight);
            outRef.addOverlayLine(r[0], r[1], r[2], r[1], color, width);
            outRef.addOverlayLine(r[2], r[1], r[2], r[3], color, width);
            outRef.addOverlayLine(r[2], r[3], r[0], r[3], color, width);
            outRef.addOverlayLine(r[0], r[3], r[0], r[1], color, width);
            const label = DoomSectorFlatsPainter.getLabel(sector, flat, sky);
            const labelWidth = measurerRef.getTextWidth(label, DoomSectorFlatsPainter.FONT_SIZE);
            const center = r[1] - nameHeight / 2.0;
            outRef.addOverlayRectangle(
                r[0] - 4.0,
                center - (nameHeight - 6) / 2.0,
                labelWidth + 8.0,
                nameHeight - 6,
                DoomSectorFlatsPainter.BLACK,
            );
            outRef.addOverlayLabel(
                r[0] + labelWidth / 2.0,
                center,
                label,
                color,
                DoomSectorFlatsPainter.FONT_SIZE,
                Gizmo2DDrawList.Alignment.CENTER,
            );
        }
    }
}
