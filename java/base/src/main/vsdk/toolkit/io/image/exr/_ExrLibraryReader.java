package vsdk.toolkit.io.image.exr;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.media.image.RGBAImageHDRUncompressed;

/**
Reads the OpenEXR pictures with the OpenEXR library, when Vitral is compiled with it: of any
compression, in rows or in tiles, with channels of 16 or 32 bits, of colors, of grays, or of luminance and two
smaller chroma channels.

Java port note: the library is of C++ and there is none here, as in the C++ port compiled without `WITH_OPENEXR`.
*/
final class _ExrLibraryReader
{
    private _ExrLibraryReader()
    {
    }

    /// @return false if Vitral was compiled without the library: then `readImage` reads nothing
    static boolean isAvailable()
    {
        return false;
    }

    /**
    @param elementRef at the start of the picture
    @param reasonRef its first element gets the message of the library when there is no image
    */
    /// BORROW: `elementRef`, `reasonRef`: valid during the call.
    /// OWN (return): new object, or null; the caller holds it.
    static RGBAImageHDRUncompressed readImage(PersistenceElement elementRef, String name, String[] reasonRef)
    {
        reasonRef[0] = "Only the ones of 16 bits in rows, without compression or with PIZ, are read " +
            "without the OpenEXR library (WITH_OPENEXR)";
        return null;
    }
}
