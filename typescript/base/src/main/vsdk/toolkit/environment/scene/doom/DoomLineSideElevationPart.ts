/**
Port of `vsdk.toolkit.environment.scene.doom.DoomLineSideElevationPart`.

A rectangle of a wall seen from the front (DoomLineSideElevation): its place along the wall and in height, in map units,
and the texels of its image at its corners. The column goes from firstColumn to lastColumn with the length of the wall,
and the row from bottomRow to topRow with the height; they repeat with the size of the image, and those of a scrolling
part are one column further at each tic.
*/
export class DoomLineSideElevationPart {
    private readonly image: string;
    private readonly start: number;
    private readonly end: number;
    private readonly bottom: number;
    private readonly top: number;
    private readonly firstColumn: number;
    private readonly lastColumn: number;
    private readonly bottomRow: number;
    private readonly topRow: number;
    private readonly scrolling: boolean;
    private readonly sidePart: number;

    public constructor(
        inImage: string,
        inStart: number,
        inEnd: number,
        inBottom: number,
        inTop: number,
        inFirstColumn: number,
        inLastColumn: number,
        inBottomRow: number,
        inTopRow: number,
        inScrolling: boolean,
        inSidePart: number,
    ) {
        this.image = inImage;
        this.start = inStart;
        this.end = inEnd;
        this.bottom = inBottom;
        this.top = inTop;
        this.firstColumn = inFirstColumn;
        this.lastColumn = inLastColumn;
        this.bottomRow = inBottomRow;
        this.topRow = inTopRow;
        this.scrolling = inScrolling;
        this.sidePart = inSidePart;
    }

    /**
    The name of its wall texture, or empty when the side has none there
    */
    public getImage(): string {
        return this.image;
    }

    /**
    The distances of its ends from the start of the side
    */
    public getStart(): number {
        return this.start;
    }

    public getEnd(): number {
        return this.end;
    }

    public getBottom(): number {
        return this.bottom;
    }

    public getTop(): number {
        return this.top;
    }

    public getFirstColumn(): number {
        return this.firstColumn;
    }

    public getLastColumn(): number {
        return this.lastColumn;
    }

    public getBottomRow(): number {
        return this.bottomRow;
    }

    public getTopRow(): number {
        return this.topRow;
    }

    public isScrolling(): boolean {
        return this.scrolling;
    }

    /**
    The part of the side that it belongs to: DoomMapDynamicState.UPPER, MIDDLE or LOWER
    */
    public getSidePart(): number {
        return this.sidePart;
    }
}
