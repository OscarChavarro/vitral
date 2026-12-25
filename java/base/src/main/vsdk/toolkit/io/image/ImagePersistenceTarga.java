package vsdk.toolkit.io.image;

// Java basic classes
import java.io.BufferedInputStream;
import java.io.DataInputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;

// VSDK classes
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.RGBAImageUncompressed;

/**
The ImagePersistenceTarga class reads targa images (the image files with .tga
extension) of true color, with 24 or 32 bits by pixel, uncompressed or run
length encoded. Their rows are stored from the bottom of the image, unless
the image descriptor tells that they start at its top. The images with color
maps (in their true color images, the map is skipped) and the gray scale
ones are not supported.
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
    /// The pixels as red, green, blue (and alpha) bytes, in the order of the file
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

    private void open(File srcFile) throws ImageNotRecognizedException, IOException
    {
        try ( DataInputStream dis = new DataInputStream(
                  new BufferedInputStream(new FileInputStream(srcFile), 8192)) ) {
            idLength = (short)dis.readUnsignedByte();
            colorMapType = (short)dis.readUnsignedByte();
            imageType = (short)dis.readUnsignedByte();
            cMapStart = readShortLE(dis);
            cMapLength = readShortLE(dis);
            cMapDepth = (short)dis.readUnsignedByte();
            xOffset = readShortLE(dis);
            yOffset = readShortLE(dis);
            xSize = readShortLE(dis);
            ySize = readShortLE(dis);
            pixelDepth = (short)dis.readUnsignedByte();
            imageDescriptor = (short)dis.readUnsignedByte();

            switch ( imageType ) {
              case TYPE_TRUE_COLOR:
              case TYPE_RLE_TRUE_COLOR:
                break;
              case TYPE_COLOR_MAPPED:
              case TYPE_RLE_COLOR_MAPPED:
                throw new ImageNotRecognizedException(
                    "Cannot load images with color map", srcFile);
              case TYPE_GRAY_SCALE:
              case TYPE_RLE_GRAY_SCALE:
                throw new ImageNotRecognizedException(
                    "Cannot load gray scale images", srcFile);
              default:
                throw new ImageNotRecognizedException(
                    "Image type not recognized: " + imageType, srcFile);
            }
            if ( pixelDepth != 24 && pixelDepth != 32 ) {
                throw new ImageNotRecognizedException(
                    "Cannot load images of " + pixelDepth + " bits by pixel",
                    srcFile);
            }

            // The identification text and the color map are skipped
            int colorMapBytes = colorMapType == 0 ? 0 :
                cMapLength * ((cMapDepth + 7) / 8);
            dis.readFully(new byte[idLength + colorMapBytes]);

            pixels = new byte[xSize * ySize * bytesPerPixel()];
            if ( imageType == TYPE_TRUE_COLOR ) {
                readUncompressed(dis);
            }
            else {
                readRunLength(dis);
            }
        }
    }

    private static int readShortLE(DataInputStream dis) throws IOException
    {
        int low = dis.readUnsignedByte();
        return low | (dis.readUnsignedByte() << 8);
    }

    private int bytesPerPixel()
    {
        return pixelDepth / 8;
    }

    /**
    Reads a pixel, stored as blue, green, red (and alpha) bytes, as red,
    green, blue (and alpha).
    */
    /// BORROW: `pixelRef`: valid during the call.
    private static void readPixel(DataInputStream dis, byte[] pixelRef)
        throws IOException
    {
        dis.readFully(pixelRef);
        byte blue = pixelRef[0];
        pixelRef[0] = pixelRef[2];
        pixelRef[2] = blue;
    }

    private void readUncompressed(DataInputStream dis) throws IOException
    {
        byte[] pixel = new byte[bytesPerPixel()];
        for ( int p = 0; p < xSize * ySize; p++ ) {
            readPixel(dis, pixel);
            System.arraycopy(pixel, 0, pixels, p * pixel.length, pixel.length);
        }
    }

    /**
    Reads packets of up to 128 pixels, given by a header byte with the count
    minus one, followed by a pixel that is repeated or by its pixels.
    */
    private void readRunLength(DataInputStream dis) throws IOException
    {
        byte[] pixel = new byte[bytesPerPixel()];
        int count = xSize * ySize;
        int p = 0;
        while ( p < count ) {
            int header = dis.readUnsignedByte();
            int length = (header & ~REPEATED_PACKET) + 1;
            boolean repeated = (header & REPEATED_PACKET) != 0;
            if ( repeated ) {
                readPixel(dis, pixel);
            }
            for ( int i = 0; i < length && p < count; i++, p++ ) {
                if ( !repeated ) {
                    readPixel(dis, pixel);
                }
                System.arraycopy(pixel, 0, pixels, p * pixel.length, pixel.length);
            }
        }
    }

    /**
    @return the row of the image with the row of the file
    */
    private int imageRow(int fileRow)
    {
        if ( (imageDescriptor & TOP_ORIGIN) != 0 ) {
            return fileRow;
        }
        return ySize - 1 - fileRow;
    }

    /**
    This method returns the pixel depth, which can be 24 (a red green and blue
    component per pixel each consisting of 8 bits) or 32 (a red green, blue
    and alpha component per pixel each consisting of 8 bits).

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

    private void openOrReport(File inFileFd) throws ImageNotRecognizedException
    {
        try {
            open(inFileFd);
        }
        catch ( IOException ioe ) {
            throw new ImageNotRecognizedException("I/O Error while reading the image", inFileFd);
        }
    }

    /// OWN (return): new object; the caller holds it.
    @Override
    public RGBImageUncompressed importRGB(File inFileFd) throws ImageNotRecognizedException, Exception
    {
        openOrReport(inFileFd);

        /// OWN: returned to the caller.
        RGBImageUncompressed img = new RGBImageUncompressed();
        img.init(xSize, ySize);
        int i = 0;
        for ( int row = 0; row < ySize; row++ ) {
            for ( int x = 0; x < xSize; x++ ) {
                img.putPixel(x, imageRow(row), pixels[i], pixels[i + 1], pixels[i + 2]);
                i += bytesPerPixel();
            }
        }
        return img;
    }

    /**
    The images of 24 bits by pixel are opaque.
    */
    /// OWN (return): new object; the caller holds it.
    @Override
    public RGBAImageUncompressed importRGBA(File inFileFd) throws ImageNotRecognizedException, Exception
    {
        openOrReport(inFileFd);

        /// OWN: returned to the caller.
        RGBAImageUncompressed img = new RGBAImageUncompressed();
        img.init(xSize, ySize);
        int i = 0;
        for ( int row = 0; row < ySize; row++ ) {
            for ( int x = 0; x < xSize; x++ ) {
                byte alpha = pixelDepth == 32 ? pixels[i + 3] : (byte)255;
                img.putPixel(x, imageRow(row), pixels[i], pixels[i + 1], pixels[i + 2], alpha);
                i += bytesPerPixel();
            }
        }
        return img;
    }
}
