#ifndef __IMAGE_OPERATIONS__
#define __IMAGE_OPERATIONS__

class Image;
class RGBAImageCompressed;
class RGBAImageUncompressed;

/**
Reorderings and reductions of images that become textures. The given image
is never changed, except by `reverseRows`.

The operations over any `Image` work on its array of bytes
(`Image::getRawImageDirectBuffer`), so they are for the images that have one:
`IndexedColorImageUncompressed` (whose indices are taken as gray levels),
`GrayAlphaImageUncompressed`, `RGBImageUncompressed` and
`RGBAImageUncompressed`.
*/
class ImageOperations {
  public:
    /// What is done with the fraction of a mean
    enum class Rounding {
        DOWN,
        NEAREST
    };

  private:
    static const int CHANNEL_COUNT = 4;

    ImageOperations();

    /// BORROW: `sourceRef`, `targetRef`: valid during the call; never deleted here.
    static void halvePixels(const unsigned char *sourceRef, int width, int height, int bytesPerPixel,
                            Rounding rounding, unsigned char *targetRef);

  public:
    /**
    @param bytesPerPixel 1 for gray levels (with a `GrayScalePalette`), 2 for
    gray and alpha, 3 for red, green and blue, 4 with alpha too
    @return an image of that kind, whose pixels are zero
    */
    /// OWN (return): new object, or null for other numbers of bytes; the caller deletes it.
    static Image *createImage(int bytesPerPixel, int width, int height);

    /// The top row of the image becomes the bottom one
    static void reverseRows(Image &image);

    /// A copy of the image whose top row is the bottom one of the given one
    /// OWN (return): new object, or null if the image has no array of bytes; the caller deletes it.
    static Image *createReversed(const Image &image);

    /// The top row becomes the bottom one
    /// OWN (return): new object; the caller deletes it.
    static RGBAImageUncompressed *flipVertically(const RGBAImageUncompressed &image);

    /// The first column becomes the last one
    /// OWN (return): new object; the caller deletes it.
    static RGBAImageUncompressed *flipHorizontally(const RGBAImageUncompressed &image);

    /**
    The next level of a mipmap: each pixel is the mean, rounded down, of the
    four it covers (of two, when a side of the image is already 1).
    */
    /// OWN (return): new object; the caller deletes it.
    static RGBAImageUncompressed *halve(const RGBAImageUncompressed &image);

    /**
    The same, for any image with an array of bytes. When a side is odd, its
    last row in memory, or its last column, is not used.
    @return an image of the same kind
    */
    /// OWN (return): new object, or null if the image has no array of bytes; the caller deletes it.
    static Image *halve(const Image &image, Rounding rounding);

    /**
    The pixels of a compressed image, with its first row at the start of the
    memory: textures made of both have the same coordinates.
    */
    /// OWN (return): new object; the caller deletes it.
    static RGBAImageUncompressed *decompress(const RGBAImageCompressed &image);
};

#endif
