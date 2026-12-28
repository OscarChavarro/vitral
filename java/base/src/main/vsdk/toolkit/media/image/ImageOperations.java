package vsdk.toolkit.media.image;

import java.nio.ByteBuffer;

import vsdk.toolkit.media.palette.GrayScalePalette;

/**
Reorderings and reductions of images that become textures. The given image
is never changed, except by `reverseRows`.

The operations over any `Image` work on its buffer of bytes
(`Image.getRawImageDirectBuffer`), so they are for the images that have one:
`IndexedColorImageUncompressed` (whose indices are taken as gray levels),
`GrayAlphaImageUncompressed`, `RGBImageUncompressed` and
`RGBAImageUncompressed`.
*/
public final class ImageOperations
{
    /// What is done with the fraction of a mean
    public enum Rounding {
        DOWN,
        NEAREST
    }

    private static final int CHANNEL_COUNT = 4;

    private ImageOperations()
    {
    }

    /**
    @param bytesPerPixel 1 for gray levels (with a `GrayScalePalette`), 2 for
    gray and alpha, 3 for red, green and blue, 4 with alpha too
    @return an image of that kind, whose pixels are zero
    */
    /// OWN (return): new object, or null for other numbers of bytes; the caller holds it.
    public static Image createImage(int bytesPerPixel, int width, int height)
    {
        /// OWN: returned to the caller.
        Image image;
        switch ( bytesPerPixel ) {
          case 1:
            image = new IndexedColorImageUncompressed(new GrayScalePalette());
            break;
          case 2:
            image = new GrayAlphaImageUncompressed();
            break;
          case 3:
            image = new RGBImageUncompressed();
            break;
          case 4:
            image = new RGBAImageUncompressed();
            break;
          default:
            return null;
        }
        image.init(width, height);
        return image;
    }

    /// The top row of the image becomes the bottom one
    /// BORROW: `imageRef`: valid during the call.
    public static void reverseRows(Image imageRef)
    {
        /// BORROW: buffer of the image; valid in this method.
        final ByteBuffer pixelsRef = imageRef.getRawImageDirectBuffer();
        final int height = imageRef.getYSize();
        final int rowSize = imageRef.getXSize() * imageRef.getBytesPerPixel();
        if ( pixelsRef == null || rowSize == 0 ) {
            return;
        }
        final byte[] lower = new byte[rowSize];
        final byte[] upper = new byte[rowSize];
        for ( int y = 0; y < height / 2; y++ ) {
            pixelsRef.get(rowSize * y, lower);
            pixelsRef.get(rowSize * (height - 1 - y), upper);
            pixelsRef.put(rowSize * y, upper);
            pixelsRef.put(rowSize * (height - 1 - y), lower);
        }
    }

    /// A copy of the image whose top row is the bottom one of the given one
    /// BORROW: `imageRef`: valid during the call.
    /// OWN (return): new object, or null if the image has no array of bytes; the caller holds it.
    public static Image createReversed(Image imageRef)
    {
        final int width = imageRef.getXSize();
        final int height = imageRef.getYSize();
        /// BORROW: buffer of the image; valid in this method.
        final ByteBuffer sourceRef = imageRef.getRawImageDirectBuffer();
        /// OWN: returned to the caller.
        Image result = sourceRef == null ? null : createImage(imageRef.getBytesPerPixel(), width, height);
        if ( result == null ) {
            return null;
        }
        final int rowSize = width * imageRef.getBytesPerPixel();
        /// BORROW: buffer of the new image; valid in this method.
        final ByteBuffer targetRef = result.getRawImageDirectBuffer();
        for ( int y = 0; y < height; y++ ) {
            targetRef.put(rowSize * (height - 1 - y), sourceRef, rowSize * y, rowSize);
        }
        return result;
    }

    /// The top row becomes the bottom one
    /// BORROW: `imageRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static RGBAImageUncompressed flipVertically(RGBAImageUncompressed imageRef)
    {
        return (RGBAImageUncompressed)createReversed(imageRef);
    }

    /// The first column becomes the last one
    /// BORROW: `imageRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static RGBAImageUncompressed flipHorizontally(RGBAImageUncompressed imageRef)
    {
        final int width = imageRef.getXSize();
        final int height = imageRef.getYSize();
        final int rowSize = width * CHANNEL_COUNT;
        /// OWN: returned to the caller.
        RGBAImageUncompressed result = new RGBAImageUncompressed();
        result.init(width, height);
        final ByteBuffer sourceRef = imageRef.getRawImageDirectBuffer();
        final ByteBuffer targetRef = result.getRawImageDirectBuffer();
        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                targetRef.put(rowSize * y + (width - 1 - x) * CHANNEL_COUNT,
                    sourceRef, rowSize * y + x * CHANNEL_COUNT, CHANNEL_COUNT);
            }
        }
        return result;
    }

    /// BORROW: `sourceRef`, `targetRef`: valid during the call.
    private static void halvePixels(ByteBuffer sourceRef, int width, int height, int bytesPerPixel,
        Rounding rounding, ByteBuffer targetRef)
    {
        final int rowSize = width * bytesPerPixel;
        final int nextWidth = width > 1 ? width / 2 : 1;
        final int nextHeight = height > 1 ? height / 2 : 1;
        final int sideStep = width > 1 ? bytesPerPixel : 0;
        final int rowStep = height > 1 ? rowSize : 0;
        final int extra = rounding == Rounding.NEAREST ? 2 : 0;
        int target = 0;
        for ( int y = 0; y < nextHeight; y++ ) {
            int pixel = 2 * y * rowSize;
            for ( int x = 0; x < nextWidth; x++ ) {
                for ( int i = 0; i < bytesPerPixel; i++ ) {
                    final int sum = (sourceRef.get(pixel) & 0xFF) + (sourceRef.get(pixel + sideStep) & 0xFF) +
                        (sourceRef.get(pixel + rowStep) & 0xFF) + (sourceRef.get(pixel + rowStep + sideStep) & 0xFF);
                    targetRef.put(target++, (byte)((sum + extra) / 4));
                    pixel++;
                }
                pixel += sideStep;
            }
        }
    }

    /**
    The next level of a mipmap: each pixel is the mean, rounded down, of the
    four it covers (of two, when a side of the image is already 1).
    */
    /// BORROW: `imageRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static RGBAImageUncompressed halve(RGBAImageUncompressed imageRef)
    {
        return (RGBAImageUncompressed)halve(imageRef, Rounding.DOWN);
    }

    /**
    The same, for any image with an array of bytes. When a side is odd, its
    last row in memory, or its last column, is not used.
    @return an image of the same kind
    */
    /// BORROW: `imageRef`: valid during the call.
    /// OWN (return): new object, or null if the image has no array of bytes; the caller holds it.
    public static Image halve(Image imageRef, Rounding rounding)
    {
        final int width = imageRef.getXSize();
        final int height = imageRef.getYSize();
        /// BORROW: buffer of the image; valid in this method.
        final ByteBuffer sourceRef = imageRef.getRawImageDirectBuffer();
        /// OWN: returned to the caller.
        Image result = sourceRef == null ? null :
            createImage(imageRef.getBytesPerPixel(), width > 1 ? width / 2 : 1, height > 1 ? height / 2 : 1);
        if ( result != null ) {
            halvePixels(sourceRef, width, height, imageRef.getBytesPerPixel(), rounding,
                result.getRawImageDirectBuffer());
        }
        return result;
    }

    /**
    The pixels of a compressed image, with its first row at the start of the
    memory: textures made of both have the same coordinates.
    */
    /// BORROW: `imageRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static RGBAImageUncompressed decompress(RGBAImageCompressed imageRef)
    {
        final byte[] pixels = imageRef.decompressToRgba();
        /// OWN: returned to the caller.
        RGBAImageUncompressed result = new RGBAImageUncompressed();
        if ( pixels != null && pixels.length > 0 ) {
            result.init(imageRef.getXSize(), imageRef.getYSize());
            result.getRawImageDirectBuffer().put(0, pixels);
        }
        return result;
    }
}
