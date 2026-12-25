import { afterEach, describe, expect, it } from "vitest";
import { IOException } from "java/io/IOException.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { HudIcon } from "vsdk/toolkit/gui/HudIcon.js";
import { KeyEvent } from "vsdk/toolkit/gui/KeyEvent.js";
import { RGBAImageUncompressed } from "vsdk/toolkit/media/image/RGBAImageUncompressed.js";
import { RGBImageUncompressed } from "vsdk/toolkit/media/image/RGBImageUncompressed.js";

/**
Translation of `java/base/src/test/vsdk/toolkit/gui/HudIconTest.java`.
A head-up display icon: its interaction area, in a viewport of 640x480
pixels, its HTML map tag and the drawing of its image over another one.

TypeScript port note: the base library has no file system, and the icons
read their images with the importer given to `HudIcon.setImageImporter`
(the fs library registers one). Instead of writing a Targa file of 2x1
pixels, the loaded image test registers an importer that gives that image
for "hudIcon.tga" and fails for any other name.
*/

function cameraWithViewport(): Camera {
    const camera = new Camera();
    camera.updateViewportResize(640, 480);
    return camera;
}

/**
@return an image of 2x1 pixels, opaque red and opaque blue, or with a
transparent second pixel
*/
function redAndBlue(transparentBlue: boolean): RGBAImageUncompressed {
    const image = new RGBAImageUncompressed();
    image.init(2, 1);
    image.putPixel(0, 0, 255, 0, 0, 255);
    image.putPixel(1, 0, 0, 0, 255, transparentBlue ? 0 : 255);
    return image;
}

/**
@return the color of a pixel as "r,g,b" with values from 0 to 255
*/
function color(image: RGBImageUncompressed, x: number, y: number): string {
    const p = image.getPixel(x, y);
    return (p.getR() & 0xff) + "," + (p.getG() & 0xff) + "," + (p.getB() & 0xff);
}

/** @return an image of 4x4 black pixels */
function blackImage(): RGBImageUncompressed {
    const image = new RGBImageUncompressed();
    image.init(4, 4);
    return image;
}

describe("HudIconTest", () => {
    afterEach(() => {
        HudIcon.setImageImporter(null);
    });

    it("given_iconWithoutImage_when_created_then_keepsItsGeometryAndKey", () => {
        // Action
        const icon = new HudIcon(10, 20, 30, 40, null, KeyEvent.KEY_A);

        // Assert
        expect(icon.getX()).toBe(10);
        expect(icon.getY()).toBe(20);
        expect(icon.getKeyEvent()).toBe(KeyEvent.KEY_A);
        expect(icon.getImage()).toBeNull();
        expect(icon.toString()).toBe("ICON -> x:10 y: 20 xSize: 30 ySize: 40 img: null keyEvent: KEY_A\n");
    });

    it("given_missingImageFile_when_creatingTheIcon_then_hasNoImage", () => {
        // Action
        const icon = new HudIcon(0, 0, 0, 0, "missingHudIconImage.png", KeyEvent.KEY_A);

        // Assert
        expect(icon.getImage()).toBeNull();
        expect(icon.doIntersection(0, 0, cameraWithViewport())).toBe(true);
        expect(icon.doIntersection(1, 0, cameraWithViewport())).toBe(false);
    });

    it("given_imageFile_when_creatingTheIcon_then_missingSizesAreTakenFromTheImage", () => {
        // 1. Arrange
        const filename = "hudIcon.tga";
        HudIcon.setImageImporter((imageFilename: string): RGBAImageUncompressed => {
            if (imageFilename !== filename) {
                throw new IOException("Cannot read " + imageFilename);
            }
            return redAndBlue(false);
        });

        // Action
        const fromImage = new HudIcon(10, 20, 0, 0, filename, KeyEvent.KEY_A);
        const wide = new HudIcon(10, 20, 30, 0, filename, KeyEvent.KEY_A);

        // Assert
        expect(fromImage.getImage()).not.toBeNull();
        expect(fromImage.getImage()!.getXSize()).toBe(2);
        expect(fromImage.getImage()!.getYSize()).toBe(1);
        expect(fromImage.toString()).toBe("ICON -> x:10 y: 20 xSize: 2 ySize: 1 img: LOADED keyEvent: KEY_A\n");
        expect(wide.toString()).toBe("ICON -> x:10 y: 20 xSize: 30 ySize: 1 img: LOADED keyEvent: KEY_A\n");
    });

    it("given_icon_when_testingPoints_then_itsBordersAreInside", () => {
        // 1. Arrange
        const icon = new HudIcon(10, 20, 30, 40, null, KeyEvent.KEY_A);
        const camera = cameraWithViewport();

        // Action
        const corner = icon.doIntersection(10, 20, camera);
        const oppositeCorner = icon.doIntersection(40, 60, camera);
        const right = icon.doIntersection(41, 60, camera);
        const above = icon.doIntersection(25, 19, camera);

        // Assert
        expect(corner).toBe(true);
        expect(oppositeCorner).toBe(true);
        expect(right).toBe(false);
        expect(above).toBe(false);
    });

    it("given_negativePosition_when_testingPoints_then_isMeasuredFromTheRightAndBottomBorders", () => {
        // 1. Arrange
        const icon = new HudIcon(-10, -20, 30, 40, null, KeyEvent.KEY_A);
        const camera = cameraWithViewport();

        // Action
        const corner = icon.doIntersection(600, 420, camera);
        const oppositeCorner = icon.doIntersection(630, 460, camera);
        const left = icon.doIntersection(599, 420, camera);

        // Assert
        expect(corner).toBe(true);
        expect(oppositeCorner).toBe(true);
        expect(left).toBe(false);
    });

    it("given_gravity_when_testingPointsNearTheIcon_then_theyAreInside", () => {
        // 1. Arrange
        const icon = new HudIcon(10, 20, 30, 40, null, KeyEvent.KEY_A);
        const camera = cameraWithViewport();

        // Action
        const nearby = icon.doIntersection(5, 20, camera);
        const nearWithGravity = icon.doIntersectionWithGravity(5, 20, 5, camera);
        const farWithGravity = icon.doIntersectionWithGravity(4, 20, 5, camera);
        const insideWithNegativeGravity = icon.doIntersectionWithGravity(10, 20, -5, camera);

        // Assert
        expect(nearby).toBe(false);
        expect(nearWithGravity).toBe(true);
        expect(farWithGravity).toBe(false);
        expect(insideWithNegativeGravity).toBe(true);
    });

    it("given_iconWithoutSize_when_testingPoints_then_usesTheSizeOfItsImage", () => {
        // 1. Arrange
        const icon = new HudIcon(10, 20, 0, 0, null, KeyEvent.KEY_A);
        const fromRight = new HudIcon(-1, 0, 0, 0, null, KeyEvent.KEY_A);
        const camera = cameraWithViewport();
        icon.setImage(redAndBlue(false));
        fromRight.setImage(redAndBlue(false));

        // Action
        const oppositeCorner = icon.doIntersection(12, 21, camera);
        const right = icon.doIntersection(13, 21, camera);
        const fromRightCorner = fromRight.doIntersection(637, 0, camera);
        const fromRightLeft = fromRight.doIntersection(636, 0, camera);

        // Assert
        expect(oppositeCorner).toBe(true);
        expect(right).toBe(false);
        expect(fromRightCorner).toBe(true);
        expect(fromRightLeft).toBe(false);
        expect(icon.toString()).toContain("img: LOADED");
    });

    it("given_icon_when_writingItsMapTag_then_linksTheNameOfItsKey", () => {
        // 1. Arrange
        const icon = new HudIcon(10, 20, 30, 40, null, KeyEvent.KEY_A);

        // Action
        const tag = icon.getMapTag("http://host/key?");

        // Assert
        expect(tag).toBe(
            '    <AREA SHAPE="rect" COORDS="10, 20, 40, 60" ' +
                'HREF="http://host/key?KEY_A" style="cursor: default;"/>',
        );
    });

    it("given_icon_when_drawingOverAnImage_then_writesOnlyItsOpaquePixels", () => {
        // 1. Arrange
        const icon = new HudIcon(1, 2, 0, 0, null, KeyEvent.KEY_A);
        const output = blackImage();
        icon.setImage(redAndBlue(true));

        // Action
        icon.overWritePixels(output);

        // Assert
        expect(color(output, 1, 2)).toBe("255,0,0");
        expect(color(output, 2, 2)).toBe("0,0,0");
    });

    it("given_iconOverTheBorder_when_drawingOverAnImage_then_skipsThePixelsOutsideIt", () => {
        // 1. Arrange
        const border = new HudIcon(3, 3, 0, 0, null, KeyEvent.KEY_A);
        const fromCorner = new HudIcon(-1, -1, 0, 0, null, KeyEvent.KEY_A);
        const withoutImage = new HudIcon(0, 0, 0, 0, null, KeyEvent.KEY_A);
        const output = blackImage();
        border.setImage(redAndBlue(false));
        fromCorner.setImage(redAndBlue(false));

        // Action
        border.overWritePixels(output);
        fromCorner.overWritePixels(output);
        withoutImage.overWritePixels(output);

        // Assert
        expect(color(output, 3, 3)).toBe("255,0,0");
        expect(color(output, 1, 2)).toBe("255,0,0");
        expect(color(output, 2, 2)).toBe("0,0,255");
        expect(color(output, 0, 0)).toBe("0,0,0");
    });
});
