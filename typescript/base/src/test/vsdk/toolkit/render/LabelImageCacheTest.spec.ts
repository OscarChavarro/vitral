// Port of java/base/src/test/vsdk/toolkit/render/LabelImageCacheTest.java
import { describe, expect, it } from "vitest";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { RGBAImageUncompressed } from "vsdk/toolkit/media/image/RGBAImageUncompressed.js";
import { LabelImageCache } from "vsdk/toolkit/render/LabelImageCache.js";
import type { LabelImageProvider } from "vsdk/toolkit/render/LabelImageProvider.js";

/**
Exercises the cache of the label images drawn as textures.
*/
describe("LabelImageCacheTest", () => {
    /**
    Rasterizes each character as a block of 7 x (font size) pixels, and
    keeps the texts it was asked for.
    */
    class FakeProvider implements LabelImageProvider {
        public readonly texts: string[] = [];

        public createLabelImage(text: string, _color: ColorRgb, fontSize: number): RGBAImageUncompressed {
            const image = new RGBAImageUncompressed();

            this.texts.push(text);
            image.init(7 * text.length, fontSize);
            return image;
        }
    }

    it("given_labelAskedTwice_when_got_then_isRasterizedOnce", () => {
        // 1. Arrange
        const provider = new FakeProvider();
        const cache = new LabelImageCache(provider);
        const red = new ColorRgb(1, 0, 0);

        // Action
        const first = cache.get("X", red, 14);
        const second = cache.get("X", red, 14);
        cache.releaseUnused();
        const third = cache.get("X", red, 14);

        // Assert
        expect(second).toBe(first);
        expect(third).toBe(first);
        expect(provider.texts).toEqual(["X"]);
    });

    it("given_otherColorOrSize_when_got_then_isAnotherImage", () => {
        // 1. Arrange
        const cache = new LabelImageCache(new FakeProvider());

        // Action
        const a = cache.get("X", new ColorRgb(1, 0, 0), 14);
        const b = cache.get("X", new ColorRgb(0, 1, 0), 14);
        const c = cache.get("X", new ColorRgb(1, 0, 0), 20);

        // Assert
        expect(b).not.toBe(a);
        expect(c).not.toBe(a);
        expect(c.getYSize()).toBe(20);
    });

    it("given_labelNotDrawnInAFrame_when_released_then_isReturnedOnce", () => {
        // 1. Arrange
        const cache = new LabelImageCache(new FakeProvider());
        const white = new ColorRgb(1, 1, 1);
        const kept = cache.get("kept", white, 14);
        const dropped = cache.get("dropped", white, 14);
        cache.releaseUnused();

        // Action
        cache.get("kept", white, 14);
        const unused = cache.releaseUnused();
        const unusedAgain = cache.releaseUnused();
        const all = cache.releaseAll();

        // Assert
        expect(unused).toHaveLength(1);
        expect(unused[0]).toBe(dropped);
        expect(unusedAgain).toHaveLength(1);
        expect(unusedAgain[0]).toBe(kept);
        expect(all).toHaveLength(0);
    });

    it("given_texts_when_measured_then_sizesComeFromTheirImages", () => {
        // 1. Arrange
        const provider = new FakeProvider();
        const cache = new LabelImageCache(provider);

        // Action
        const width = cache.getTextWidth("12.5", 14);
        const widthAgain = cache.getTextWidth("12.5", 14);
        const height = cache.getTextHeight(16);

        // Assert
        expect(width).toBe(28);
        expect(widthAgain).toBe(28);
        expect(height).toBe(16);
        expect(provider.texts).toEqual(["12.5", "0"]);
    });

    it("given_emptyText_when_got_then_aBlankImageIsRasterized", () => {
        // 1. Arrange
        const provider = new FakeProvider();
        const cache = new LabelImageCache(provider);

        // Action
        const image = cache.get("", new ColorRgb(1, 1, 1), 14);

        // Assert
        expect(image.getXSize()).toBe(7);
        expect(provider.texts).toEqual([" "]);
    });
});
