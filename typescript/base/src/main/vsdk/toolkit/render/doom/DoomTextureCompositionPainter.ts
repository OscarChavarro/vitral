import { ArrayList } from "../../../../java/util/ArrayList.js";
import { ColorRgb } from "../../common/color/ColorRgb.js";
import { PastelColors } from "../../common/color/PastelColors.js";
import type { DoomTextureComposition } from "../../media/doom/DoomTextureComposition.js";
import { Gizmo2DDrawList } from "../gizmo/Gizmo2DDrawList.js";
import type { InputGizmo2DPainter } from "../gizmo/InputGizmo2DPainter.js";
import { DoomTextureCompositionLayout } from "./DoomTextureCompositionLayout.js";
import { DoomTextureLumpPainter } from "./DoomTextureLumpPainter.js";

/**
Port of `vsdk.toolkit.render.doom.DoomTextureCompositionPainter`.

Paints how a wall texture is made of its patches (DoomTextureComposition), over what the viewport shows: the composed
texture with each patch inside a frame of a color of its own and with its number, and the patches taken apart, each
one inside a frame of the same color, under its number, its name, its index in PNAMES and the texel where it goes. In
the column of the upper right corner, the name of the texture, its size, its number of patches and the lump that
defines it, and the lines of the selected patch, which has white and wider frames.

An adapter draws the pictures as textured rectangles, without interpolation, where DoomTextureCompositionLayout places
them, and then the list of paint.
*/
export class DoomTextureCompositionPainter {
    public static readonly FRAME_WIDTH = 3.0;
    public static readonly SELECTED_FRAME_WIDTH = 6.0;
    private static readonly WHITE = new ColorRgb(1.0, 1.0, 1.0);
    private static readonly BLACK = new ColorRgb(0.0, 0.0, 0.0);

    private constructor() {}

    /**
    The color of the frames of a patch
    */
    public static getPatchColor(patch: number): ColorRgb {
        return PastelColors.colorOf(0.0, patch);
    }

    /**
    The lines of the texture, such as "STARTAN3", "Type: WALL TEXTURE", "128 x 128 pixels, 2 patches" and
    "TEXTURE1, texture[101]"
    */
    public static getLabels(composition: DoomTextureComposition): ArrayList<string> {
        const definition = composition.getDefinition();
        const count = composition.getPatchCount();
        const labels = new ArrayList<string>();
        labels.add(definition.getName());
        labels.add("Type: WALL TEXTURE");
        labels.add(
            definition.getWidth() +
                " x " +
                definition.getHeight() +
                " pixels, " +
                count +
                (count === 1 ? " patch" : " patches"),
        );
        labels.add(composition.getLump() + ", texture[" + composition.getIndex() + "]");
        return labels;
    }

    /**
    The lines of the selected patch, such as "patch[1]: SW11_2", "PNAMES[103] at (48, 40)" and "32 x 64 pixels"
    */
    public static getPatchLabels(composition: DoomTextureComposition, patch: number): ArrayList<string> {
        const picture = composition.getPatchPicture(patch);
        const labels = new ArrayList<string>();
        labels.add("patch[" + patch + "]: " + composition.getPlacement(patch).getPatchName());
        labels.add(DoomTextureCompositionPainter.getPlaceLabel(composition, patch));
        labels.add(picture.isEmpty() ? "not in the WAD" : picture.getWidth() + " x " + picture.getHeight() + " pixels");
        return labels;
    }

    private static getPlaceLabel(composition: DoomTextureComposition, patch: number): string {
        const placement = composition.getPlacement(patch);
        return (
            "PNAMES[" +
            placement.getPatchIndex() +
            "] at (" +
            placement.getOriginX() +
            ", " +
            placement.getOriginY() +
            ")"
        );
    }

    /**
    The lines over a patch taken apart, such as "1: SW11_2" and "PNAMES[103] at (48, 40)", or only "1"
    */
    public static getTileLabels(
        composition: DoomTextureComposition,
        patch: number,
        detailed: boolean,
    ): ArrayList<string> {
        const labels = new ArrayList<string>();
        if (!detailed) {
            labels.add("" + patch);
            return labels;
        }
        labels.add(patch + ": " + composition.getPlacement(patch).getPatchName());
        labels.add(DoomTextureCompositionPainter.getPlaceLabel(composition, patch));
        return labels;
    }

    /**
    The line under the texture, such as "Scale 3:1", or "Scale 3:1, patches 1:2" when they have another one
    */
    public static getScaleLabel(layout: DoomTextureCompositionLayout): string {
        const patchScale = layout.getPatchScale();
        const label = "Scale " + layout.getTextureScale() + ":1";
        if (patchScale === layout.getTextureScale()) {
            return label;
        }
        return label + ", patches " + (patchScale < 1.0 ? "1:" + Math.round(1.0 / patchScale) : patchScale + ":1");
    }

    /**
    Adds a line of text over black, from its left side
    */
    private static addLabel(
        out: Gizmo2DDrawList,
        text: string,
        left: number,
        top: number,
        color: ColorRgb,
        fontSize: number,
        lineHeight: number,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const width = measurer.getTextWidth(text, fontSize);
        out.addOverlayRectangle(
            left - 3.0,
            top + 1.0,
            width + 6.0,
            lineHeight - 2.0,
            DoomTextureCompositionPainter.BLACK,
        );
        out.addOverlayLabel(
            left + width / 2.0,
            top + lineHeight / 2.0,
            text,
            color,
            fontSize,
            Gizmo2DDrawList.Alignment.CENTER,
        );
    }

    /**
    Adds lines of text at the right side of the viewport
    @return the top of the line after them
    */
    private static addColumn(
        out: Gizmo2DDrawList,
        labels: ArrayList<string>,
        top: number,
        color: ColorRgb,
        viewportWidth: number,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): number {
        const fontSize = DoomTextureLumpPainter.FONT_SIZE;
        const lineHeight = DoomTextureLumpPainter.LINE_HEIGHT;
        let lineTop = top;
        for (let i = 0; i < labels.size(); i++) {
            const width = measurer.getTextWidth(labels.get(i), fontSize);
            DoomTextureCompositionPainter.addLabel(
                out,
                labels.get(i),
                viewportWidth - DoomTextureLumpPainter.MARGIN - width,
                lineTop,
                color,
                fontSize,
                lineHeight,
                measurer,
            );
            lineTop += lineHeight;
        }
        return lineTop;
    }

    /**
    Adds a frame around a rectangle
    @param distance from the rectangle to the middle of the lines of the frame, negative for a frame inside it
    */
    private static addFrame(
        out: Gizmo2DDrawList,
        r: [number, number, number, number],
        distance: number,
        color: ColorRgb,
        width: number,
    ): void {
        const left = r[0] - distance;
        const top = r[1] - distance;
        const right = r[2] + distance;
        const bottom = r[3] + distance;
        const corner = width / 2.0;
        out.addOverlayLine(left - corner, top, right + corner, top, color, width);
        out.addOverlayLine(right, top, right, bottom, color, width);
        out.addOverlayLine(right + corner, bottom, left - corner, bottom, color, width);
        out.addOverlayLine(left, bottom, left, top, color, width);
    }

    private static overlaps(
        rectangles: ArrayList<[number, number, number, number]>,
        r: [number, number, number, number],
    ): boolean {
        for (let i = 0; i < rectangles.size(); i++) {
            const other = rectangles.get(i);
            if (r[0] < other[2] && other[0] < r[2] && r[1] < other[3] && other[1] < r[3]) {
                return true;
            }
        }
        return false;
    }

    /**
    Adds the number of each patch in the upper left corner of its frame, at the right of the numbers that are there,
    when the frame has room for it
    */
    private static addNumbers(
        out: Gizmo2DDrawList,
        composition: DoomTextureComposition,
        layout: DoomTextureCompositionLayout,
        selectedPatch: number,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const fontSize = DoomTextureCompositionLayout.TILE_FONT_SIZE;
        const lineHeight = DoomTextureCompositionLayout.TILE_LINE_HEIGHT;
        const numbers = new ArrayList<[number, number, number, number]>();
        for (let p = 0; p < composition.getPatchCount(); p++) {
            const frame = layout.getPatchFrame(p);
            if (frame === null) {
                continue;
            }
            const width = measurer.getTextWidth("" + p, fontSize) + 6;
            let number: [number, number, number, number] = [
                frame[0] + 3,
                frame[1] + 3,
                frame[0] + 3 + width,
                frame[1] + 3 + lineHeight,
            ];
            while (number[2] <= frame[2] && DoomTextureCompositionPainter.overlaps(numbers, number)) {
                number = [number[0] + width, number[1], number[2] + width, number[3]];
            }
            if (number[2] <= frame[2] && number[3] <= frame[3]) {
                numbers.add(number);
                DoomTextureCompositionPainter.addLabel(
                    out,
                    "" + p,
                    number[0] + 3.0,
                    number[1],
                    p === selectedPatch
                        ? DoomTextureCompositionPainter.WHITE
                        : DoomTextureCompositionPainter.getPatchColor(p),
                    fontSize,
                    lineHeight,
                    measurer,
                );
            }
        }
    }

    /**
    Adds the frames of the pictures and the labels
    @param layout the places of the pictures in the viewport
    @param selectedPatch the patch to highlight, or -1 for none
    @param measurer measures the text as the backend draws it, to put it over black
    */
    public static paint(
        out: Gizmo2DDrawList,
        composition: DoomTextureComposition,
        layout: DoomTextureCompositionLayout,
        selectedPatch: number,
        viewportWidth: number,
        measurer: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const fontSize = DoomTextureLumpPainter.FONT_SIZE;
        const lineHeight = DoomTextureLumpPainter.LINE_HEIGHT;
        const selected = selectedPatch >= 0 && selectedPatch < composition.getPatchCount();
        const top = DoomTextureCompositionPainter.addColumn(
            out,
            DoomTextureCompositionPainter.getLabels(composition),
            DoomTextureLumpPainter.MARGIN,
            DoomTextureCompositionPainter.WHITE,
            viewportWidth,
            measurer,
        );
        if (selected) {
            DoomTextureCompositionPainter.addColumn(
                out,
                DoomTextureCompositionPainter.getPatchLabels(composition, selectedPatch),
                top + lineHeight / 2.0,
                DoomTextureCompositionPainter.getPatchColor(selectedPatch),
                viewportWidth,
                measurer,
            );
        }

        const texture = layout.getTextureRectangle();
        const scale = DoomTextureCompositionPainter.getScaleLabel(layout);
        DoomTextureCompositionPainter.addFrame(
            out,
            texture,
            DoomTextureCompositionPainter.FRAME_WIDTH / 2.0,
            DoomTextureCompositionPainter.WHITE,
            DoomTextureCompositionPainter.FRAME_WIDTH,
        );
        DoomTextureCompositionPainter.addLabel(
            out,
            scale,
            (texture[0] + texture[2] - measurer.getTextWidth(scale, fontSize)) / 2.0,
            texture[3] + 4.0,
            DoomTextureCompositionPainter.WHITE,
            fontSize,
            lineHeight,
            measurer,
        );
        for (let p = 0; p < composition.getPatchCount(); p++) {
            const frame = layout.getPatchFrame(p);
            if (frame !== null) {
                DoomTextureCompositionPainter.addFrame(
                    out,
                    frame,
                    -DoomTextureCompositionPainter.FRAME_WIDTH / 2.0,
                    DoomTextureCompositionPainter.getPatchColor(p),
                    DoomTextureCompositionPainter.FRAME_WIDTH,
                );
            }
            const tile = layout.getPatchRectangle(p);
            const lines = DoomTextureCompositionPainter.getTileLabels(composition, p, layout.isDetailed());
            const tileLine = DoomTextureCompositionLayout.TILE_LINE_HEIGHT;
            for (let i = 0; i < lines.size(); i++) {
                DoomTextureCompositionPainter.addLabel(
                    out,
                    lines.get(i),
                    tile[0],
                    tile[1] - 3.0 - (lines.size() - i) * tileLine,
                    p === selectedPatch
                        ? DoomTextureCompositionPainter.WHITE
                        : DoomTextureCompositionPainter.getPatchColor(p),
                    DoomTextureCompositionLayout.TILE_FONT_SIZE,
                    tileLine,
                    measurer,
                );
            }
            if (tile[2] > tile[0] && p !== selectedPatch) {
                DoomTextureCompositionPainter.addFrame(
                    out,
                    tile,
                    DoomTextureCompositionPainter.FRAME_WIDTH / 2.0,
                    DoomTextureCompositionPainter.getPatchColor(p),
                    DoomTextureCompositionPainter.FRAME_WIDTH,
                );
            }
        }
        if (selected) {
            const frame = layout.getPatchFrame(selectedPatch);
            if (frame !== null) {
                DoomTextureCompositionPainter.addFrame(
                    out,
                    frame,
                    -DoomTextureCompositionPainter.SELECTED_FRAME_WIDTH / 2.0,
                    DoomTextureCompositionPainter.WHITE,
                    DoomTextureCompositionPainter.SELECTED_FRAME_WIDTH,
                );
            }
            const tile = layout.getPatchRectangle(selectedPatch);
            if (tile[2] > tile[0]) {
                DoomTextureCompositionPainter.addFrame(
                    out,
                    tile,
                    DoomTextureCompositionPainter.SELECTED_FRAME_WIDTH / 2.0,
                    DoomTextureCompositionPainter.WHITE,
                    DoomTextureCompositionPainter.SELECTED_FRAME_WIDTH,
                );
            }
        }
        DoomTextureCompositionPainter.addNumbers(out, composition, layout, selectedPatch, measurer);
    }
}
