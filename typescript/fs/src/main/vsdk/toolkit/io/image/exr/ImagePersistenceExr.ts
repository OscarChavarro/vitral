import { IOException } from "@vitral/base/java/io/IOException";
import { Logger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { ImagePersistenceExr as BaseReader } from "@vitral/base/vsdk/toolkit/io/image/exr/ImagePersistenceExr";
import type { PersistenceElement } from "@vitral/base/vsdk/toolkit/io/PersistenceElement";
import type { RGBAImageHDRUncompressed } from "@vitral/base/vsdk/toolkit/media/image/RGBAImageHDRUncompressed";
import { File } from "../../../../../java/io/File.js";
import { FilePersistenceElement } from "../../FilePersistenceElement.js";

/**
File-system-bound half of `vsdk.toolkit.io.image.exr.ImagePersistenceExr`: the
flavor that opens a `java.io.File`. The reader itself is the class of the same
name of `@vitral/base`.
*/
export class ImagePersistenceExr {
    /** @return true if Vitral has the OpenEXR library: false in this port */
    public static isLibraryAvailable(): boolean {
        return BaseReader.isLibraryAvailable();
    }

    /// OWN (return): new object, or null if it is damaged or of another kind (reported to the `Logger`); the caller
    /// holds it.
    public static importRGBAHDR(source: File | PersistenceElement, name = "EXR"): RGBAImageHDRUncompressed | null {
        if (!(source instanceof File)) return BaseReader.importRGBAHDR(source, name);
        const path = source.getPath().toString();
        let element: FilePersistenceElement;
        try {
            element = FilePersistenceElement.open(source);
        } catch (error) {
            if (!(error instanceof IOException)) throw error;
            Logger.reportMessage(null, Logger.ERROR, "ImagePersistenceExr.importRGBAHDR", "Can not open " + path);
            return null;
        }
        try {
            return BaseReader.importRGBAHDR(element, path);
        } finally {
            element.close();
        }
    }
}
