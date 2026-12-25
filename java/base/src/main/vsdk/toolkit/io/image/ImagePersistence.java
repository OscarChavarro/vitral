package vsdk.toolkit.io.image;

// Basic JDK classes
import java.io.BufferedInputStream;
import java.io.BufferedOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.ByteBuffer;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.StringTokenizer;
import java.util.ArrayList;

// VitralSDK classes
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.RGBImageFloatUncompressed;
import vsdk.toolkit.media.image.RGBAImageCompressed;
import vsdk.toolkit.media.image.RGBAImageUncompressed;
import vsdk.toolkit.media.image.RGBPixel;
import vsdk.toolkit.media.image.IndexedColorImageUncompressed;
import vsdk.toolkit.io.FilePersistenceElement;

/**
This class is a front end front which images of various formats can be
exported and/or imported to/from files.

This class follows a Singleton design pattern.

\todo  Does this implements a "Builder" design pattern??? A Factory design
      pattern... possibly some of that combined with a Facade design
      pattern?
 */
public class ImagePersistence extends FilePersistenceElement
{
    private static boolean nativeWarningGiven = false;
    private static ArrayList<ImagePersistenceHelper> helpers = null;

    static {
        initHelpers();
    }

    private static void loadPluginHelper(String className)
    {
        ClassLoader cl = ImagePersistence.class.getClassLoader();
        try {
            Class<?> handle;
            handle = cl.loadClass(className);
            Object o = handle.getDeclaredConstructor().newInstance();
            if ( o instanceof ImagePersistenceHelper ) {
                helpers.add((ImagePersistenceHelper)o);
            }
        }
        catch ( ClassNotFoundException e ) {
            // Class is not available... (not a problem)
        }
        catch ( ReflectiveOperationException e ) {
        }
    }

    public static void initHelpers()
    {
        if ( helpers == null  ) {
            helpers = new ArrayList<ImagePersistenceHelper>();
        }

        // Call order reflects prefered order
        loadPluginHelper("vsdk.toolkit.io.image.ImagePersistenceAwt");
        loadPluginHelper("vsdk.toolkit.io.image.ImagePersistenceTarga");
        loadPluginHelper("vsdk.toolkit.io.image.ImagePersistenceJogl");
        loadPluginHelper("vsdk.toolkit.io.image.ImagePersistenceAndroid");
    }

    public static void registerHelper(ImagePersistenceHelper h)
    {
        initHelpers();
        helpers.add(h);
    }

    /// OWN (return): new object; the caller holds it.
    private static RGBAImageUncompressed importDDSRGBA(File inImageFd)
    {
        try {
            int i;
            for ( i = 0; i < helpers.size(); i++ ) {
                if ( helpers.get(i).rgbaFormatSupported("dds") ) {
                    return helpers.get(i).importRGBA(inImageFd);
                }
            }
        }
        catch ( Exception e ) {

        }
        return createNotAvailableImageRGBA();
    }

    /// OWN (return): new object; the caller holds it.
    private static RGBAImageUncompressed createNotAvailableImageRGBA()
    {
        /// OWN: returned to the caller.
        RGBAImageUncompressed data;
        data = new RGBAImageUncompressed();
        data.init(256, 256);
        data.createTestPattern();
        Logger.reportMessage(null, VSDK.WARNING,
            "ImagePersistence",
            "Helper class not available, returning test RGBA image"
        );
        return data;
    }

    /// OWN (return): new object; the caller holds it.
    private static RGBImageUncompressed createNotAvailableImageRGB()
    {
        /// OWN: returned to the caller.
        RGBImageUncompressed data;
        data = new RGBImageUncompressed();
        data.init(256, 256);
        data.createTestPattern();
        Logger.reportMessage(null, VSDK.WARNING,
            "ImagePersistence",
            "Helper class not available, returning test RGB image"
        );
        return data;
    }

    /// OWN (return): new object; the caller holds it.
    private static IndexedColorImageUncompressed createNotAvailableImageIndexedColor()
    {
        /// OWN: returned to the caller.
        IndexedColorImageUncompressed data;
        data = new IndexedColorImageUncompressed();
        data.init(256, 256);
        data.createTestPattern();
        Logger.reportMessage(null, VSDK.WARNING,
            "ImagePersistence",
            "Helper class not available, returning test IndexedColor image"
        );
        return data;
    }

    /// OWN (return): new object; the caller holds it.
    private static RGBImageUncompressed importDDSRGB(File inImageFd)
    {
        try {
            int i;
            for ( i = 0; i < helpers.size(); i++ ) {
                if ( helpers.get(i).rgbFormatSupported("dds") ) {
                    return helpers.get(i).importRGB(inImageFd);
                }
            }
        }
        catch ( Exception e ) {

        }
        return createNotAvailableImageRGB();
    }

    /// OWN (return): new object; the caller holds it.
    private static RGBAImageCompressed importDDSCompressed(File inImageFd)
        throws ImageNotRecognizedException, Exception
    {
        byte fileData[];
        fileData = Files.readAllBytes(inImageFd.toPath());

        if ( fileData.length < 128 ) {
            throw new ImageNotRecognizedException("DDS file too short", inImageFd);
        }
        if ( fileData[0] != 'D' || fileData[1] != 'D' ||
             fileData[2] != 'S' || fileData[3] != ' ' ) {
            throw new ImageNotRecognizedException("DDS signature not recognized", inImageFd);
        }

        int headerSize = readIntLE(fileData, 4);
        if ( headerSize != 124 ) {
            throw new ImageNotRecognizedException("DDS header size not recognized", inImageFd);
        }

        int height = readIntLE(fileData, 12);
        int width = readIntLE(fileData, 16);
        int pixelFormatFlags = readIntLE(fileData, 80);
        String fourCC;
        fourCC = new String(fileData, 84, 4, StandardCharsets.US_ASCII);

        if ( (pixelFormatFlags & 0x04) == 0 ) {
            throw new ImageNotRecognizedException("DDS file does not use a FourCC compressed format", inImageFd);
        }

        int compressionFormat = ddsFourCCToCompressionFormat(fourCC);
        if ( compressionFormat == RGBAImageCompressed.COMPRESSION_UNKNOWN ) {
            throw new ImageNotRecognizedException("DDS compressed format not supported: " + fourCC, inImageFd);
        }

        int dataOffset = 128;
        int dataSize = fileData.length - dataOffset;
        byte compressedData[];
        compressedData = new byte[dataSize];
        System.arraycopy(fileData, dataOffset, compressedData, 0, dataSize);

        /// OWN: used only in this method, returned to the caller.
        RGBAImageCompressed image;
        image = new RGBAImageCompressed();
        if ( !image.initCompressed(width, height, compressionFormat, compressedData) ) {
            throw new ImageNotRecognizedException("Could not initialize compressed DDS image", inImageFd);
        }
        return image;
    }

    private static int ddsFourCCToCompressionFormat(String fourCC)
    {
        if ( fourCC.equals("DXT1") ) {
            return RGBAImageCompressed.COMPRESSION_DXT1;
        }
        if ( fourCC.equals("DXT3") ) {
            return RGBAImageCompressed.COMPRESSION_DXT3;
        }
        if ( fourCC.equals("DXT5") ) {
            return RGBAImageCompressed.COMPRESSION_DXT5;
        }
        return RGBAImageCompressed.COMPRESSION_UNKNOWN;
    }

    /// BORROW: `dataRef`: valid during the call.
    private static int readIntLE(byte dataRef[], int offset)
    {
        return (dataRef[offset] & 0xFF) |
            ((dataRef[offset + 1] & 0xFF) << 8) |
            ((dataRef[offset + 2] & 0xFF) << 16) |
            ((dataRef[offset + 3] & 0xFF) << 24);
    }

    /**
    Given the filename of an input data file which contains an image, this
    method tries to recognize the file format and load the contents of it
    to the image.

    \todo  Do not assume the file format only from the filename extension,
    but trying to detect file headers.

    @param inImageFd - The file containing the image
    @return An RGBAImageUncompressed entity that contains the image loaded in memory.

    Will change:
      - Choose a better name for this method
      - Do not receive a File, but a Stream of bytes
     * @throws vsdk.toolkit.io.image.ImageNotRecognizedException
    */
    /// OWN (return): new object; the caller holds it.
    public static RGBAImageUncompressed importRGBA(File inImageFd)
        throws ImageNotRecognizedException, Exception
    {
        String type = extractExtensionFromFile(inImageFd);
        /// OWN: used only in this method, returned to the caller.
        RGBAImageUncompressed retImage;
        retImage = new RGBAImageUncompressed();

        //- Try optimized reading, if native library is available ---------
        if ( NativeImageReaderWrapper.available && type.equals("png") ) {
            _NativeImageReaderWrapperHeaderInfo header;
            header = new _NativeImageReaderWrapperHeaderInfo();
            try {
                NativeImageReaderWrapper.readPngHeader(header,
                    inImageFd.getAbsolutePath());
                retImage.initNoFill((int)header.getXSize(), (int)header.getYSize());
                NativeImageReaderWrapper.readPngDataRGBA(header, retImage.getRawImageDirectBuffer());
                return retImage;
            }
            finally {
                NativeImageReaderWrapper.releasePngHeader(header);
            }
        }

        reportMissingNativeReader(type);

        //-----------------------------------------------------------------
        int i;
        for ( i = 0; i < helpers.size(); i++ ) {
            if ( helpers.get(i).rgbaFormatSupported(type) ) {
                return helpers.get(i).importRGBA(inImageFd);
            }
        }

        //- Without the native library nor a helper: Vitral's own decoders -
        if ( type.equals("png") || type.equals("jpg") || type.equals("jpeg") ) {
            return toRGBA(decodeOwn(inImageFd, type), inImageFd);
        }

        if( type.equals("dds") ) {
            //delete retImage;
            return importDDSRGBA(inImageFd);
        }

        throw new ImageNotRecognizedException("Image not recognized", inImageFd);
    }

    /**
    Decodes a png or jpeg file with Vitral's own readers
    (`ImagePersistencePngReader` and `ImagePersistenceJpegReader`), as the
    C++ port does with its own libpng and libjpeg. A file that can not be
    read throws its IOException, and one that is not a supported image an
    ImageNotRecognizedException, as the native reader does.
    */
    private static _DecodedImage decodeOwn(File inImageFd, String type)
        throws ImageNotRecognizedException, IOException
    {
        byte[] data = Files.readAllBytes(inImageFd.toPath());
        _DecodedImage decoded = type.equals("png") ?
            ImagePersistencePngReader.decode(data) :
            ImagePersistenceJpegReader.decode(data);
        if ( decoded == null ) {
            throw new ImageNotRecognizedException("Image not recognized", inImageFd);
        }
        return decoded;
    }

    /// OWN (return): new object; the caller holds it.
    private static RGBImageUncompressed toRGB(_DecodedImage decoded, File inImageFd)
        throws ImageNotRecognizedException
    {
        /// OWN: returned to the caller.
        RGBImageUncompressed image = new RGBImageUncompressed();
        if ( !image.initNoFill(decoded.getWidth(), decoded.getHeight()) ) {
            throw new ImageNotRecognizedException("Not enough memory for the image", inImageFd);
        }
        // png_set_strip_alpha: the color of the samples, without compositing
        byte[] pixels = decoded.getPixels();
        int channels = decoded.getChannels();
        int position = 0;
        for ( int y = 0; y < decoded.getHeight(); y++ ) {
            for ( int x = 0; x < decoded.getWidth(); x++ ) {
                image.putPixel(x, y, pixels[position], pixels[position + 1], pixels[position + 2]);
                position += channels;
            }
        }
        return image;
    }

    /// OWN (return): new object; the caller holds it.
    private static RGBAImageUncompressed toRGBA(_DecodedImage decoded, File inImageFd)
        throws ImageNotRecognizedException
    {
        /// OWN: returned to the caller.
        RGBAImageUncompressed image = new RGBAImageUncompressed();
        if ( !image.initNoFill(decoded.getWidth(), decoded.getHeight()) ) {
            throw new ImageNotRecognizedException("Not enough memory for the image", inImageFd);
        }
        // Formats without transparency give opaque images
        byte[] pixels = decoded.getPixels();
        int channels = decoded.getChannels();
        int position = 0;
        for ( int y = 0; y < decoded.getHeight(); y++ ) {
            for ( int x = 0; x < decoded.getWidth(); x++ ) {
                byte alpha = channels == 4 ? pixels[position + 3] : (byte)255;
                image.putPixel(x, y, pixels[position], pixels[position + 1], pixels[position + 2], alpha);
                position += channels;
            }
        }
        return image;
    }

    /**
    Reports, only once and as a single informative line, that png images are
    being read with a slower path (an image helper such as the AWT one, or
    Vitral's own decoder) because the NativeImageReader native library is not
    available. Build it with the CMake project in pkgs/NativeImageReader to
    enable the fast path.
    */
    private static void reportMissingNativeReader(String type)
    {
        if ( nativeWarningGiven || NativeImageReaderWrapper.available ||
             !type.equals("png") ) {
            return;
        }

        nativeWarningGiven = true;

        String diagnostic = NativeImageReaderWrapper.getLoadDiagnostic();

        System.err.println(
            "ImagePersistence: NativeImageReader library not available" +
            (diagnostic != null ? " (" + diagnostic + ")" : "") +
            ", using the AWT based png reader (or Vitral's own one without " +
            "AWT), which can be slow. Build " +
            "pkgs/NativeImageReader to enable the native reader.");
    }

    /**
    Given a text string, this method determines if is a Unix style single
    line comment, that is, if its first character after the leading spaces
    and tabs is a '#'.
    */
    private static boolean
    isTextComment(String line)
    {
        int i = 0;
        while ( i < line.length() &&
                (line.charAt(i) == ' ' || line.charAt(i) == '\t') ) {
            i++;
        }
        return i < line.length() && line.charAt(i) == '#';
    }

    /// OWN (return): new object; the caller holds it.
    public static RGBImageUncompressed importRGB(InputStream is) throws ImageNotRecognizedException, Exception
    {
        try {
            int i;
            for ( i = 0; i < helpers.size(); i++ ) {
                if ( helpers.get(i).rgbFormatFromInputStreamSupported("*") ) {
                    return helpers.get(i).importRGB(is);
                }
            }
        }
        catch ( Exception e ) {

        }
        return createNotAvailableImageRGB();
    }

    /// OWN (return): new object; the caller holds it.
    public static RGBAImageUncompressed importRGBA(InputStream is) throws ImageNotRecognizedException, Exception
    {
        try {
            int i;
            for ( i = 0; i < helpers.size(); i++ ) {
                if ( helpers.get(i).rgbaFormatFromInputStreamSupported("*") ) {
                    return helpers.get(i).importRGBA(is);
                }
            }
        }
        catch ( Exception e ) {
            Logger.reportMessageWithException(null, VSDK.FATAL_ERROR, "ImagePersistence.importRGBA", "INPUT ERROR: ", e);
        }
        return createNotAvailableImageRGBA();
    }

    /**
    Given the filename of an input data file which contains an image, this
    method tries to recognize the file format and load the contents of it
    to the image.

    \todo  Do not assume the file format only from the filename extension,
    but trying to detect file headers.

    @param inImageFd - The file respesenting the image
    @return An RGBImageUncompressed entity that contains the image loaded in memory.

    Will change:
      - Choose a better name for this method
      - Do not recieve a File, but a Stream of bytes
    @throws vsdk.toolkit.io.image.ImageNotRecognizedException
    */
    /// OWN (return): new object; the caller holds it.
    @SuppressWarnings("unchecked")
    public static <T extends Image> T importRGB(File inImageFd)
        throws ImageNotRecognizedException, Exception
    {
        String type = extractExtensionFromFile(inImageFd);
        /// OWN: used only in this method, returned to the caller.
        RGBImageUncompressed retImage = new RGBImageUncompressed();

        if( type.equals("dds") ) {
            return (T)importDDSCompressed(inImageFd);
        }

        //- Try optimized reading, if native library is available ---------
        if ( NativeImageReaderWrapper.available && type.equals("png") ) {
            _NativeImageReaderWrapperHeaderInfo header;
            header = new _NativeImageReaderWrapperHeaderInfo();
            try {
                NativeImageReaderWrapper.readPngHeader(header,
                    inImageFd.getAbsolutePath());
                retImage.initNoFill((int)header.getXSize(), (int)header.getYSize());
                NativeImageReaderWrapper.readPngDataRGB(header, retImage.getRawImageDirectBuffer());
                return (T)retImage;
            }
            finally {
                NativeImageReaderWrapper.releasePngHeader(header);
            }
        }

        reportMissingNativeReader(type);

        //-----------------------------------------------------------------
        int i;
        for ( i = 0; i < helpers.size(); i++ ) {
            if ( helpers.get(i).rgbFormatSupported(type) ) {
                return (T)helpers.get(i).importRGB(inImageFd);
            }
        }

        //- Without the native library nor a helper: Vitral's own decoders -
        if ( type.equals("png") || type.equals("jpg") || type.equals("jpeg") ) {
            return (T)toRGB(decodeOwn(inImageFd, type), inImageFd);
        }

        if( type.equals("ppm") )  {
            try {
                BufferedInputStream bis;
                FileInputStream fis;

                fis = new FileInputStream(inImageFd);
                bis = new BufferedInputStream(fis);

                boolean exit = false;
                String line;
                int stage = 1;
                int xSize = 0, ySize = 0;

                do {
                    line = readAsciiLine(bis);
                    if ( line.equals("255") ) {
                        exit = true;
                    }
                    if ( isTextComment(line) ) {
                        continue;
                    }
                    switch ( stage ) {
                      case 1: // PPM signature - data type
                        if ( !line.startsWith("P6") ) {
                            throw new ImageNotRecognizedException("Error reading internal PPM file subformat:\n" + line, inImageFd);
                        }
                        stage++;
                        break;
                      case 2:
                        if ( line.startsWith("#") ) {
                            // Skip comment line
                          }
                          else {
                            StringTokenizer parser;
                            parser = new StringTokenizer(line);
                            xSize = Integer.parseInt(parser.nextToken());
                            ySize = Integer.parseInt(parser.nextToken());
                            stage++;
                        }
                        break;
                    }
                } while ( !exit );

                retImage = new RGBImageUncompressed();
                retImage.initNoFill(xSize, ySize);
                //byte barr[] = retImage.getRawImage();
                //readBytes(bis, barr);

                ByteBuffer bb = retImage.getRawImageDirectBuffer();
                /// OWN: used only in this method; released at its end.
                byte barr[] = new byte[xSize*3];
                for ( i = 0; i < ySize; i++ ) {
                    readBytes(bis, barr);
                    bb.put(barr);
                }

                //-------------------------------------------------------------
                // The raw buffer holds the rows from the bottom one, and the
                // file from the top one: the rows are swapped to put the
                // first row of the file at y = 0
                int x, y;
                RGBPixel pa = new RGBPixel();
                RGBPixel pb = new RGBPixel();

                for ( y = 0; y < ySize/2; y++ ) {
                    for ( x = 0; x < xSize; x++ ) {
                        retImage.getPixelRgb(x, y, pa);
                        retImage.getPixelRgb(x, ySize-y-1, pb);
                        retImage.putPixelRgb(x, y, pb);
                        retImage.putPixelRgb(x, ySize-y-1, pa);
                    }
                }
                //-------------------------------------------------------------

                bis.close();
                fis.close();
                return (T)retImage;
              }
              catch ( Exception e ) {
                  Logger.reportMessage(null, VSDK.ERROR, "importRGB (B)",
                                     "Cannot import image file \"" + inImageFd.getAbsolutePath() + "\"" + e);
                 throw new ImageNotRecognizedException("Error reading internal file:\n" + e, inImageFd);
            }
        }
        return (T)createNotAvailableImageRGB();
    }

    /**
    Given the filename of an input data file which contains an image, this
    method tries to recognize the file format and load the contents of it
    to the image.

    \todo  Do not assume the file format only from the filename extension,
    but trying to detect file headers.

    @param inImageFd - The file respesenting the image
    @return An IndexedColorImageUncompressed entity that contains the image loaded in memory.

    Will change:
      - Choose a better name for this method
      - Do not recieve a File, but a Stream of bytes
    @throws vsdk.toolkit.io.image.ImageNotRecognizedException
    */
    /// OWN (return): new object; the caller holds it.
    public static IndexedColorImageUncompressed importIndexedColor(File inImageFd)
        throws ImageNotRecognizedException, Exception
    {
        String type = extractExtensionFromFile(inImageFd);
        /// OWN: image read; returned to the caller when it is indexed, else released in this
        /// method.
        Image img;

        int i;
        for ( i = 0; i < helpers.size(); i++ ) {
            if ( helpers.get(i).indexedColorFormatSupported(type) ) {
                return helpers.get(i).importIndexedColor(inImageFd);
            }
        }

        if( type.equals("bw") ) {
            img = ImagePersistenceSGI.readImageSGI(inImageFd.getAbsolutePath());
            if ( img instanceof IndexedColorImageUncompressed ) {
                return (IndexedColorImageUncompressed)img;
            }
            throw new ImageNotRecognizedException("Convertion needed",
                inImageFd);
        }
        throw new ImageNotRecognizedException("Image not recognized", inImageFd);
    }

    private static void transferPixels(int[] ori, byte[] dest, int w, int h, int pixelDepth)
    {
        int bPos=0;
        for(int i=0; i<w*h; i++)
        {
            dest[bPos]=(byte)(ori[i]>>16);
            bPos++;
            dest[bPos]=(byte)(ori[i]>>8);
            bPos++;
            dest[bPos]=(byte)(ori[i]);
            bPos++;
            if(pixelDepth==32)
            {
                dest[bPos]=(byte)(ori[i]>>24);
                bPos++;
            }
        }
    }

    /**
    This method writes the contents of the specified image to a file in
    binary JPEG image format. Returns true if everything
    works fine, false if something fails, like a permission access denied
    or if storage device runs out of space.
    @param fd
    @param imgRef
    @return
    */
    /// BORROW: `imgRef`: valid during the call.
    public static boolean exportJPG(File fd, Image imgRef)
    {
        if ( jpgHelper() == null ) {
            reportMissingHelper("JPG");
            return false;
        }
        try ( FileOutputStream fos = new FileOutputStream(fd) ) {
            exportJPG(fos, imgRef);
        }
        catch ( Exception e ) {
            return false;
        }
        return true;
    }

    /**
    @return the first helper that writes JPG images, or null if there is none
    */
    private static ImagePersistenceHelper jpgHelper()
    {
        for ( ImagePersistenceHelper helper : helpers ) {
            if ( helper.jpgExportSupported() ) {
                return helper;
            }
        }
        return null;
    }

    private static void reportMissingHelper(String format)
    {
        Logger.reportMessage(null, VSDK.WARNING,
            "ImagePersistence",
            "Helper class not available, not saving " + format + " image");
    }

    /// BORROW: `imgRef`: valid during the call.
    public static boolean exportGIF(File fd, Image imgRef)
    {
        int i;

        for ( i = 0; i < helpers.size(); i++ ) {
            if ( helpers.get(i).gifExportSupported() ) {
                return helpers.get(i).exportGIF(fd, imgRef);
            }
        }

        Logger.reportMessage(null, VSDK.WARNING,
            "ImagePersistence",
            "Helper class not available, not saving GIF image"
        );
        return false;
    }

    /// BORROW: `imgRef`: valid during the call.
    public static void exportJPG(OutputStream os, Image imgRef) throws Exception
    {
        ImagePersistenceHelper helper = jpgHelper();
        if ( helper == null ) {
            reportMissingHelper("JPG");
            return;
        }
        helper.exportJPG(os, imgRef);
    }

    /// BORROW: `imgRef`: valid during the call.
    public static void exportPNG(OutputStream os, Image imgRef)
        throws Exception
    {
        int i;
        for ( i = 0; i < helpers.size(); i++ ) {
            if ( helpers.get(i).pngExportSupported() ) {
                helpers.get(i).exportPNG_24bitRgb(os, imgRef);
                return;
            }
        }
        Logger.reportMessage(null, VSDK.WARNING,
            "ImagePersistence",
            "Helper class not available, not saving PNG image");
    }

    /**
    Tells whether `exportPNG` can write PNG images: true when a helper
    supports PNG export (`pngExportSupported`), false when `exportPNG` would
    only report that no helper is available.
    @return true if PNG export is available
    */
    public static boolean isPngExportAvailable()
    {
        int i;
        for ( i = 0; i < helpers.size(); i++ ) {
            if ( helpers.get(i).pngExportSupported() ) {
                return true;
            }
        }
        return false;
    }

    /// BORROW: `imgRef`: valid during the call.
    public static void exportPNG(File fd, Image imgRef)
    {
        try {
            int i;
            for ( i = 0; i < helpers.size(); i++ ) {
                if ( helpers.get(i).pngExportSupported() ) {
                    helpers.get(i).exportPNG(fd, imgRef);
                    return;
                }
            }
        }
        catch ( Exception e ) {
            Logger.reportMessage(null, VSDK.WARNING,
                "ImagePersistence",
                "Error saving PNG image");
        }
    }

    /// BORROW: `imgRef`: valid during the call.
    public static void exportPNG_24bitRgb(OutputStream os, Image imgRef) throws Exception
    {
        int i;
        for ( i = 0; i < helpers.size(); i++ ) {
            if ( helpers.get(i).pngExportSupported() ) {
                helpers.get(i).exportPNG_24bitRgb(os, imgRef);
                return;
            }
        }
        Logger.reportMessage(null, VSDK.WARNING,
            "ImagePersistence",
            "Helper class not available, not saving PNG image");
    }

    /**
    This method writes the contents of the specified image to a file in
    PNG format with 8 bits per pixel and a palette (color type 3): the
    indexes of the image and the first 256 colors of its color table.
    Indexes beyond the palette take its last color, as in getPixelRgb.
    No helper is needed: this package writes it.
    @param fd
    @param imgRef
    @return true if export was successful, false otherwise (also for an
    image without pixels or without colors)
    */
    /// BORROW: `imgRef`: valid during the call.
    public static boolean exportPNG_8bitIndexed(File fd, IndexedColorImageUncompressed imgRef)
    {
        if ( imgRef == null ) {
            return false;
        }
        try ( BufferedOutputStream writer = new BufferedOutputStream(new FileOutputStream(fd)) ) {
            return exportPNG_8bitIndexed(writer, imgRef);
        }
        catch ( IOException e ) {
            return false;
        }
    }

    /**
    Same as exportPNG_8bitIndexed over a file, but writing on the given
    stream, which is not closed.
    @param os
    @param imgRef
    @return true if export was successful, false otherwise
    */
    /// BORROW: `imgRef`: valid during the call.
    public static boolean exportPNG_8bitIndexed(OutputStream os, IndexedColorImageUncompressed imgRef)
    {
        if ( imgRef == null ) {
            return false;
        }
        byte[] png = ImagePersistencePng.encodeIndexed8(imgRef);
        if ( png == null ) {
            return false;
        }
        try {
            os.write(png, 0, png.length);
            os.flush();
        }
        catch ( IOException e ) {
            return false;
        }
        return true;
    }

    /**
    This method writes the contents of the specified image to a file in
    binary RGB PPM format (i.e. P6 PPM sub-format). Returns true if everything
    works fine, false if something fails, like a permission access denied
    or if storage device runs out of space.
    @param fd
    @param imgRef
    @return
    */
    /// BORROW: `imgRef`: valid during the call.
    public static boolean exportPPM(File fd, Image imgRef)
    {
        try {
            FileOutputStream fos;
            fos = new FileOutputStream(fd);
            BufferedOutputStream writer;
            writer = new BufferedOutputStream(fos);
            boolean status = exportPPM(writer, imgRef);
            writer.flush();
            writer.close();
            fos.close();
            return status;
        }
        catch (Exception e) {
            return false;
        }
    }

    /**
    Same as exportPPM over a file, but writing on the given stream (e.g. a
    compressed or piped stream), which is not closed.
    @param os
    @param imgRef
    @return true if export was successful, false otherwise
    */
    /// BORROW: `imgRef`: valid during the call.
    public static boolean exportPPM(OutputStream os, Image imgRef)
    {
        if ( imgRef == null ) {
            return false;
        }
        try {
            String line1 = "P6\n";
            String line2 = "# Image generated by VitralSDK (https://github.com/OscarChavarro/vitral)\n";
            String line3 = imgRef.getXSize() + " " + imgRef.getYSize() + "\n";
            String line4 = "255\n";
            byte arr[];

            arr = line1.getBytes();
            os.write(arr, 0, arr.length);
            arr = line2.getBytes();
            os.write(arr, 0, arr.length);
            arr = line3.getBytes();
            os.write(arr, 0, arr.length);
            arr = line4.getBytes();
            os.write(arr, 0, arr.length);

            // One row at a time, without allocating a pixel per sample
            int xSize = imgRef.getXSize();
            /// OWN: used only in this method; released at its end.
            byte[] row = new byte[3 * xSize];
            RGBPixel p = new RGBPixel();
            int x;
            int y;
            for ( y = 0; y < imgRef.getYSize(); y++ ) {
                for ( x = 0; x < xSize; x++ ) {
                    imgRef.getPixelRgb(x, y, p);
                    row[3 * x] = p.getR();
                    row[3 * x + 1] = p.getG();
                    row[3 * x + 2] = p.getB();
                }
                os.write(row, 0, row.length);
            }
        }
        catch (Exception e) {
            return false;
        }
        return true;
    }

    /**
    This method writes the contents of the specified high dynamic range image
    to a file in the RGBE format of the Radiance system (.pic or .hdr files),
    keeping the unbounded range of its components (see ImagePersistenceRgbe).
    @param fd
    @param imgRef
    @return true if export was successful, false otherwise
    */
    /// BORROW: `imgRef`: valid during the call.
    public static boolean exportRGBE(File fd, RGBImageFloatUncompressed imgRef)
    {
        if ( imgRef == null ) {
            return false;
        }
        try {
            FileOutputStream fos;
            fos = new FileOutputStream(fd);
            BufferedOutputStream writer;
            writer = new BufferedOutputStream(fos);
            boolean status = exportRGBE(writer, imgRef);
            writer.flush();
            writer.close();
            fos.close();
            return status;
        }
        catch (Exception e) {
            return false;
        }
    }

    /**
    Same as exportRGBE over a file, but writing on the given stream, which is
    not closed.
    @param os
    @param imgRef
    @return true if export was successful, false otherwise
    */
    /// BORROW: `imgRef`: valid during the call.
    public static boolean exportRGBE(OutputStream os, RGBImageFloatUncompressed imgRef)
    {
        try {
            return ImagePersistenceRgbe.exportRgbe(os, imgRef);
        }
        catch (Exception e) {
            return false;
        }
    }

    /**
    Loads a high dynamic range image from a file in the RGBE format of the
    Radiance system (.pic or .hdr files).
    @param inImageFd - The file containing the image
    @return the image, or null if the file could not be read as an RGBE image
    */
    /// OWN (return): new object; the caller holds it.
    public static RGBImageFloatUncompressed importRGBE(File inImageFd)
    {
        String rgbeImportName = inImageFd.getPath();
        if ( !inImageFd.exists() ) {
            Logger.reportMessage(null, VSDK.ERROR, "importRGBE",
                "Cannot open RGBE file " + rgbeImportName);
            return null;
        }
        /// OWN: returned to the caller.
        RGBImageFloatUncompressed image = null;
        try ( BufferedInputStream reader = new BufferedInputStream(new FileInputStream(inImageFd)) ) {
            image = ImagePersistenceRgbe.importRgbe(reader);
        }
        catch (Exception e) {
            image = null;
        }
        if ( image == null ) {
            Logger.reportMessage(null, VSDK.ERROR, "importRGBE",
                "Not a readable RGBE image: " + rgbeImportName);
        }
        return image;
    }

    /**
    This method writes the contents of the specified image to a file in
    binary RGB uncompressed BMP format, with its rows from the bottom one,
    each padded to a multiple of 4 bytes. Returns true if everything
    works fine, false if something fails, like a permission access denied
    or if storage device runs out of space.
    @param fd
    @param imgRef
    @return true if export was successful, false otherwise
    */
    /// BORROW: `imgRef`: valid during the call.
    public static boolean exportBMP(File fd, Image imgRef)
    {
        if ( imgRef == null ) {
            return false;
        }
        try ( BufferedOutputStream writer =
                  new BufferedOutputStream(new FileOutputStream(fd)) ) {
            int rowBytes = imgRef.getXSize() * 3;
            int padding = (4 - rowBytes % 4) % 4;
            int dataSize = (rowBytes + padding) * imgRef.getYSize();

            //- Write BMP header ----------------------------------------------
            byte magic[] = {'B', 'M'};
            writeBytes(writer, magic);
            writeLongLE(writer, dataSize + 54);
            writeLongLE(writer, 0);
            writeLongLE(writer, 54);

            //- Write Windows V3 DIB header -----------------------------------
            writeLongLE(writer, 40);
            writeLongLE(writer, imgRef.getXSize());
            writeLongLE(writer, imgRef.getYSize());
            writeSignedShortLE(writer, 1);
            writeSignedShortLE(writer, 24);
            writeLongLE(writer, 0);
            writeLongLE(writer, dataSize);
            writeLongLE(writer, 2835);
            writeLongLE(writer, 2835);
            writeLongLE(writer, 0);
            writeLongLE(writer, 0);

            //- Pixels, as blue, green and red bytes --------------------------
            RGBPixel pixel = new RGBPixel();
            for ( int y = imgRef.getYSize() - 1; y >= 0; y-- ) {
                for ( int x = 0; x < imgRef.getXSize(); x++ ) {
                    imgRef.getPixelRgb(x, y, pixel);
                    writer.write(pixel.getB());
                    writer.write(pixel.getG());
                    writer.write(pixel.getR());
                }
                for ( int i = 0; i < padding; i++ ) {
                    writer.write(0);
                }
            }
        }
        catch (Exception e) {
            return false;
        }
        return true;
    }

    /**
    This method writes the contents of the specified image to a file in
    binary GrayScale PPM format (i.e. P5 PPM sub-format). Returns true if
    everything works fine, false if something fails, like a permission access
    denied or if storage device runs out of space.
    @param fd
    @param imgRef
    @return true if export was successful, false otherwise
    */
    /// BORROW: `imgRef`: valid during the call.
    public static boolean exportPNM(File fd, Image imgRef)
    {
        if ( imgRef == null ) {
            return false;
        }
        try ( BufferedOutputStream writer =
                  new BufferedOutputStream(new FileOutputStream(fd)) ) {
            String header = "P5\n" +
                "# Image generated by VitralSDK (https://github.com/OscarChavarro/vitral)\n" +
                imgRef.getXSize() + " " + imgRef.getYSize() + "\n" +
                "255\n";
            writer.write(header.getBytes(StandardCharsets.US_ASCII));

            for ( int y = 0; y < imgRef.getYSize(); y++ ) {
                for ( int x = 0; x < imgRef.getXSize(); x++ ) {
                    writer.write(imgRef.getPixel8bitGrayScale(x, y));
                }
            }
        }
        catch (Exception e) {
            return false;
        }
        return true;
    }

}
