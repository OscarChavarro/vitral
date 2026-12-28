#ifndef __IMAGE_PERSISTENCE_TARGA__
#define __IMAGE_PERSISTENCE_TARGA__

#include "java/io/File.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"

class Image;
class RGBImageUncompressed;
class RGBAImageUncompressed;

/**
The ImagePersistenceTarga class reads targa images (the image files with .tga
extension) of true color, with 24 or 32 bits by pixel, and of gray scale, with
8 bits by pixel or 16 (gray and alpha), uncompressed or run length encoded.
Their rows are stored from the bottom of the image, unless the image
descriptor tells that they start at its top. The images with color maps are
not supported (in the true color images, the map is skipped).

They are read from a file or from any `PersistenceElement`, such as a file
inside a package.

C++ port note: it is used through the `ImagePersistence` front end (the C++
port has no `ImagePersistenceHelper`). The images that Java rejects with an
`ImageNotRecognizedException` are reported to the `Logger` (as an error)
and give null.
*/
class ImagePersistenceTarga : public FilePersistenceElement {
  private:
    static const int TYPE_COLOR_MAPPED = 1;
    static const int TYPE_TRUE_COLOR = 2;
    static const int TYPE_GRAY_SCALE = 3;
    static const int TYPE_RLE_COLOR_MAPPED = 9;
    static const int TYPE_RLE_TRUE_COLOR = 10;
    static const int TYPE_RLE_GRAY_SCALE = 11;
    /// Bit of the image descriptor set when the first row is the top one
    static const int TOP_ORIGIN = 0x20;
    /// Bit of a run length packet header set when its pixel is repeated
    static const int REPEATED_PACKET = 0x80;

    short idLength;
    short colorMapType;
    short imageType;
    int cMapStart;
    int cMapLength;
    short cMapDepth;
    int xOffset;
    int yOffset;
    int xSize;
    int ySize;
    short pixelDepth;
    short imageDescriptor;

    static const int HEADER_SIZE = 18;

    /// BORROW: `messageRef`: buffer of the caller for the text of the problem; it may be the
    /// returned value; never deleted here.
    /// BORROW (return): null when it was read, else a string constant or the given buffer; never
    /// deleted by the caller.
    const char* read(PersistenceElement& element, char* messageRef, int messageSize);
    /// BORROW: `headerRef`: valid during the call; never deleted here.
    static int shortLE(const unsigned char* headerRef, int offset);
    int bytesPerPixel() const;
    bool readRunLength(PersistenceElement& element);
    /// From blue, green, red (and alpha), as the file has them, to red, green, blue (and alpha)
    void orderComponents();
    bool readOrReport(PersistenceElement& element, const java::String& name);
    bool openOrReport(const java::File& inFileFd);
    /// The rows of the file, in the order of the memory of the image, which has the same pixels
    void copyRows(Image& image) const;
    /// OWN (return): new object; the caller deletes it.
    RGBImageUncompressed* createRGB() const;
    /// OWN (return): new object; the caller deletes it.
    RGBAImageUncompressed* createRGBA() const;
    /// OWN (return): new object; the caller deletes it.
    Image* createImage() const;

  private:
    /// The pixels as red, green, blue (and alpha) bytes, or gray (and alpha), in the order of the file
    java::ArrayList<unsigned char> pixels;

  public:

    ImagePersistenceTarga();

    bool rgbFormatSupported(const java::String& fileExtension) const;
    bool rgbaFormatSupported(const java::String& fileExtension) const;

    /**
    This method returns the pixel depth, which can be 8 (gray), 16 (gray and
    alpha), 24 (a red green and blue component per pixel each consisting of 8
    bits) or 32 (a red green, blue and alpha component per pixel each
    consisting of 8 bits).

    @return the pixel depth of this targa image
    */
    int getPixelDepth() const;

    void printInfo() const;

    /**
    Returns the ySize in pixels of this targa image
    @return The ySize of this tagra image
    */
    int getYSize() const;

    /**
    Returns the xSize in pixels of this targa image
    @return The xSize of this tagra image
    */
    int getXSize() const;

    /**
    This method returns an array of bytes that represents the raw pixel data
    of this image. If the image's ySize is 32, the xSize is 64 and the depth
    value is 32, it returns an array of 32*64*4 bytes, because it has 32*64
    pixels and 32 bits (4 bytes) of data per pixel.

    @return The pixel data for this targa image
    */
    const java::ArrayList<unsigned char>& getTexture() const;

    /**
    The gray level of the images of gray scale is repeated in the three
    components.
    @return the image, owned by the caller, or null if the file is not a
    targa image this class reads
    */
    /// OWN (return): new object; the caller deletes it.
    RGBImageUncompressed* importRGB(const java::File& inFileFd);
    /// @param name of the image, for the messages
    /// OWN (return): new object; the caller deletes it.
    RGBImageUncompressed* importRGB(PersistenceElement& element, const java::String& name);

    /**
    The images of 8 and 24 bits by pixel are opaque.
    @return the image, owned by the caller, or null if the file is not a
    targa image this class reads
    */
    /// OWN (return): new object; the caller deletes it.
    RGBAImageUncompressed* importRGBA(const java::File& inFileFd);
    /// @param name of the image, for the messages
    /// OWN (return): new object; the caller deletes it.
    RGBAImageUncompressed* importRGBA(PersistenceElement& element, const java::String& name);

    /**
    The image with the components that the file has, without conversions.
    @return an `IndexedColorImageUncompressed` of gray levels (8 bits), a
    `GrayAlphaImageUncompressed` (16), a `RGBImageUncompressed` (24) or a
    `RGBAImageUncompressed` (32), or null if the file is not a targa image
    this class reads
    */
    /// OWN (return): new object; the caller deletes it.
    Image* importImage(const java::File& inFileFd);
    /// @param name of the image, for the messages
    /// OWN (return): new object; the caller deletes it.
    Image* importImage(PersistenceElement& element, const java::String& name);

    const java::ArrayList<unsigned char> &getPixels() const { return pixels; }
};

#endif
