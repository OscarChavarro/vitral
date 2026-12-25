import { IOException } from "../../../java/io/IOException.js";
import { VSDK } from "../common/VSDK.js";
import { Logger } from "../common/logging/Logger.js";
import type { Camera } from "../environment/camera/Camera.js";
import type { Image } from "../media/image/Image.js";
import type { RGBAImageUncompressed } from "../media/image/RGBAImageUncompressed.js";
import { RGBAPixel } from "../media/image/RGBAPixel.js";
import { RGBPixel } from "../media/image/RGBPixel.js";
import { KeyEvent } from "./KeyEvent.js";
import { PresentationElement } from "./PresentationElement.js";

/**
Reads the image of a `HudIcon` from its file name: Java's
`ImagePersistence.importRGBA(new File(imageFilename))`. `@vitral/base` has no
file access, so each runtime that has one registers its reader with
`HudIcon.setImageImporter` (i.e. `ImagePersistenceRasterImport.importRGBA` in
`@vitral/fs`). It throws, as Java's import does, when the image cannot be read.
*/
export type HudIconImageImporter = (imageFilename: string) => RGBAImageUncompressed;

/**
A button-like image of a head-up display: an image at a position of the
viewport, with an interaction area and the key that a click on it means.

The position follows the X11 geometry style: a negative coordinate is the
distance from the right (or bottom) border of the viewport to the right (or
bottom) border of the icon. The size of the interaction area is the given
one, or that of the image when it is 0 or less.
*/
export class HudIcon extends PresentationElement {
    private static imageImporter: HudIconImageImporter | null = null;

    /// Image to show, can be null
    /// OWN: part of this object until `HudIcon.setImage`
    private image: RGBAImageUncompressed | null;

    /// Position in the viewport, with 0, 0 at its top left corner; a
    /// negative value is measured from the right or bottom border
    private x: number;
    private y: number;

    /// Size of the interaction area; 0 or less means the size of the image
    private xSize: number;
    private ySize: number;

    /// Key code (see `KeyEvent`) that a click on the icon means
    private readonly keyEvent: number;

    /**
    @param x horizontal position, negative from the right border
    @param y vertical position, negative from the bottom border
    @param xSize width of the interaction area, 0 for that of the image
    @param ySize height of the interaction area, 0 for that of the image
    @param imageFilename image to show, or null for none
    @param keyEvent key code that a click on the icon means
    */
    public constructor(
        x: number,
        y: number,
        xSize: number,
        ySize: number,
        imageFilename: string | null,
        keyEvent: number,
    ) {
        super();
        this.x = x;
        this.y = y;
        this.xSize = xSize;
        this.ySize = ySize;
        this.keyEvent = keyEvent;
        this.image = null;
        if (imageFilename !== null) {
            this.loadImage(imageFilename);
        }
    }

    /**
    @param importer the reader every later `HudIcon` uses for its image file,
    or null for none (the icons then take Java's "Image not found" branch)
    */
    public static setImageImporter(importer: HudIconImageImporter | null): void {
        HudIcon.imageImporter = importer;
    }

    private loadImage(imageFilename: string): void {
        /// BORROW: object of another owner; valid in this function
        let imageRef: RGBAImageUncompressed;
        try {
            const importer: HudIconImageImporter | null = HudIcon.imageImporter;
            if (importer === null) {
                throw new IOException("No image importer registered for " + imageFilename);
            }
            imageRef = importer(imageFilename);
        } catch (e) {
            Logger.reportMessageWithException(
                this,
                VSDK.WARNING,
                "HudIcon",
                "Image not found",
                e instanceof Error ? e : null,
            );
            this.image = null;
            return;
        }
        this.image = imageRef;
        if (this.xSize === 0) {
            this.xSize = imageRef.getXSize();
        }
        if (this.ySize === 0) {
            this.ySize = imageRef.getYSize();
        }
    }

    /**
    @return the width of the interaction area: the given one, or that of the
    image when it is 0 or less (0 without image)
    */
    private effectiveXSize(): number {
        if (this.xSize > 0 || this.image === null) {
            return Math.max(this.xSize, 0);
        }
        return this.image.getXSize();
    }

    /**
    @return the height of the interaction area: the given one, or that of the
    image when it is 0 or less (0 without image)
    */
    private effectiveYSize(): number {
        if (this.ySize > 0 || this.image === null) {
            return Math.max(this.ySize, 0);
        }
        return this.image.getYSize();
    }

    /**
    @return the coordinate of the left (or top) border of the icon in a
    viewport of the given size, resolving a negative position from the
    right (or bottom) border
    */
    private static resolve(position: number, size: number, viewportSize: number): number {
        if (position < 0) {
            return viewportSize - size + position;
        }
        return position;
    }

    /**
    Given a (x, y) coordinate in screen reference system (with 0, 0 coordinate
    on top left corner of screen), this method determines if that coordinate
    falls between current hud icon.
    @param inX horizontal coordinate
    @param inY vertical coordinate
    @param c camera whose viewport holds the icon
    @return true if current coordinate lies inside HudIcon with respect to
    camera's viewport configuration, false otherwise
    */
    public doIntersection(inX: number, inY: number, c: Camera): boolean {
        return this.doIntersectionWithMargin(inX, inY, 0, c);
    }

    /**
    Given a (x, y) coordinate in screen reference system (with 0, 0 coordinate
    on top left corner of screen), this method determines if that coordinate
    falls between current hud icon. This version takes into account a gravity
    range around base rectangles.
    @param inX horizontal coordinate
    @param inY vertical coordinate
    @param gravity pixels added around the interaction area
    @param c camera whose viewport holds the icon
    @return true if current coordinate lies inside HudIcon with respect to
    camera's viewport configuration, false otherwise
    */
    public doIntersectionWithGravity(inX: number, inY: number, gravity: number, c: Camera): boolean {
        return this.doIntersection(inX, inY, c) || this.doIntersectionWithMargin(inX, inY, gravity, c);
    }

    private doIntersectionWithMargin(inX: number, inY: number, margin: number, c: Camera): boolean {
        const currentXSize: number = this.effectiveXSize();
        const currentYSize: number = this.effectiveYSize();
        const xx: number = HudIcon.resolve(this.x, currentXSize, Math.trunc(c.getViewportXSize()));
        const yy: number = HudIcon.resolve(this.y, currentYSize, Math.trunc(c.getViewportYSize()));

        return (
            inX >= xx - margin &&
            inX <= xx + margin + currentXSize &&
            inY >= yy - margin &&
            inY <= yy + margin + currentYSize
        );
    }

    /**
    Generates a segment of HTML1 code to encode current icon over a map for
    simple image interaction.
    @param baseUrl prefix of the link, followed by the name of the key
    @return a string representing contents
    */
    public getMapTag(baseUrl: string): string {
        return (
            '    <AREA SHAPE="rect" COORDS="' +
            this.getX() +
            ", " +
            this.getY() +
            ", " +
            (this.getX() + this.xSize) +
            ", " +
            (this.getY() + this.ySize) +
            '" HREF="' +
            baseUrl +
            KeyEvent.getKeyName(this.getKeyEvent()) +
            '" ' +
            'style="cursor: default;"' +
            "/>"
        );
    }

    /**
    Draws the opaque pixels of the image (alpha over 250) over an output
    image, at the position of the icon in it; the pixels that fall outside
    the output image are skipped.
    @param outputRef Image to where pixels will be drawn
    */
    /// BORROW: `outputRef`: valid during the call
    public overWritePixels(outputRef: Image): void {
        if (this.image === null) {
            return;
        }

        const myXSize: number = this.image.getXSize();
        const myYSize: number = this.image.getYSize();
        const left: number = HudIcon.resolve(this.x, myXSize, outputRef.getXSize());
        const top: number = HudIcon.resolve(this.y, myYSize, outputRef.getYSize());
        const origin: RGBAPixel = new RGBAPixel();
        const target: RGBPixel = new RGBPixel();

        for (let xi = 0; xi < myXSize; xi++) {
            const outX: number = xi + left;
            if (outX < 0 || outX >= outputRef.getXSize()) {
                continue;
            }
            for (let yi = 0; yi < myYSize; yi++) {
                const outY: number = yi + top;
                if (outY < 0 || outY >= outputRef.getYSize()) {
                    continue;
                }
                this.image.getPixelRgba(xi, yi, origin);
                if (VSDK.signedByte2unsignedInteger(origin.getA()) > 250) {
                    target.setR(origin.getR());
                    target.setG(origin.getG());
                    target.setB(origin.getB());
                    outputRef.putPixelRgb(outX, outY, target);
                }
            }
        }
    }

    /**
    @return the image
    */
    /// BORROW (return): attribute `image`
    public getImage(): RGBAImageUncompressed | null {
        return this.image;
    }

    /**
    @param image the image to set
    */
    /// OWN: `image`: ownership passes to this icon; held until it is replaced or released with it
    public setImage(image: RGBAImageUncompressed | null): void {
        this.image = image;
    }

    public override toString(): string {
        return (
            "ICON -> x:" +
            this.getX() +
            " y: " +
            this.getY() +
            " xSize: " +
            this.xSize +
            " ySize: " +
            this.ySize +
            " img: " +
            (this.image !== null ? "LOADED" : "null") +
            " keyEvent: " +
            KeyEvent.getKeyName(this.getKeyEvent()) +
            "\n"
        );
    }

    /**
    @return the x
    */
    public getX(): number {
        return this.x;
    }

    /**
    @param x the x to set
    */
    public setX(x: number): void {
        this.x = x;
    }

    /**
    @return the y
    */
    public getY(): number {
        return this.y;
    }

    /**
    @param y the y to set
    */
    public setY(y: number): void {
        this.y = y;
    }

    /**
    @return the key code that a click on the icon means
    */
    public getKeyEvent(): number {
        return this.keyEvent;
    }
}
