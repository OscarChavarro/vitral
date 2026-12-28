import type { PersistenceElement } from "../../PersistenceElement.js";
import type { RGBAImageHDRUncompressed } from "../../../media/image/RGBAImageHDRUncompressed.js";

/**
Port of `vsdk.toolkit.io.image.exr._ExrLibraryReader`.

Reads OpenEXR pictures of any kind with the OpenEXR library. The library is of
C++ and there is none here, as in the C++ port compiled without
`WITH_OPENEXR`.
*/
export class _ExrLibraryReader {
    /** @return false if Vitral was compiled without the library: then `readImage` reads nothing */
    public static isAvailable(): boolean {
        return false;
    }

    /**
    @param _elementRef at the start of the picture
    @param reasonRef its first element gets the message of the library when there is no image
    */
    /// BORROW: `_elementRef`, `reasonRef`: valid during the call.
    /// OWN (return): new object, or null; the caller holds it.
    public static readImage(
        _elementRef: PersistenceElement,
        _name: string,
        reasonRef: string[],
    ): RGBAImageHDRUncompressed | null {
        reasonRef[0] =
            "Only the ones of 16 bits in rows, without compression or with PIZ, are read " +
            "without the OpenEXR library (WITH_OPENEXR)";
        return null;
    }
}
