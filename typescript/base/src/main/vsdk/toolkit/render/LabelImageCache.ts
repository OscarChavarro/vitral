import { ColorRgb } from "../common/color/ColorRgb.js";
import type { RGBAImageUncompressed } from "../media/image/RGBAImageUncompressed.js";
import type { InputGizmo2DPainter } from "./gizmo/InputGizmo2DPainter.js";
import type { LabelImageProvider } from "./LabelImageProvider.js";

/**
Port of `vsdk.toolkit.render.LabelImageCache`.

Keeps the label images that a renderer draws as textures, so a text is
rasterized only when it appears, and forgets the ones it stops drawing.

A renderer asks for the image of each label it draws in a frame (`get`), and
calls `releaseUnused` once the frame is drawn: the images not asked for since
the previous call are returned, for the renderer to delete their textures.
The cache also measures texts as its images draw them (it is the
`TextMeasurer` of `InputGizmo2DPainter`), so the layout of a
`Gizmo2DDrawList` matches the labels drawn over it.

Labels with an empty text are given a blank image, as an empty text can not
be rasterized.
*/
export class LabelImageCache implements InputGizmo2DPainter.TextMeasurer {
    /// Text whose image gives the height of the labels of a font size
    private static readonly HEIGHT_REFERENCE_TEXT = "0";
    private static readonly MEASURE_COLOR = new ColorRgb(1, 1, 1);

    /// BORROW: provider of the caller; must outlive this cache
    private readonly providerRef: LabelImageProvider;
    private images = new Map<string, RGBAImageUncompressed>();
    private usedImages = new Map<string, RGBAImageUncompressed>();
    private sizes = new Map<string, number[]>();
    private usedSizes = new Map<string, number[]>();

    /**
    @param providerRef rasterizer of the texts
    */
    /// BORROW: `providerRef`: kept in attribute `providerRef`
    public constructor(providerRef: LabelImageProvider) {
        this.providerRef = providerRef;
    }

    private static keyOf(text: string, color: ColorRgb, fontSize: number): string {
        return fontSize + "|" + color.r() + "," + color.g() + "," + color.b() + "|" + text;
    }

    private static visibleText(text: string): string {
        return text.length === 0 ? " " : text;
    }

    /**
    @return the image of a label, created the first time it is asked for
    */
    /// BORROW (return): image of this cache; valid until `releaseUnused` or `releaseAll` gives it away
    public get(text: string, color: ColorRgb, fontSize: number): RGBAImageUncompressed {
        const key = LabelImageCache.keyOf(text, color, fontSize);
        /// ARENA: image of `usedImages` or `images`, made here when it is missing; released with this cache
        let imageRef = this.usedImages.get(key);

        if (imageRef !== undefined) {
            return imageRef;
        }
        imageRef = this.images.get(key);
        this.images.delete(key);
        if (imageRef === undefined) {
            imageRef = this.providerRef.createLabelImage(LabelImageCache.visibleText(text), color, fontSize);
        }
        this.usedImages.set(key, imageRef);
        return imageRef;
    }

    private size(text: string, fontSize: number): number[] {
        const key = fontSize + "|" + text;
        let size = this.usedSizes.get(key);

        if (size !== undefined) {
            return size;
        }
        size = this.sizes.get(key);
        this.sizes.delete(key);
        if (size === undefined) {
            /// OWN: new image of the provider, made only to measure it; released at the end of this block
            const image = this.providerRef.createLabelImage(
                LabelImageCache.visibleText(text),
                LabelImageCache.MEASURE_COLOR,
                fontSize,
            );
            size = [image.getXSize(), image.getYSize()];
        }
        this.usedSizes.set(key, size);
        return size;
    }

    public getTextWidth(text: string, fontSize: number): number {
        return this.size(text, fontSize)[0]!;
    }

    public getTextHeight(fontSize: number): number {
        return this.size(LabelImageCache.HEIGHT_REFERENCE_TEXT, fontSize)[1]!;
    }

    /**
    Ends a frame: forgets the images (and the measures) not used since the
    previous call.
    @return the images forgotten, whose textures must be released
    */
    public releaseUnused(): RGBAImageUncompressed[] {
        const unused = [...this.images.values()];

        this.images = this.usedImages;
        this.usedImages = new Map<string, RGBAImageUncompressed>();
        this.sizes = this.usedSizes;
        this.usedSizes = new Map<string, number[]>();
        return unused;
    }

    /**
    Forgets every image.
    @return the images forgotten, whose textures must be released
    */
    public releaseAll(): RGBAImageUncompressed[] {
        const all = [...this.images.values()];

        /// BORROW: element of `usedImages.values()`; valid in this function
        for (const imageRef of this.usedImages.values()) {
            all.push(imageRef);
        }
        this.images.clear();
        this.usedImages.clear();
        this.sizes.clear();
        this.usedSizes.clear();
        return all;
    }
}
