package vsdk.toolkit.gui;

import java.io.File;
import java.nio.file.Files;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.media.image.RGBAImageUncompressed;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.RGBPixel;

import static org.assertj.core.api.Assertions.assertThat;

/**
A head-up display icon: its interaction area, in a viewport of 640x480
pixels, its HTML map tag and the drawing of its image over another one.
*/
class HudIconTest
{
    private static Camera cameraWithViewport()
    {
        Camera camera = new Camera();
        camera.updateViewportResize(640, 480);
        return camera;
    }

    /**
    @return an image of 2x1 pixels, opaque red and opaque blue, or with a
    transparent second pixel
    */
    private static RGBAImageUncompressed redAndBlue(boolean transparentBlue)
    {
        RGBAImageUncompressed image = new RGBAImageUncompressed();
        image.init(2, 1);
        image.putPixel(0, 0, (byte)255, (byte)0, (byte)0, (byte)255);
        image.putPixel(1, 0, (byte)0, (byte)0, (byte)255,
            transparentBlue ? (byte)0 : (byte)255);
        return image;
    }

    /**
    @return the color of a pixel as "r,g,b" with values from 0 to 255
    */
    private static String color(RGBImageUncompressed image, int x, int y)
    {
        RGBPixel p = image.getPixel(x, y);
        return VSDK.signedByte2unsignedInteger(p.getR()) + "," +
            VSDK.signedByte2unsignedInteger(p.getG()) + "," +
            VSDK.signedByte2unsignedInteger(p.getB());
    }

    /**
    Writes an uncompressed Targa file of 2x1 pixels with alpha.
    @return the file
    */
    private static File targaFile() throws Exception
    {
        File file = File.createTempFile("hudIcon", ".tga");
        file.deleteOnExit();
        byte[] bytes = {
            0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            2, 0, 1, 0, 32, 8,
            0, 0, (byte)255, (byte)255,
            (byte)255, 0, 0, (byte)255
        };
        Files.write(file.toPath(), bytes);
        return file;
    }

    /** @return an image of 4x4 black pixels */
    private static RGBImageUncompressed blackImage()
    {
        RGBImageUncompressed image = new RGBImageUncompressed();
        image.init(4, 4);
        return image;
    }

    @Test
    void given_iconWithoutImage_when_created_then_keepsItsGeometryAndKey()
    {
        // Action
        HudIcon icon = new HudIcon(10, 20, 30, 40, null, KeyEvent.KEY_A);

        // Assert
        assertThat(icon.getX()).isEqualTo(10);
        assertThat(icon.getY()).isEqualTo(20);
        assertThat(icon.getKeyEvent()).isEqualTo(KeyEvent.KEY_A);
        assertThat(icon.getImage()).isNull();
        assertThat(icon.toString()).isEqualTo(
            "ICON -> x:10 y: 20 xSize: 30 ySize: 40 img: null keyEvent: KEY_A\n");
    }

    @Test
    void given_missingImageFile_when_creatingTheIcon_then_hasNoImage()
    {
        // Action
        HudIcon icon = new HudIcon(0, 0, 0, 0, "missingHudIconImage.png",
            KeyEvent.KEY_A);

        // Assert
        assertThat(icon.getImage()).isNull();
        assertThat(icon.doIntersection(0, 0, cameraWithViewport())).isTrue();
        assertThat(icon.doIntersection(1, 0, cameraWithViewport())).isFalse();
    }

    @Test
    void given_imageFile_when_creatingTheIcon_then_missingSizesAreTakenFromTheImage() throws Exception
    {
        // 1. Arrange
        String filename = targaFile().getPath();

        // Action
        HudIcon fromImage = new HudIcon(10, 20, 0, 0, filename, KeyEvent.KEY_A);
        HudIcon wide = new HudIcon(10, 20, 30, 0, filename, KeyEvent.KEY_A);

        // Assert
        assertThat(fromImage.getImage()).isNotNull();
        assertThat(fromImage.getImage().getXSize()).isEqualTo(2);
        assertThat(fromImage.getImage().getYSize()).isEqualTo(1);
        assertThat(fromImage.toString()).isEqualTo(
            "ICON -> x:10 y: 20 xSize: 2 ySize: 1 img: LOADED keyEvent: KEY_A\n");
        assertThat(wide.toString()).isEqualTo(
            "ICON -> x:10 y: 20 xSize: 30 ySize: 1 img: LOADED keyEvent: KEY_A\n");
    }

    @Test
    void given_icon_when_testingPoints_then_itsBordersAreInside()
    {
        // 1. Arrange
        HudIcon icon = new HudIcon(10, 20, 30, 40, null, KeyEvent.KEY_A);
        Camera camera = cameraWithViewport();

        // Action
        boolean corner = icon.doIntersection(10, 20, camera);
        boolean oppositeCorner = icon.doIntersection(40, 60, camera);
        boolean right = icon.doIntersection(41, 60, camera);
        boolean above = icon.doIntersection(25, 19, camera);

        // Assert
        assertThat(corner).isTrue();
        assertThat(oppositeCorner).isTrue();
        assertThat(right).isFalse();
        assertThat(above).isFalse();
    }

    @Test
    void given_negativePosition_when_testingPoints_then_isMeasuredFromTheRightAndBottomBorders()
    {
        // 1. Arrange
        HudIcon icon = new HudIcon(-10, -20, 30, 40, null, KeyEvent.KEY_A);
        Camera camera = cameraWithViewport();

        // Action
        boolean corner = icon.doIntersection(600, 420, camera);
        boolean oppositeCorner = icon.doIntersection(630, 460, camera);
        boolean left = icon.doIntersection(599, 420, camera);

        // Assert
        assertThat(corner).isTrue();
        assertThat(oppositeCorner).isTrue();
        assertThat(left).isFalse();
    }

    @Test
    void given_gravity_when_testingPointsNearTheIcon_then_theyAreInside()
    {
        // 1. Arrange
        HudIcon icon = new HudIcon(10, 20, 30, 40, null, KeyEvent.KEY_A);
        Camera camera = cameraWithViewport();

        // Action
        boolean nearby = icon.doIntersection(5, 20, camera);
        boolean nearWithGravity = icon.doIntersectionWithGravity(5, 20, 5, camera);
        boolean farWithGravity = icon.doIntersectionWithGravity(4, 20, 5, camera);
        boolean insideWithNegativeGravity =
            icon.doIntersectionWithGravity(10, 20, -5, camera);

        // Assert
        assertThat(nearby).isFalse();
        assertThat(nearWithGravity).isTrue();
        assertThat(farWithGravity).isFalse();
        assertThat(insideWithNegativeGravity).isTrue();
    }

    @Test
    void given_iconWithoutSize_when_testingPoints_then_usesTheSizeOfItsImage()
    {
        // 1. Arrange
        HudIcon icon = new HudIcon(10, 20, 0, 0, null, KeyEvent.KEY_A);
        HudIcon fromRight = new HudIcon(-1, 0, 0, 0, null, KeyEvent.KEY_A);
        Camera camera = cameraWithViewport();
        icon.setImage(redAndBlue(false));
        fromRight.setImage(redAndBlue(false));

        // Action
        boolean oppositeCorner = icon.doIntersection(12, 21, camera);
        boolean right = icon.doIntersection(13, 21, camera);
        boolean fromRightCorner = fromRight.doIntersection(637, 0, camera);
        boolean fromRightLeft = fromRight.doIntersection(636, 0, camera);

        // Assert
        assertThat(oppositeCorner).isTrue();
        assertThat(right).isFalse();
        assertThat(fromRightCorner).isTrue();
        assertThat(fromRightLeft).isFalse();
        assertThat(icon.toString()).contains("img: LOADED");
    }

    @Test
    void given_icon_when_writingItsMapTag_then_linksTheNameOfItsKey()
    {
        // 1. Arrange
        HudIcon icon = new HudIcon(10, 20, 30, 40, null, KeyEvent.KEY_A);

        // Action
        String tag = icon.getMapTag("http://host/key?");

        // Assert
        assertThat(tag).isEqualTo("    <AREA SHAPE=\"rect\" COORDS=\"10, 20, 40, 60\" " +
            "HREF=\"http://host/key?KEY_A\" style=\"cursor: default;\"/>");
    }

    @Test
    void given_icon_when_drawingOverAnImage_then_writesOnlyItsOpaquePixels()
    {
        // 1. Arrange
        HudIcon icon = new HudIcon(1, 2, 0, 0, null, KeyEvent.KEY_A);
        RGBImageUncompressed output = blackImage();
        icon.setImage(redAndBlue(true));

        // Action
        icon.overWritePixels(output);

        // Assert
        assertThat(color(output, 1, 2)).isEqualTo("255,0,0");
        assertThat(color(output, 2, 2)).isEqualTo("0,0,0");
    }

    @Test
    void given_iconOverTheBorder_when_drawingOverAnImage_then_skipsThePixelsOutsideIt()
    {
        // 1. Arrange
        HudIcon border = new HudIcon(3, 3, 0, 0, null, KeyEvent.KEY_A);
        HudIcon fromCorner = new HudIcon(-1, -1, 0, 0, null, KeyEvent.KEY_A);
        HudIcon withoutImage = new HudIcon(0, 0, 0, 0, null, KeyEvent.KEY_A);
        RGBImageUncompressed output = blackImage();
        border.setImage(redAndBlue(false));
        fromCorner.setImage(redAndBlue(false));

        // Action
        border.overWritePixels(output);
        fromCorner.overWritePixels(output);
        withoutImage.overWritePixels(output);

        // Assert
        assertThat(color(output, 3, 3)).isEqualTo("255,0,0");
        assertThat(color(output, 1, 2)).isEqualTo("255,0,0");
        assertThat(color(output, 2, 2)).isEqualTo("0,0,255");
        assertThat(color(output, 0, 0)).isEqualTo("0,0,0");
    }
}
