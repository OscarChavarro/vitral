// Translation of cpp/base/src/test/vsdk/toolkit/media/doom/DoomTextureDefinitionTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectTrue } from "../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import { DoomPatchPlacement } from "vsdk/toolkit/media/doom/DoomPatchPlacement.js";
import { DoomPicture } from "vsdk/toolkit/media/doom/DoomPicture.js";
import { DoomTextureDefinition } from "vsdk/toolkit/media/doom/DoomTextureDefinition.js";

/**
The tests of DoomTextureDefinition, with their helpers.
*/
describe("DoomTextureDefinitionTest", () => {
    /**
    A picture of the size whose texels all have the index, but the transparent one at (hole, hole)
    */
    const filled = (size: number, index: number, hole: number): DoomPicture => {
        const indexes = new ArrayList<number>();
        const opaque = new ArrayList<number>();
        for (let y = 0; y < size; y++) {
            for (let x = 0; x < size; x++) {
                indexes.add(index & 0xff);
                opaque.add(x === hole && y === hole ? 0 : 1);
            }
        }
        return new DoomPicture(size, size, 0, 0, indexes, opaque);
    };

    it("ComposesItsPatchesInOrderCutToTheTexture", () => {
        // Arrange: a texture of 4 x 3 with a patch of 2 x 2 (index 1) half outside
        // on the left and one of 2 x 2 (index 2, its top left texel transparent)
        // at (1, 1), drawn after it
        const patches = new ArrayList<DoomPatchPlacement>();
        patches.add(new DoomPatchPlacement("ONE", -1, 0));
        patches.add(new DoomPatchPlacement("TWO", 0, 1));
        const definition = new DoomTextureDefinition("WALL", 4, 3, patches);
        const pictures = new ArrayList<DoomPicture>();
        pictures.add(filled(2, 1, -1));
        pictures.add(filled(2, 2, 0));

        // Action
        const texture = definition.compose(pictures);

        // Assert: the texel (0, 1) keeps the first patch under the hole of the second one
        expectEq(4, texture.getWidth());
        expectEq(3, texture.getHeight());
        expectEq(1, texture.getIndex(0, 0));
        expectEq(1, texture.getIndex(0, 1));
        expectEq(2, texture.getIndex(1, 1));
        expectEq(2, texture.getIndex(0, 2));
        expectEq(2, texture.getIndex(1, 2));
        expectFalse(texture.isOpaque(1, 0));
        expectFalse(texture.isOpaque(3, 2));
        expectTrue(texture.hasTransparency());
    });

    it("AMissingPatchLeavesItsTexelsTransparent", () => {
        // Arrange
        const patches = new ArrayList<DoomPatchPlacement>();
        patches.add(new DoomPatchPlacement("GONE", 0, 0));
        const definition = new DoomTextureDefinition("WALL", 2, 2, patches);
        const pictures = new ArrayList<DoomPicture>();
        pictures.add(new DoomPicture());

        // Action
        const texture = definition.compose(pictures);

        // Assert
        expectFalse(texture.isOpaque(0, 0));
        expectFalse(texture.isOpaque(1, 1));
    });
});
