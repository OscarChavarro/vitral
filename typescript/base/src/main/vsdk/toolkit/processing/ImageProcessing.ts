import { ProcessingElement } from "./ProcessingElement.js";
import type { ColorRgb } from "../common/color/ColorRgb.js";
import type { Image } from "../media/image/Image.js";
import { IndexedColorImageUncompressed } from "../media/image/IndexedColorImageUncompressed.js";
import type { RGBImageUncompressed } from "../media/image/RGBImageUncompressed.js";
import { RGBPixel } from "../media/image/RGBPixel.js";
import { javaIntCast } from "../media/image/_pixel.js";
import { VSDK } from "../common/VSDK.js";

/**
\todo  Current implementation is not well designed. This class' design should
be checked to inforce:
  - Interoperability with existing image processing toolkits/frameworks like
    JAI, ITK, Khoros, OpenCV, Matlab+ImageToolbox, ImageMagick+JMagick, GIMP,
    etc.
  - Programmability of image processing operations using GPUs
  - Filter graph approach

Java's `(int)` casts are `javaIntCast` (NaN is 0), and Java's integer divisions
are truncated. Where Java calls `IndexedColorImageUncompressed.putPixel(int,
int, byte)`, this edition calls its `putPixelByte`.
*/
export abstract class ImageProcessing extends ProcessingElement {
    private static gammaCorrection8bits(input: number, gamma: number): number {
        let a: number, b: number;
        let out: number;

        a = input / 255.0;
        b = Math.pow(a, 1.0 / gamma);
        out = javaIntCast(b * 255.0);
        return out;
    }

    /** Both Java overloads: `IndexedColorImageUncompressed` and `RGBImageUncompressed`. */
    /// BORROW: `imgRef`: valid during the call
    public static gammaCorrection(imgRef: IndexedColorImageUncompressed | RGBImageUncompressed, gamma: number): void {
        if (imgRef instanceof IndexedColorImageUncompressed) {
            ImageProcessing.gammaCorrectionIndexed(imgRef, gamma);
        } else {
            ImageProcessing.gammaCorrectionRgb(imgRef, gamma);
        }
    }

    /// BORROW: `imgRef`: valid during the call
    private static gammaCorrectionIndexed(imgRef: IndexedColorImageUncompressed, gamma: number): void {
        let x: number, y: number;
        let val: number;

        for (x = 0; x < imgRef.getXSize(); x++) {
            for (y = 0; y < imgRef.getYSize(); y++) {
                val = imgRef.getPixel(x, y);
                val = ImageProcessing.gammaCorrection8bits(val, gamma);
                imgRef.putPixelByte(x, y, VSDK.unsigned8BitInteger2signedByte(val));
            }
        }
    }

    /// BORROW: `imgRef`: valid during the call
    private static gammaCorrectionRgb(imgRef: RGBImageUncompressed, gamma: number): void {
        let x: number, y: number;
        /// OWN: released at the end of this function
        const p: RGBPixel = new RGBPixel();
        let r: number, g: number, b: number;

        for (x = 0; x < imgRef.getXSize(); x++) {
            for (y = 0; y < imgRef.getYSize(); y++) {
                imgRef.getPixelRgb(x, y, p);
                r = ImageProcessing.gammaCorrection8bits(VSDK.signedByte2unsignedInteger(p.getR()), gamma);
                g = ImageProcessing.gammaCorrection8bits(VSDK.signedByte2unsignedInteger(p.getG()), gamma);
                b = ImageProcessing.gammaCorrection8bits(VSDK.signedByte2unsignedInteger(p.getB()), gamma);
                p.setR(VSDK.unsigned8BitInteger2signedByte(r));
                p.setG(VSDK.unsigned8BitInteger2signedByte(g));
                p.setB(VSDK.unsigned8BitInteger2signedByte(b));
                imgRef.putPixelRgb(x, y, p);
            }
        }
    }

    /**
    Given the `inputRef` and `outputRef` previously created images, fills in
    `outputRef`'s space the `this` image using bilinear interpolation.
    \todo  worked well only in the growing case. Must add the shrinking
    case for area averaging.
    */
    /// BORROW: `inputRef`, `outputRef`: valid during the call
    public static resize(inputRef: Image, outputRef: Image): void {
        const xSizeIn: number = inputRef.getXSize();
        const ySizeIn: number = inputRef.getYSize();
        const xSizeOut: number = outputRef.getXSize();
        const ySizeOut: number = outputRef.getYSize();
        let u: number, v: number;
        let x: number, y: number;
        let source: ColorRgb;
        let target: RGBPixel = new RGBPixel();
        let acum: RGBPixel;

        if (xSizeOut === xSizeIn && ySizeOut === ySizeIn) {
            ImageProcessing.copy(inputRef, outputRef);
        } else if (xSizeOut > xSizeIn && ySizeOut > ySizeIn) {
            for (x = 0; x < xSizeOut; x++) {
                for (y = 0; y < ySizeOut; y++) {
                    u = x / xSizeOut;
                    v = y / ySizeOut;
                    source = inputRef.getColorRgbBiLinear(u, v);
                    target.setR(VSDK.unsigned8BitInteger2signedByte(javaIntCast(source.r() * 255)));
                    target.setG(VSDK.unsigned8BitInteger2signedByte(javaIntCast(source.g() * 255)));
                    target.setB(VSDK.unsigned8BitInteger2signedByte(javaIntCast(source.b() * 255)));
                    outputRef.putPixelRgb(x, y, target);
                }
            }
        } else {
            outputRef.init(xSizeOut, ySizeOut);
            const xf: number = xSizeIn / xSizeOut;
            const yf: number = ySizeIn / ySizeOut;
            // A dimension that grows takes one input pixel
            const xfi: number = Math.max(1, javaIntCast(xf));
            const yfi: number = Math.max(1, javaIntCast(yf));
            const w: number = Math.imul(xfi, yfi);
            let acumr: number;
            let acumg: number;
            let acumb: number;
            let xx: number, yy: number, x0: number, y0: number, x1: number, y1: number;

            acum = new RGBPixel();
            for (xx = 0; xx < xSizeOut; xx++) {
                for (yy = 0; yy < ySizeOut; yy++) {
                    acumr = acumg = acumb = 0.0;
                    x0 = javaIntCast(xx * xf);
                    x1 = (x0 + xfi) | 0;
                    for (x = x0; x < x1 && x < xSizeIn; x++) {
                        y0 = javaIntCast(yy * yf);
                        y1 = (y0 + yfi) | 0;
                        for (y = y0; y < y1 && y < ySizeIn; y++) {
                            target = inputRef.getPixelRgb(x, y);
                            acumr += VSDK.signedByte2unsignedInteger(target.getR());
                            acumg += VSDK.signedByte2unsignedInteger(target.getG());
                            acumb += VSDK.signedByte2unsignedInteger(target.getB());
                        }
                    }
                    acum.setR(VSDK.unsigned8BitInteger2signedByte(javaIntCast(acumr / w)));
                    acum.setG(VSDK.unsigned8BitInteger2signedByte(javaIntCast(acumg / w)));
                    acum.setB(VSDK.unsigned8BitInteger2signedByte(javaIntCast(acumb / w)));
                    outputRef.putPixelRgb(xx, yy, acum);
                }
            }
        }
    }

    /**
    Copies the contents from the `inputRef` image to the `outputRef` image. Note that
    this method can serve also as a format conversion between different Image
    formats (i.e. convert an RGBImageUncompressed to an IndexedColorImageUncompressed).
    */
    /// BORROW: `inputRef`, `outputRef`: valid during the call
    public static copy(inputRef: Image, outputRef: Image): void {
        const xSize: number = inputRef.getXSize();
        const ySize: number = inputRef.getYSize();
        let x: number, y: number;
        let target: RGBPixel;

        outputRef.init(xSize, ySize);

        for (x = 0; x < xSize; x++) {
            for (y = 0; y < ySize; y++) {
                target = inputRef.getPixelRgb(x, y);
                outputRef.putPixelRgb(x, y, target);
            }
        }
    }

    /**
    Takes the greater dimension of the input image, and uses it to create an
    output square image of such dimension. Then copies the input image
    centered in the output image.
    */
    /// BORROW: `inputRef`, `outputRef`: valid during the call
    public static squareFill(inputRef: Image, outputRef: Image): void {
        const xSize: number = inputRef.getXSize();
        const ySize: number = inputRef.getYSize();
        let x: number, y: number;
        let target: RGBPixel;
        let maxSize: number = xSize;

        if (ySize > maxSize) {
            maxSize = ySize;
        }

        outputRef.init(maxSize, maxSize);

        let dx: number, dy: number;
        dx = Math.trunc((maxSize - xSize) / 2);
        dy = Math.trunc((maxSize - ySize) / 2);

        for (x = 0; x < xSize; x++) {
            for (y = 0; y < ySize; y++) {
                target = inputRef.getPixelRgb(x, y);
                outputRef.putPixelRgb(x + dx, y + dy, target);
            }
        }
    }

    /**
    Grows the input image copying the input in the center of a border of
    `border` size.
    */
    /// BORROW: `inputRef`, `outputRef`: valid during the call
    public static frame(inputRef: Image, outputRef: Image, border: number): void {
        const xSize: number = inputRef.getXSize();
        const ySize: number = inputRef.getYSize();
        let x: number, y: number;
        let target: RGBPixel;

        outputRef.init(xSize + 2 * border, ySize + 2 * border);

        for (x = 0; x < xSize; x++) {
            for (y = 0; y < ySize; y++) {
                target = inputRef.getPixelRgb(x, y);
                outputRef.putPixelRgb(x + border, y + border, target);
            }
        }
    }

    /**
    This method extracts a region of interest from source image rectangle
    including points from <x0Roi, y0Roi> to <x1Roi, y1Roi>.
    */
    /// BORROW: `sourceRef`, `roiRef`: valid during the call
    public static extractRoi(
        sourceRef: Image,
        roiRef: Image,
        x0Roi: number,
        y0Roi: number,
        x1Roi: number,
        y1Roi: number,
    ): void {
        let tmp: number;
        let dx: number, dy: number;

        if (x0Roi > x1Roi) {
            tmp = x0Roi;
            x0Roi = x1Roi;
            x1Roi = tmp;
        }
        if (y0Roi > y1Roi) {
            tmp = y0Roi;
            y0Roi = y1Roi;
            y1Roi = tmp;
        }

        if (x0Roi < 0) x0Roi = 0;
        if (y0Roi < 0) y0Roi = 0;
        if (x1Roi >= sourceRef.getXSize()) x1Roi = sourceRef.getXSize() - 1;
        if (y1Roi >= sourceRef.getYSize()) y1Roi = sourceRef.getYSize() - 1;

        if (x0Roi >= sourceRef.getXSize() || y0Roi >= sourceRef.getYSize()) {
            return;
        }

        dx = x1Roi - x0Roi + 1;
        dy = y1Roi - y0Roi + 1;

        let target: RGBPixel;
        let x: number, y: number;

        roiRef.init(dx, dy);
        for (x = 0; x < dx; x++) {
            for (y = 0; y < dy; y++) {
                target = sourceRef.getPixelRgb(x0Roi + x, y0Roi + y);
                roiRef.putPixelRgb(x, y, target);
            }
        }
    }

    /**
    A distance field is a scalar map where each pixel value correspond to the
    nearest distance to an "inside" pixel. Every pixel in the input image with
    a value greater or equal to `threshold` will be noted as "inside",
    otherwise will be "outside".

    This implements the naive, real, full, simple (direct) and non-optimized
    version of the algorithm (time O(N^4), space O(2*N^2)). It is provided
    for reference; use processDistanceFieldWithArray instead.
    */
    /// BORROW: `inInputRef`, `outOutputRef`: valid during the call
    public static processDistanceField(
        inInputRef: Image | null,
        outOutputRef: IndexedColorImageUncompressed | null,
        threshold: number,
    ): boolean {
        if (inInputRef === null || outOutputRef === null) {
            return false;
        }

        const dx: number = inInputRef.getXSize();
        const dy: number = inInputRef.getYSize();

        if (dx !== outOutputRef.getXSize() || dy !== outOutputRef.getYSize()) {
            return false;
        }

        let x: number, y: number, xx: number, yy: number;
        let p: RGBPixel;
        let dist2: number;
        const maxdist2: number = dx * dx + dy * dy;
        let mindist2: number;
        const maxdist: number = Math.sqrt(maxdist2);
        let val: number;

        for (x = 0; x < dx; x++) {
            for (y = 0; y < dy; y++) {
                mindist2 = maxdist2;
                for (xx = 0; xx < dx; xx++) {
                    for (yy = 0; yy < dy; yy++) {
                        p = inInputRef.getPixelRgb(xx, yy);
                        val = Math.trunc(
                            (VSDK.signedByte2unsignedInteger(p.getR()) +
                                VSDK.signedByte2unsignedInteger(p.getG()) +
                                VSDK.signedByte2unsignedInteger(p.getB())) /
                                3,
                        );
                        if (val >= threshold) {
                            dist2 = (xx - x) * (xx - x) + (yy - y) * (yy - y);
                            if (dist2 < mindist2) {
                                mindist2 = dist2;
                            }
                        }
                    }
                }
                val = javaIntCast((Math.sqrt(mindist2) / maxdist) * 255.0);
                outOutputRef.putPixelByte(x, y, VSDK.unsigned8BitInteger2signedByte(val));
            }
        }
        return true;
    }

    /**
    A distance field is a scalar map where each pixel value correspond to the
    nearest distance to an "inside" pixel. Every pixel in the input image with
    a value greater or equal to `threshold` will be noted as "inside",
    otherwise will be "outside".

    This implements an optimized version of the algorithm in method
    `processDistanceField`, using a dynamic programming technique which
    requires an extra preprocessing step and an array of the inside pixels.
    */
    /// BORROW: `inInputRef`, `outOutputRef`: valid during the call
    public static processDistanceFieldWithArray(
        inInputRef: Image | null,
        outOutputRef: IndexedColorImageUncompressed | null,
        threshold: number,
    ): boolean {
        if (inInputRef === null || outOutputRef === null) {
            return false;
        }

        const dx: number = inInputRef.getXSize();
        const dy: number = inInputRef.getYSize();

        if (dx !== outOutputRef.getXSize() || dy !== outOutputRef.getYSize()) {
            return false;
        }

        let x: number, y: number;
        let arrSize = 0;
        let p: RGBPixel;
        let val: number;

        for (x = 0; x < dx; x++) {
            for (y = 0; y < dy; y++) {
                p = inInputRef.getPixelRgb(x, y);
                val = Math.trunc(
                    (VSDK.signedByte2unsignedInteger(p.getR()) +
                        VSDK.signedByte2unsignedInteger(p.getG()) +
                        VSDK.signedByte2unsignedInteger(p.getB())) /
                        3,
                );
                if (val >= threshold) {
                    arrSize++;
                }
            }
        }

        let i = 0;
        const xcoords: Int32Array = new Int32Array(arrSize);
        const ycoords: Int32Array = new Int32Array(arrSize);

        for (x = 0; x < dx; x++) {
            for (y = 0; y < dy; y++) {
                p = inInputRef.getPixelRgb(x, y);
                val = Math.trunc(
                    (VSDK.signedByte2unsignedInteger(p.getR()) +
                        VSDK.signedByte2unsignedInteger(p.getG()) +
                        VSDK.signedByte2unsignedInteger(p.getB())) /
                        3,
                );
                if (val >= threshold) {
                    xcoords[i] = x;
                    ycoords[i] = y;
                    i++;
                }
            }
        }

        let xx: number, yy: number;
        let dist2: number;
        const maxdist2: number = dx * dx + dy * dy;
        let mindist2: number;
        const maxdist: number = Math.sqrt(maxdist2);

        for (x = 0; x < dx; x++) {
            for (y = 0; y < dy; y++) {
                mindist2 = maxdist2;
                for (i = 0; i < arrSize; i++) {
                    xx = xcoords[i]!;
                    yy = ycoords[i]!;
                    dist2 = (xx - x) * (xx - x) + (yy - y) * (yy - y);
                    if (dist2 < mindist2) {
                        mindist2 = dist2;
                    }
                }
                val = javaIntCast((Math.sqrt(mindist2) / maxdist) * 255.0);
                outOutputRef.putPixelByte(x, y, VSDK.unsigned8BitInteger2signedByte(val));
            }
        }
        return true;
    }
}
