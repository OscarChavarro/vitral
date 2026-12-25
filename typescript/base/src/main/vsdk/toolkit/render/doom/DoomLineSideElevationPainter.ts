import { ColorRgb } from "../../common/color/ColorRgb.js";
import { DoomMapDynamicState } from "../../environment/geometry/doom/DoomMapDynamicState.js";
import type { DoomLineSideElevation } from "../../environment/scene/doom/DoomLineSideElevation.js";
import type { DoomLineSideElevationPart } from "../../environment/scene/doom/DoomLineSideElevationPart.js";
import { Gizmo2DDrawList } from "../gizmo/Gizmo2DDrawList.js";
import type { InputGizmo2DPainter } from "../gizmo/InputGizmo2DPainter.js";

/**
Port of `vsdk.toolkit.render.doom.DoomLineSideElevationPainter`.

Places a DoomLineSideElevation in the HUD of a viewport: the wall of an oriented edge seen from the front, in the upper
right corner, with the proportions of the map. It is WIDTH_FRACTION of the viewport wide, or less for a wall so high that
it would be higher than HEIGHT_FRACTION of the viewport.

An adapter draws, in this order: the list of paintBackground (black where the wall opens to the sector behind, and gray
where a texture is missing), each part that has an image as a textured rectangle (calculateRectangle and
calculateTextureCoordinates), and the list of paintFrame (the yellow frame of the edge, over it its name and its size in
map units, the names of the textures at its left, each one at the middle of the height of its part, and OPENING inside a
side with no part of a wall, where only the sector behind is seen).
*/
export class DoomLineSideElevationPainter {
    public static readonly WIDTH_FRACTION = 0.3;
    public static readonly HEIGHT_FRACTION = 0.6;
    /** The distance from the frame to the sides of the viewport, in pixels */
    public static readonly MARGIN = 24;
    public static readonly FRAME_WIDTH = 3.0;
    public static readonly FONT_SIZE = 20;
    /** The room for the name over the frame, in pixels */
    public static readonly NAME_HEIGHT = 32;
    /** The distance from the names of the textures to the frame, in pixels */
    public static readonly NAME_GAP = 10;
    /** The least distance between the names of two textures, in pixels */
    public static readonly NAME_STEP = 26;
    public static readonly OPENING = "opening";
    private static readonly YELLOW = new ColorRgb(1.0, 1.0, 0.0);
    private static readonly BLACK = new ColorRgb(0.0, 0.0, 0.0);
    private static readonly MISSING = new ColorRgb(0.35, 0.35, 0.35);

    private constructor() {}

    /**
    The pixels of a map unit
    */
    public static getScale(elevation: DoomLineSideElevation, viewportWidth: number, viewportHeight: number): number {
        const byWidth =
            elevation.getLength() > 0.0
                ? (viewportWidth * DoomLineSideElevationPainter.WIDTH_FRACTION) / elevation.getLength()
                : 0.0;
        const byHeight =
            elevation.getHeight() > 0.0
                ? (viewportHeight * DoomLineSideElevationPainter.HEIGHT_FRACTION) / elevation.getHeight()
                : byWidth;
        return byWidth < byHeight ? byWidth : byHeight;
    }

    /**
    The left side of the frame, in pixels from the left of the viewport
    @param scale the pixels of a map unit (getScale)
    */
    public static getLeft(elevation: DoomLineSideElevation, viewportWidth: number, scale: number): number {
        return viewportWidth - DoomLineSideElevationPainter.MARGIN - elevation.getLength() * scale;
    }

    /**
    The place of a part in the viewport: left, top, right and bottom, in pixels from its upper left corner
    */
    public static calculateRectangle(
        elevation: DoomLineSideElevation,
        part: DoomLineSideElevationPart,
        viewportWidth: number,
        viewportHeight: number,
    ): [number, number, number, number] {
        const scale = DoomLineSideElevationPainter.getScale(elevation, viewportWidth, viewportHeight);
        const left = DoomLineSideElevationPainter.getLeft(elevation, viewportWidth, scale);
        const top = DoomLineSideElevationPainter.MARGIN + DoomLineSideElevationPainter.NAME_HEIGHT;
        return [
            left + part.getStart() * scale,
            top + (elevation.getCeiling() - part.getTop()) * scale,
            left + part.getEnd() * scale,
            top + (elevation.getCeiling() - part.getBottom()) * scale,
        ];
    }

    /**
    The texture coordinates at the left, top, right and bottom of a part, for an image of width x height texels that
    repeats and whose rows go up from 0, as those of VITRAL
    @param tic the tic of the animation, from 0, which moves the parts that scroll
    */
    public static calculateTextureCoordinates(
        part: DoomLineSideElevationPart,
        width: number,
        height: number,
        tic: number,
    ): [number, number, number, number] {
        const scroll = part.isScrolling() ? tic % width : 0.0;
        return [
            (part.getFirstColumn() + scroll) / width,
            1.0 - part.getTopRow() / height,
            (part.getLastColumn() + scroll) / width,
            1.0 - part.getBottomRow() / height,
        ];
    }

    /**
    Adds what is behind the images of the parts
    */
    /// BORROW: `outRef`: valid during the call
    public static paintBackground(
        outRef: Gizmo2DDrawList,
        elevation: DoomLineSideElevation,
        viewportWidth: number,
        viewportHeight: number,
    ): void {
        const scale = DoomLineSideElevationPainter.getScale(elevation, viewportWidth, viewportHeight);
        outRef.addOverlayRectangle(
            DoomLineSideElevationPainter.getLeft(elevation, viewportWidth, scale),
            DoomLineSideElevationPainter.MARGIN + DoomLineSideElevationPainter.NAME_HEIGHT,
            elevation.getLength() * scale,
            elevation.getHeight() * scale,
            DoomLineSideElevationPainter.BLACK,
        );
        for (let i = 0; i < elevation.getParts().size(); i++) {
            if (elevation.getParts().get(i).getImage().length === 0) {
                const r = DoomLineSideElevationPainter.calculateRectangle(
                    elevation,
                    elevation.getParts().get(i),
                    viewportWidth,
                    viewportHeight,
                );
                outRef.addOverlayRectangle(r[0], r[1], r[2] - r[0], r[3] - r[1], DoomLineSideElevationPainter.MISSING);
            }
        }
    }

    /**
    Adds the frame of the wall, with its name and its size over it
    @param measurerRef measures the text as the backend draws it, to keep it in the viewport
    */
    /// BORROW: `outRef`, `measurerRef`: valid during the call
    public static paintFrame(
        outRef: Gizmo2DDrawList,
        elevation: DoomLineSideElevation,
        viewportWidth: number,
        viewportHeight: number,
        measurerRef: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const scale = DoomLineSideElevationPainter.getScale(elevation, viewportWidth, viewportHeight);
        const left = DoomLineSideElevationPainter.getLeft(elevation, viewportWidth, scale);
        const right = viewportWidth - DoomLineSideElevationPainter.MARGIN;
        const top = DoomLineSideElevationPainter.MARGIN + DoomLineSideElevationPainter.NAME_HEIGHT;
        const bottom = top + elevation.getHeight() * scale;
        const color = DoomLineSideElevationPainter.YELLOW;
        const width = DoomLineSideElevationPainter.FRAME_WIDTH;
        outRef.addOverlayLine(left, top, right, top, color, width);
        outRef.addOverlayLine(right, top, right, bottom, color, width);
        outRef.addOverlayLine(right, bottom, left, bottom, color, width);
        outRef.addOverlayLine(left, bottom, left, top, color, width);

        const name = DoomLineSideElevationPainter.getName(elevation);
        const half = measurerRef.getTextWidth(name, DoomLineSideElevationPainter.FONT_SIZE) / 2.0;
        const center = (left + right) / 2.0;
        outRef.addOverlayLabel(
            center + half > right ? right - half : center,
            DoomLineSideElevationPainter.MARGIN + DoomLineSideElevationPainter.NAME_HEIGHT / 2.0,
            name,
            color,
            DoomLineSideElevationPainter.FONT_SIZE,
            Gizmo2DDrawList.Alignment.CENTER,
        );
        DoomLineSideElevationPainter.paintTextureNames(
            outRef,
            elevation,
            left,
            DoomLineSideElevationPainter.calculateTextureNameHeights(elevation, scale),
            measurerRef,
        );
        if (elevation.getParts().size() === 0) {
            outRef.addOverlayLabel(
                center,
                (top + bottom) / 2.0,
                DoomLineSideElevationPainter.OPENING,
                color,
                DoomLineSideElevationPainter.FONT_SIZE,
                Gizmo2DDrawList.Alignment.CENTER,
            );
        }
    }

    /**
    The heights of the names of the textures of the upper, the middle and the lower part, in pixels from the top of the
    viewport: the middle of each part, or lower when the name before it is nearer than NAME_STEP; NaN for a part that is
    not seen
    */
    public static calculateTextureNameHeights(
        elevation: DoomLineSideElevation,
        scale: number,
    ): [number, number, number] {
        const heights: [number, number, number] = [Number.NaN, Number.NaN, Number.NaN];
        let least = 0.0;
        for (let i = DoomMapDynamicState.UPPER; i <= DoomMapDynamicState.LOWER; i++) {
            const center =
                DoomLineSideElevationPainter.MARGIN +
                DoomLineSideElevationPainter.NAME_HEIGHT +
                (elevation.getCeiling() - elevation.getCenterOfSidePart(i)) * scale;
            const height = center < least ? least : center;
            heights[i] = height;
            if (!Number.isNaN(center)) {
                least = height + DoomLineSideElevationPainter.NAME_STEP;
            }
        }
        return heights;
    }

    /**
    Adds the names of the textures of the parts that are seen, at the left of the frame and over black
    */
    /// BORROW: `outRef`, `heightsRef`, `measurerRef`: valid during the call
    private static paintTextureNames(
        outRef: Gizmo2DDrawList,
        elevation: DoomLineSideElevation,
        left: number,
        heightsRef: readonly [number, number, number],
        measurerRef: InputGizmo2DPainter.TextMeasurer,
    ): void {
        for (let i = DoomMapDynamicState.UPPER; i <= DoomMapDynamicState.LOWER; i++) {
            const height = heightsRef[i]!;
            if (Number.isNaN(height)) {
                continue;
            }
            const name = elevation.getTextureName(i);
            const width = measurerRef.getTextWidth(name, DoomLineSideElevationPainter.FONT_SIZE);
            const right = left - DoomLineSideElevationPainter.NAME_GAP;
            outRef.addOverlayRectangle(
                right - width - 4.0,
                height - DoomLineSideElevationPainter.NAME_STEP / 2.0,
                width + 8.0,
                DoomLineSideElevationPainter.NAME_STEP,
                DoomLineSideElevationPainter.BLACK,
            );
            outRef.addOverlayLabel(
                right - width / 2.0,
                height,
                name,
                DoomLineSideElevationPainter.YELLOW,
                DoomLineSideElevationPainter.FONT_SIZE,
                Gizmo2DDrawList.Alignment.CENTER,
            );
        }
    }

    /**
    The name of the side and its size in map units, such as "sideDef[483]  64 x 72"
    */
    public static getName(elevation: DoomLineSideElevation): string {
        return (
            "sideDef[" +
            String(elevation.getLineSide()) +
            "]  " +
            String(Math.round(elevation.getLength())) +
            " x " +
            String(Math.round(elevation.getHeight()))
        );
    }
}
