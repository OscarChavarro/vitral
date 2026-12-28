package vsdk.toolkit.io.image;

// Java basic classes
import java.io.BufferedInputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.nio.ByteBuffer;

// VSDK classes
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.media.image.ImageOperations;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.RGBAImageUncompressed;

/**
The ImagePersistenceTarga class reads targa images (the image files with .tga
extension) of true color, with 24 or 32 bits by pixel, and of gray scale, with
8 bits by pixel or 16 (gray and alpha), uncompressed or run length encoded.
Their rows are stored from the bottom of the image, unless the image
descriptor tells that they start at its top. The images with color maps are
not supported (in the true color images, the map is skipped).

They are read from a file or from any `PersistenceElement`, such as a file
inside a package.
*/
public class ImagePersistenceTarga extends ImagePersistenceHelper
{
    private static final int TYPE_COLOR_MAPPED = 1;
    private static final int TYPE_TRUE_COLOR = 2;
    private static final int TYPE_GRAY_SCALE = 3;
    private static final int TYPE_RLE_COLOR_MAPPED = 9;
    private static final int TYPE_RLE_TRUE_COLOR = 10;
    private static final int TYPE_RLE_GRAY_SCALE = 11;
    /// Bit of the image descriptor set when the first row is the top one
    private static final int TOP_ORIGIN = 0x20;
    /// Bit of a run length packet header set when its pixel is repeated
    private static final int REPEATED_PACKET = 0x80;

    private static final int HEADER_SIZE = 18;
    private static final String IO_ERROR = "I/O Error while reading the image";

    private short idLength;
    private short colorMapType;
    private short imageType;
    private int cMapStart;
    private int cMapLength;
    private short cMapDepth;
    private int xOffset;
    private int yOffset;
    private int xSize;
    private int ySize;
    private short pixelDepth;
    private short imageDescriptor;
    /// The pixels as red, green, blue (and alpha) bytes, or gray (and alpha), in the order of the file
    private byte[] pixels;

    public ImagePersistenceTarga()
    {
    }

    @Override
    public boolean rgbFormatSupported(String fileExtension)
    {
        return fileExtension.equals("tga");
    }

    @Override
    public boolean rgbaFormatSupported(String fileExtension)
    {
        return fileExtension.equals("tga");
    }

    /**
    Reads the whole image from the element.
    @param elementRef at the start of the image
    @param file for the exceptions; null if it does not come from one
    */
    /// BORROW: `elementRef`: valid during the call.
    private void read(PersistenceElement elementRef, File file) throws ImageNotRecognizedException, IOException
    {
        final byte[] header = new byte[HEADER_SIZE];
        elementRef.readBytes(header, 0, HEADER_SIZE);
        idLength = (short)(header[0] & 0xFF);
        colorMapType = (short)(header[1] & 0xFF);
        imageType = (short)(header[2] & 0xFF);
        cMapStart = shortLE(header, 3);
        cMapLength = shortLE(header, 5);
        cMapDepth = (short)(header[7] & 0xFF);
        xOffset = shortLE(header, 8);
        yOffset = shortLE(header, 10);
        xSize = shortLE(header, 12);
        ySize = shortLE(header, 14);
        pixelDepth = (short)(header[16] & 0xFF);
        imageDescriptor = (short)(header[17] & 0xFF);

        final boolean gray = imageType == TYPE_GRAY_SCALE || imageType == TYPE_RLE_GRAY_SCALE;
        switch ( imageType ) {
          case TYPE_TRUE_COLOR:
          case TYPE_RLE_TRUE_COLOR:
          case TYPE_GRAY_SCALE:
          case TYPE_RLE_GRAY_SCALE:
            break;
          case TYPE_COLOR_MAPPED:
          case TYPE_RLE_COLOR_MAPPED:
            throw new ImageNotRecognizedException(
                "Cannot load images with color map", file);
          default:
            throw new ImageNotRecognizedException(
                "Image type not recognized: " + imageType, file);
        }
        if ( gray ? pixelDepth != 8 && pixelDepth != 16 : pixelDepth != 24 && pixelDepth != 32 ) {
            throw new ImageNotRecognizedException(
                "Cannot load images of " + pixelDepth + " bits by pixel", file);
        }
        final int largestSize = 0x7fffffff;
        if ( (double)xSize * ySize * bytesPerPixel() > (double)largestSize ) {
            throw new ImageNotRecognizedException("The image is too large", file);
        }

        // The identification text and the color map are skipped, reading them: to
        // jump beyond the end of a file is not an error
        final int colorMapBytes = colorMapType == 0 ? 0 :
            cMapLength * ((cMapDepth + 7) / 8);
        elementRef.readBytes(new byte[idLength + colorMapBytes], 0, idLength + colorMapBytes);

        final int size = xSize * ySize * bytesPerPixel();
        pixels = new byte[size];
        if ( size == 0 ) {
            return;
        }
        if ( imageType == TYPE_TRUE_COLOR || imageType == TYPE_GRAY_SCALE ) {
            elementRef.readBytes(pixels, 0, size);
        }
        else {
            readRunLength(elementRef);
        }
        orderComponents();
    }

    /// BORROW: `headerRef`: valid during the call.
    private static int shortLE(byte[] headerRef, int offset)
    {
        return (headerRef[offset] & 0xFF) | ((headerRef[offset + 1] & 0xFF) << 8);
    }

    private int bytesPerPixel()
    {
        return pixelDepth / 8;
    }

    /// From blue, green, red (and alpha), as the file has them, to red, green, blue (and alpha)
    private void orderComponents()
    {
        final int length = bytesPerPixel();
        if ( length < 3 ) {
            return;
        }
        for ( int p = 0; p < pixels.length; p += length ) {
            final byte blue = pixels[p];
            pixels[p] = pixels[p + 2];
            pixels[p + 2] = blue;
        }
    }

    /**
    Reads packets of up to 128 pixels, given by a header byte with the count
    minus one, followed by a pixel that is repeated or by its pixels. What the
    last packet has beyond the end of the image is not used.
    */
    /// BORROW: `elementRef`: valid during the call.
    private void readRunLength(PersistenceElement elementRef) throws IOException
    {
        final int length = bytesPerPixel();
        // The header, and the first pixel, which both kinds of packets have
        final byte[] start = new byte[1 + length];
        int target = 0;
        int left = xSize * ySize;
        while ( left > 0 ) {
            elementRef.readBytes(start, 0, 1 + length);
            final int packetLength = (start[0] & 0xFF & ~REPEATED_PACKET) + 1;
            final int count = packetLength < left ? packetLength : left;
            System.arraycopy(start, 1, pixels, target, length);
            if ( (start[0] & REPEATED_PACKET) != 0 ) {
                for ( int i = length; i < count * length; i++ ) {
                    pixels[target + i] = pixels[target + i - length];
                }
            }
            else if ( count > 1 ) {
                elementRef.readBytes(pixels, target + length, (count - 1) * length);
            }
            target += count * length;
            left -= count;
        }
    }

    /**
    This method returns the pixel depth, which can be 8 (gray), 16 (gray and
    alpha), 24 (a red green and blue component per pixel each consisting of 8
    bits) or 32 (a red green, blue and alpha component per pixel each
    consisting of 8 bits).

    @return the pixel depth of this targa image
    */
    public int getPixelDepth()
    {
        return this.pixelDepth;
    }

    public void printInfo()
    {
        System.out.println("idLength: "+idLength);
        System.out.println("colorMapType: "+colorMapType);
        System.out.println("imageType: "+imageType);
        System.out.println("cMapStart: "+cMapStart);
        System.out.println("cMapLength: "+cMapLength);
        System.out.println("cMapDepth: "+cMapDepth);
        System.out.println("xOffset: "+xOffset);
        System.out.println("yOffset: "+yOffset);
        System.out.println("xSize: "+xSize);
        System.out.println("ySize: "+ySize);
        System.out.println("pixelDepth: "+pixelDepth);
        System.out.println("imageDescriptor: "+imageDescriptor);
    }

    /**
    Returns the ySize in pixels of this targa image
    @return The ySize of this tagra image
    */
    public int getYSize()
    {
        return this.ySize;
    }

    /**
    Returns the xSize in pixels of this targa image
    @return The xSize of this tagra image
    */
    public int getXSize()
    {
        return this.xSize;
    }

    /**
    This method returns an array of bytes that represents the raw pixel data of
    this image. If the image's ySize is 32, the xSize is 64 and the depth
    value is 32, it returns an array of 32*64*4 bytes, because it has 32*64
    pixels and 32 bits (4 bytes) of data per pixel.

    @return The pixel data for this targa image
    */
    public byte[] getTexture()
    {
        return this.pixels;
    }

    /// BORROW: `elementRef`: valid during the call.
    private void readOrReport(PersistenceElement elementRef, String name) throws ImageNotRecognizedException
    {
        try {
            read(elementRef, null);
        }
        catch ( IOException ioe ) {
            throw new ImageNotRecognizedException(IO_ERROR + ": " + name, null);
        }
    }

    private void openOrReport(File inFileFd) throws ImageNotRecognizedException
    {
        try ( PersistenceElement element = new FilePersistenceElement(
                  new BufferedInputStream(new FileInputStream(inFileFd), 8192)) ) {
            read(element, inFileFd);
        }
        catch ( IOException ioe ) {
            throw new ImageNotRecognizedException(IO_ERROR, inFileFd);
        }
    }

    /// The rows of the file, in the order of the memory of the image, which has the same pixels
    /// BORROW: `imageRef`: valid during the call.
    private void copyRows(Image imageRef)
    {
        final int rowSize = xSize * bytesPerPixel();
        /// BORROW: buffer of the image; valid in this method.
        final ByteBuffer targetRef = imageRef.getRawImageDirectBuffer();
        if ( targetRef == null || rowSize == 0 ) {
            return;
        }
        final boolean fromTop = (imageDescriptor & TOP_ORIGIN) != 0;
        if ( fromTop == imageRef.isRawImageFromTop() ) {
            targetRef.put(0, pixels);
            return;
        }
        for ( int row = 0; row < ySize; row++ ) {
            targetRef.put((ySize - 1 - row) * rowSize, pixels, row * rowSize, rowSize);
        }
    }

    /// OWN (return): new object; the caller holds it.
    private Image createImage()
    {
        /// OWN: returned to the caller.
        Image img = ImageOperations.createImage(bytesPerPixel(), xSize, ySize);
        copyRows(img);
        return img;
    }

    /// OWN (return): new object; the caller holds it.
    private RGBImageUncompressed createRGB()
    {
        /// OWN: returned to the caller.
        RGBImageUncompressed img = new RGBImageUncompressed();
        img.init(xSize, ySize);
        final int length = bytesPerPixel();
        if ( length == 3 ) {
            copyRows(img);
            return img;
        }
        final int green = length < 3 ? 0 : 1;
        final int blue = length < 3 ? 0 : 2;
        final boolean fromTop = (imageDescriptor & TOP_ORIGIN) != 0;
        int i = 0;
        for ( int row = 0; row < ySize; row++ ) {
            final int y = fromTop ? row : ySize - 1 - row;
            for ( int x = 0; x < xSize; x++ ) {
                img.putPixel(x, y, pixels[i], pixels[i + green], pixels[i + blue]);
                i += length;
            }
        }
        return img;
    }

    /// OWN (return): new object; the caller holds it.
    private RGBAImageUncompressed createRGBA()
    {
        /// OWN: returned to the caller.
        RGBAImageUncompressed img = new RGBAImageUncompressed();
        img.init(xSize, ySize);
        final int length = bytesPerPixel();
        if ( length == 4 ) {
            copyRows(img);
            return img;
        }
        final int green = length < 3 ? 0 : 1;
        final int blue = length < 3 ? 0 : 2;
        final boolean fromTop = (imageDescriptor & TOP_ORIGIN) != 0;
        int i = 0;
        for ( int row = 0; row < ySize; row++ ) {
            final int y = fromTop ? row : ySize - 1 - row;
            for ( int x = 0; x < xSize; x++ ) {
                final byte alpha = length == 2 ? pixels[i + 1] : (byte)255;
                img.putPixel(x, y, pixels[i], pixels[i + green], pixels[i + blue], alpha);
                i += length;
            }
        }
        return img;
    }

    /**
    The gray level of the images of gray scale is repeated in the three
    components.
    */
    /// OWN (return): new object; the caller holds it.
    @Override
    public RGBImageUncompressed importRGB(File inFileFd) throws ImageNotRecognizedException, Exception
    {
        openOrReport(inFileFd);
        return createRGB();
    }

    /// @param name of the image, for the messages
    /// BORROW: `elementRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public RGBImageUncompressed importRGB(PersistenceElement elementRef, String name)
        throws ImageNotRecognizedException
    {
        readOrReport(elementRef, name);
        return createRGB();
    }

    /**
    The images of 8 and 24 bits by pixel are opaque.
    */
    /// OWN (return): new object; the caller holds it.
    @Override
    public RGBAImageUncompressed importRGBA(File inFileFd) throws ImageNotRecognizedException, Exception
    {
        openOrReport(inFileFd);
        return createRGBA();
    }

    /// @param name of the image, for the messages
    /// BORROW: `elementRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public RGBAImageUncompressed importRGBA(PersistenceElement elementRef, String name)
        throws ImageNotRecognizedException
    {
        readOrReport(elementRef, name);
        return createRGBA();
    }

    /**
    The image with the components that the file has, without conversions.
    @return an `IndexedColorImageUncompressed` of gray levels (8 bits), a
    `GrayAlphaImageUncompressed` (16), a `RGBImageUncompressed` (24) or a
    `RGBAImageUncompressed` (32)
    */
    /// OWN (return): new object; the caller holds it.
    public Image importImage(File inFileFd) throws ImageNotRecognizedException
    {
        openOrReport(inFileFd);
        return createImage();
    }

    /// @param name of the image, for the messages
    /// BORROW: `elementRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public Image importImage(PersistenceElement elementRef, String name) throws ImageNotRecognizedException
    {
        readOrReport(elementRef, name);
        return createImage();
    }
}
