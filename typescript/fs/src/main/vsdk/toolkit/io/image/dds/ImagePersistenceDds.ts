import { IOException } from "@vitral/base/java/io/IOException";
import { Logger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { ImagePersistenceDds as BaseReader } from "@vitral/base/vsdk/toolkit/io/image/dds/ImagePersistenceDds";
import type { PersistenceElement } from "@vitral/base/vsdk/toolkit/io/PersistenceElement";
import type { RGBAImageCompressed } from "@vitral/base/vsdk/toolkit/media/image/RGBAImageCompressed";
import type { RGBAImageUncompressed } from "@vitral/base/vsdk/toolkit/media/image/RGBAImageUncompressed";
import { File } from "../../../../../java/io/File.js";
import { FilePersistenceElement } from "../../FilePersistenceElement.js";

/**
File-system-bound half of `vsdk.toolkit.io.image.dds.ImagePersistenceDds`: the
flavors that open a `java.io.File`. The reader itself is the class of the same
name of `@vitral/base`.
*/
export class ImagePersistenceDds extends BaseReader {
    /// OWN (return): new object, or null if it can not be opened (reported to the `Logger`); the caller closes it.
    private static openFile(file: File): PersistenceElement | null {
        try {
            return FilePersistenceElement.open(file);
        } catch (error) {
            if (!(error instanceof IOException)) throw error;
            Logger.reportMessage(
                null,
                Logger.ERROR,
                "ImagePersistenceDds.open",
                "Can not open " + file.getPath().toString(),
            );
            return null;
        }
    }

    /** @return false if it can not be read (reported to the `Logger`) */
    public override open(source: File | PersistenceElement | null, name = "DDS"): boolean {
        if (!(source instanceof File)) return super.open(source, name);
        return super.open(ImagePersistenceDds.openFile(source), source.getPath().toString());
    }

    /// OWN (return): new elements; the caller holds them.
    public static override importLevels(source: File | PersistenceElement, name = "DDS"): RGBAImageCompressed[] {
        if (!(source instanceof File)) return BaseReader.importLevels(source, name);
        /// OWN: closed by `importLevels` of the base class.
        const opened = ImagePersistenceDds.openFile(source);
        return opened === null ? [] : BaseReader.importLevels(opened, source.getPath().toString());
    }

    /// OWN (return): new object, or null; the caller holds it.
    public static override importImage(
        source: File | PersistenceElement,
        name = "DDS",
    ): RGBAImageCompressed | RGBAImageUncompressed | null {
        if (!(source instanceof File)) return BaseReader.importImage(source, name);
        /// OWN: closed by `importImage` of the base class.
        const opened = ImagePersistenceDds.openFile(source);
        return opened === null ? null : BaseReader.importImage(opened, source.getPath().toString());
    }

    /// OWN (return): new object, or null; the caller holds it.
    public static override importRGBA(source: File | PersistenceElement, name = "DDS"): RGBAImageUncompressed | null {
        if (!(source instanceof File)) return BaseReader.importRGBA(source, name);
        /// OWN: closed by `importRGBA` of the base class.
        const opened = ImagePersistenceDds.openFile(source);
        return opened === null ? null : BaseReader.importRGBA(opened, source.getPath().toString());
    }
}
