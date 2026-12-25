import { ArrayList } from "../../../../java/util/ArrayList.js";
import type { DoomTextureComposition } from "../../media/doom/DoomTextureComposition.js";
import type { InputGizmo2DPainter } from "../gizmo/InputGizmo2DPainter.js";
import { DoomTextureCompositionPainter } from "./DoomTextureCompositionPainter.js";
import { DoomTextureLumpPainter } from "./DoomTextureLumpPainter.js";

/**
Port of `vsdk.toolkit.render.doom.DoomTextureCompositionLayout`.

The places of a DoomTextureComposition in the HUD of a viewport: at the right, the column of its labels
(DoomTextureCompositionPainter); at the left of it, the composed texture and its patches taken apart, in rows, beside
the texture or under it, whichever gives the larger pictures. Each patch has over it the lines that tell which one it
is.

The patches have the largest whole factor with which all of them fit with their lines, and the texture that one or a
larger one when there is room. With so many patches that they do not fit with their lines at the size of their texels,
their lines are only their number, and after that they are reduced.

All the rectangles are left, top, right and bottom, in whole pixels from the upper left corner of the viewport.
*/
export class DoomTextureCompositionLayout {
    public static readonly TILE_FONT_SIZE = 14;
    public static readonly TILE_LINE_HEIGHT = 20;
    /** The distance between the pictures of the patches, in pixels */
    public static readonly TILE_GAP = 14;
    private static readonly SMALLEST_FRACTION = 8;

    /// BORROW: composition of the caller; must outlive this layout
    private readonly compositionRef: DoomTextureComposition;
    private readonly columnWidth: number;
    private readonly lineWidths: number[];
    private readonly numberWidths: number[];
    private readonly roomWidth: number;
    private readonly roomHeight: number;
    private readonly texture: [number, number, number, number];
    private readonly tiles: ArrayList<[number, number, number, number]>;
    private textureScale = 0;
    private patchScale = 0;
    private detailed = false;
    private beside = false;
    // The size of the rows of patches of the last call to arrange
    private rowsWidth = 0;
    private rowsHeight = 0;

    /**
    @param measurerRef measures the text as the backend draws it
    */
    /// BORROW: `measurerRef`: valid during the call
    public constructor(
        composition: DoomTextureComposition,
        viewportWidth: number,
        viewportHeight: number,
        measurerRef: InputGizmo2DPainter.TextMeasurer,
    ) {
        const margin = DoomTextureLumpPainter.MARGIN;
        const count = composition.getPatchCount();
        this.compositionRef = composition;
        let widest = DoomTextureCompositionLayout.widestOf(
            DoomTextureCompositionPainter.getLabels(composition),
            DoomTextureLumpPainter.FONT_SIZE,
            measurerRef,
        );
        this.lineWidths = new Array<number>(count).fill(0);
        this.numberWidths = new Array<number>(count).fill(0);
        for (let p = 0; p < count; p++) {
            // The lines of the selected patch are in the column: it does not change of width with the selection
            widest = Math.max(
                widest,
                DoomTextureCompositionLayout.widestOf(
                    DoomTextureCompositionPainter.getPatchLabels(composition, p),
                    DoomTextureLumpPainter.FONT_SIZE,
                    measurerRef,
                ),
            );
            this.lineWidths[p] = DoomTextureCompositionLayout.widestOf(
                DoomTextureCompositionPainter.getTileLabels(composition, p, true),
                DoomTextureCompositionLayout.TILE_FONT_SIZE,
                measurerRef,
            );
            this.numberWidths[p] = DoomTextureCompositionLayout.widestOf(
                DoomTextureCompositionPainter.getTileLabels(composition, p, false),
                DoomTextureCompositionLayout.TILE_FONT_SIZE,
                measurerRef,
            );
        }
        this.columnWidth = Math.ceil(widest);
        this.roomWidth = Math.max(1, viewportWidth - 2 * margin - this.columnWidth - DoomTextureLumpPainter.GAP);
        this.roomHeight = Math.max(1, viewportHeight - 2 * margin);
        this.tiles = new ArrayList<[number, number, number, number]>();
        this.chooseScales();

        this.fits(this.textureScale, this.patchScale, this.detailed, this.beside);
        const gap = DoomTextureLumpPainter.GAP;
        const textureWidth = this.textureScale * composition.getTexture().getWidth();
        const textureHeight = this.textureScale * composition.getTexture().getHeight();
        const textureBlock = textureHeight + DoomTextureLumpPainter.LINE_HEIGHT;
        const totalWidth = this.beside ? textureWidth + gap + this.rowsWidth : Math.max(textureWidth, this.rowsWidth);
        const totalHeight = this.beside
            ? Math.max(textureBlock, this.rowsHeight)
            : textureBlock + gap + this.rowsHeight;
        const left = margin + Math.trunc(Math.max(0, this.roomWidth - totalWidth) / 2);
        const top = margin + Math.trunc(Math.max(0, this.roomHeight - totalHeight) / 2);
        const textureLeft = this.beside ? left : left + Math.trunc((totalWidth - textureWidth) / 2);
        const textureTop = this.beside ? top + Math.trunc((totalHeight - textureBlock) / 2) : top;
        this.texture = [textureLeft, textureTop, textureLeft + textureWidth, textureTop + textureHeight];
        const rowsLeft = this.beside ? left + textureWidth + gap : left + Math.trunc((totalWidth - this.rowsWidth) / 2);
        const rowsTop = this.beside ? top + Math.trunc((totalHeight - this.rowsHeight) / 2) : top + textureBlock + gap;
        for (let p = 0; p < count; p++) {
            const tile = this.tiles.get(p);
            this.tiles.set(p, [tile[0] + rowsLeft, tile[1] + rowsTop, tile[2] + rowsLeft, tile[3] + rowsTop]);
        }
    }

    /// BORROW: `measurerRef`: valid during the call
    private static widestOf(
        labels: ArrayList<string>,
        fontSize: number,
        measurerRef: InputGizmo2DPainter.TextMeasurer,
    ): number {
        let width = 0.0;
        for (let i = 0; i < labels.size(); i++) {
            width = Math.max(width, measurerRef.getTextWidth(labels.get(i), fontSize));
        }
        return width;
    }

    private chooseScales(): void {
        const picture = this.compositionRef.getTexture();
        const largest = picture.isEmpty()
            ? 1
            : Math.max(
                  1,
                  Math.min(
                      Math.trunc(this.roomWidth / picture.getWidth()),
                      Math.trunc(this.roomHeight / picture.getHeight()),
                  ),
              );
        for (let lines = 1; lines >= 0; lines--) {
            for (let scale = largest; scale >= 1; scale--) {
                if (this.choose(scale, scale, lines === 1, largest)) {
                    return;
                }
            }
        }
        for (let fraction = 2; fraction <= DoomTextureCompositionLayout.SMALLEST_FRACTION; fraction *= 2) {
            if (this.choose(1, 1.0 / fraction, false, 1)) {
                return;
            }
        }
        this.textureScale = 1;
        this.patchScale = 1.0 / DoomTextureCompositionLayout.SMALLEST_FRACTION;
        this.detailed = false;
        this.beside = true;
    }

    /**
    Takes the scales when the pictures fit with them, with the larger texture that the patches leave room for
    */
    private choose(scale: number, ofPatches: number, withLines: boolean, largest: number): boolean {
        let chosen = false;
        for (let side = 1; side >= 0; side--) {
            let candidate = scale;
            if (!this.fits(candidate, ofPatches, withLines, side === 1)) {
                continue;
            }
            while (candidate < largest && this.fits(candidate + 1, ofPatches, withLines, side === 1)) {
                candidate++;
            }
            if (!chosen || candidate > this.textureScale) {
                this.textureScale = candidate;
                this.patchScale = ofPatches;
                this.detailed = withLines;
                this.beside = side === 1;
                chosen = true;
            }
        }
        return chosen;
    }

    private fits(scale: number, ofPatches: number, withLines: boolean, atTheSide: boolean): boolean {
        const width = scale * this.compositionRef.getTexture().getWidth();
        const height = scale * this.compositionRef.getTexture().getHeight() + DoomTextureLumpPainter.LINE_HEIGHT;
        const gap = DoomTextureLumpPainter.GAP;
        const freeWidth = atTheSide ? this.roomWidth - width - gap : this.roomWidth;
        const freeHeight = atTheSide ? this.roomHeight : this.roomHeight - height - gap;
        return (
            this.arrange(Math.max(1, freeWidth), ofPatches, withLines) &&
            width <= this.roomWidth &&
            height <= this.roomHeight &&
            this.rowsHeight <= freeHeight
        );
    }

    /**
    Puts the pictures of the patches in rows, from the upper left corner of the rows
    @return whether each patch is as narrow as the rows
    */
    private arrange(width: number, scale: number, withLines: boolean): boolean {
        const linesHeight = (withLines ? 2 : 1) * DoomTextureCompositionLayout.TILE_LINE_HEIGHT;
        let narrow = true;
        let x = 0;
        let y = 0;
        let rowHeight = 0;
        this.tiles.clear();
        this.rowsWidth = 0;
        for (let p = 0; p < this.compositionRef.getPatchCount(); p++) {
            const picture = this.compositionRef.getPatchPicture(p);
            const pictureWidth = Math.ceil(scale * picture.getWidth());
            const pictureHeight = Math.ceil(scale * picture.getHeight());
            const tileWidth = Math.max(
                pictureWidth,
                Math.ceil(withLines ? this.lineWidths[p]! : this.numberWidths[p]!),
            );
            if (x > 0 && x + tileWidth > width) {
                x = 0;
                y += rowHeight + DoomTextureCompositionLayout.TILE_GAP;
                rowHeight = 0;
            }
            narrow = narrow && tileWidth <= width;
            this.tiles.add([x, y + linesHeight, x + pictureWidth, y + linesHeight + pictureHeight]);
            this.rowsWidth = Math.max(this.rowsWidth, x + tileWidth);
            rowHeight = Math.max(rowHeight, linesHeight + pictureHeight);
            x += tileWidth + DoomTextureCompositionLayout.TILE_GAP;
        }
        this.rowsHeight = y + rowHeight;
        return narrow;
    }

    /** @return the width of the column of the labels, with the lines of any patch */
    public getColumnWidth(): number {
        return this.columnWidth;
    }

    public getTextureScale(): number {
        return this.textureScale;
    }

    /** @return the factor of the patches taken apart, below 1 when they are reduced */
    public getPatchScale(): number {
        return this.patchScale;
    }

    /** @return whether the lines of each patch tell its name and its place, or only its number */
    public isDetailed(): boolean {
        return this.detailed;
    }

    public getTextureRectangle(): [number, number, number, number] {
        return this.texture.slice() as [number, number, number, number];
    }

    /** @return the picture of a patch taken apart */
    public getPatchRectangle(patch: number): [number, number, number, number] {
        return this.tiles.get(patch).slice() as [number, number, number, number];
    }

    /** @return the patch inside the texture, cut to it, or null when it is out of it */
    public getPatchFrame(patch: number): [number, number, number, number] | null {
        const picture = this.compositionRef.getPatchPicture(patch);
        const x = this.compositionRef.getPlacement(patch).getOriginX();
        const y = this.compositionRef.getPlacement(patch).getOriginY();
        const left = Math.max(0, x);
        const top = Math.max(0, y);
        const right = Math.min(this.compositionRef.getTexture().getWidth(), x + picture.getWidth());
        const bottom = Math.min(this.compositionRef.getTexture().getHeight(), y + picture.getHeight());
        if (right <= left || bottom <= top) {
            return null;
        }
        return [
            this.texture[0] + this.textureScale * left,
            this.texture[1] + this.textureScale * top,
            this.texture[0] + this.textureScale * right,
            this.texture[1] + this.textureScale * bottom,
        ];
    }
}
