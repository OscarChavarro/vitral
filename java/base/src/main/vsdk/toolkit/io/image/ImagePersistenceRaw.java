package vsdk.toolkit.io.image;

import java.io.File;
import java.io.IOException;

import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.media.image.ImageOperations;

/**
Reads the images that have only the bytes of their pixels (`.raw`), without
their size: gray levels, or red, green and blue, or those three and alpha. The
first row of the file is the top one of the image (y = 0).
*/
public final class ImagePersistenceRaw
{
    private ImagePersistenceRaw()
    {
    }

    /**
    @param name of the image, for the message
    @param bytesPerPixel 1 for an `IndexedColorImageUncompressed` of gray levels, 2 for a
    `GrayAlphaImageUncompressed`, 3 for a `RGBImageUncompressed`, 4 for a
    `RGBAImageUncompressed`
    */
    /// BORROW: `elementRef`: valid during the call.
    /// OWN (return): new object, or null if the data have another size (reported to the `Logger`);
    /// the caller holds it.
    public static Image importImage(PersistenceElement elementRef, String name, int width, int height,
        int bytesPerPixel)
    {
        final int largestSize = 0x7fffffff;
        // In floating point, as the product can be too large for a whole number
        final boolean possible = width > 0 && height > 0 && bytesPerPixel >= 1 && bytesPerPixel <= 4 &&
            (double)width * height * bytesPerPixel <= (double)largestSize;
        final int expected = possible ? width * height * bytesPerPixel : -1;
        /// OWN: returned to the caller.
        Image image = null;
        try {
            if ( possible && elementRef.length() == expected ) {
                final byte[] pixels = new byte[expected];
                elementRef.readBytes(pixels, 0, expected);
                image = ImageOperations.createImage(bytesPerPixel, width, height);
                image.getRawImageDirectBuffer().put(0, pixels);
            }
        }
        catch ( IOException e ) {
            image = null;
        }
        if ( image == null ) {
            Logger.reportMessage(null, Logger.ERROR, "ImagePersistenceRaw.importImage",
                String.format("It is not an image of %d x %d pixels of %d bytes: ", width, height, bytesPerPixel) +
                    name);
            return null;
        }
        if ( !image.isRawImageFromTop() ) {
            ImageOperations.reverseRows(image);
        }
        return image;
    }

    /// OWN (return): new object, or null if the file has another size (reported to the `Logger`);
    /// the caller holds it.
    public static Image importImage(File file, int width, int height, int bytesPerPixel)
    {
        try ( PersistenceElement element = new FilePersistenceElement(file) ) {
            return importImage(element, file.getPath(), width, height, bytesPerPixel);
        }
        catch ( IOException e ) {
            Logger.reportMessage(null, Logger.ERROR, "ImagePersistenceRaw.importImage",
                "Can not open " + file.getPath());
            return null;
        }
    }
}
